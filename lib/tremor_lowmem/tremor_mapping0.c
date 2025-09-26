/********************************************************************
*                                                                  *
* THIS FILE IS PART OF THE OggVorbis 'TREMOR' CODEC SOURCE CODE.   *
*                                                                  *
* USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
* GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
* IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
*                                                                  *
* THE OggVorbis 'TREMOR' SOURCE CODE IS (C) COPYRIGHT 1994-2003    *
* BY THE Xiph.Org FOUNDATION http://www.xiph.org/                  *
*                                                                  *
********************************************************************

function: channel mapping 0 implementation

********************************************************************/
#include <fmod_settings.h>

#ifdef FMOD_SUPPORT_FSB_VORBIS

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "tremor_ogg.h"
#include "tremor_os.h"
#include "tremor_codec.h"
#include "tremor_mdct.h"
#include "tremor_codec_internal.h"
#include "tremor_codebook.h"
#include "tremor_misc.h"

static int ilog(unsigned int v)
{
    int ret=0;
    if(v)--v;
    while(v)
    {
        ret++;
        v>>=1;
    }
    return(ret);
}

/* also responsible for range checking */
int fmod_tremor_mapping_info_unpack(fmod_tremor_info_mapping *info,fmod_tremor_info *vi,
    fmod_tremor_buffer *opb)
{
    int i;
    fmod_tremor_codec_setup_info     *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;
    memset(info,0,sizeof(*info));

    if(fmod_tremor_buffer_read(opb,1))
        info->submaps=fmod_tremor_buffer_read(opb,4)+1;
    else
        info->submaps=1;

    if(fmod_tremor_buffer_read(opb,1))
    {
        info->coupling_steps=fmod_tremor_buffer_read(opb,8)+1;
        info->coupling=
            _fmod_tremor_malloc(info->coupling_steps*sizeof(*info->coupling));

        for(i=0;i<info->coupling_steps;i++)
        {
            int testM=info->coupling[i].mag=(unsigned char)fmod_tremor_buffer_read(opb,ilog(vi->channels));
            int testA=info->coupling[i].ang=(unsigned char)fmod_tremor_buffer_read(opb,ilog(vi->channels));

            if(testM<0 ||
                testA<0 ||
                testM==testA ||
                testM>=vi->channels ||
                testA>=vi->channels) goto err_out;
        }
    }

    if(fmod_tremor_buffer_read(opb,2)>0)goto err_out; /* 2,3:reserved */

    if(info->submaps>1)
    {
        info->chmuxlist=_fmod_tremor_malloc(sizeof(*info->chmuxlist)*vi->channels);
        for(i=0;i<vi->channels;i++)
        {
            info->chmuxlist[i]=(unsigned char)fmod_tremor_buffer_read(opb,4);
            if(info->chmuxlist[i]>=info->submaps)goto err_out;
        }
    }

    info->submaplist=_fmod_tremor_malloc(sizeof(*info->submaplist)*info->submaps);
    for(i=0;i<info->submaps;i++)
    {
        int temp=fmod_tremor_buffer_read(opb,8);
        info->submaplist[i].floor=(char)fmod_tremor_buffer_read(opb,8);
        if(info->submaplist[i].floor>=ci->floors)goto err_out;
        info->submaplist[i].residue=(char)fmod_tremor_buffer_read(opb,8);
        if(info->submaplist[i].residue>=ci->residues)goto err_out;
    }

    return 0;

err_out:
    return -1;
}

int fmod_tremor_mapping_info_mem_needed(fmod_tremor_info *vi, fmod_tremor_buffer *opb)
{
    int i;
    fmod_tremor_codec_setup_info *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;
    int submaps;
    int coupling_steps;
    int mem_needed = 0;

    if(fmod_tremor_buffer_read(opb,1))
        submaps=fmod_tremor_buffer_read(opb,4)+1;
    else
        submaps=1;

    if(fmod_tremor_buffer_read(opb,1))
    {
        coupling_steps=fmod_tremor_buffer_read(opb,8)+1;
        mem_needed += (coupling_steps * sizeof(coupling_step));            
        mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);

        for(i=0;i<coupling_steps;i++)
        {
            fmod_tremor_buffer_adv(opb,ilog(vi->channels)*2);
        }
    }

    fmod_tremor_buffer_adv(opb,2);

    if(submaps>1)
    {
        mem_needed += (sizeof(unsigned char)*vi->channels);
        mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
        fmod_tremor_buffer_adv(opb,4*vi->channels);
    }

    mem_needed += (sizeof(submap)*submaps);        
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    for(i=0;i<submaps;i++)
    {
        fmod_tremor_buffer_adv(opb,24);
    }

    return mem_needed;
}

int fmod_tremor_mapping_inverse(fmod_tremor_dsp_state *vd, fmod_tremor_buffer* pb, fmod_tremor_info_mapping *info)
{
    fmod_tremor_info *vi=vd->vi;
    fmod_tremor_codec_setup_info *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;

    int                   i,j;
    long                  n=ci->blocksizes[vd->W];

    float **pcmbundle=alloca(sizeof(*pcmbundle)*vi->channels);
    int *zerobundle=alloca(sizeof(*zerobundle)*vi->channels);
    int  *nonzero=alloca(sizeof(*nonzero)*vi->channels);
    ogg_int32_t **floormemo=alloca(sizeof(*floormemo)*vi->channels);

    /* recover the spectral envelope; store it in the PCM vector for now */
    for(i=0;i<vi->channels;i++)
    {
        int submap=0;
        int floorno;

        if(info->submaps>1)
            submap=info->chmuxlist[i];
        floorno=info->submaplist[submap].floor;

        if(ci->floor_type[floorno])
        {
            /* floor 1 */
            floormemo[i]=alloca(sizeof(*floormemo[i])*fmod_tremor_floor1_memosize(ci->floor_param[floorno]));
            floormemo[i]=fmod_tremor_floor1_inverse1(vd,pb, ci->floor_param[floorno],floormemo[i]);
        }

        if(floormemo[i])
        {
            nonzero[i]=1;
        }
        else
        {
            nonzero[i]=0;
        }
        memset(vd->pcm[i],0,sizeof(*vd->pcm[i])*n>>1);
    }

    /* channel coupling can 'dirty' the nonzero listing */
    for(i=0;i<info->coupling_steps;i++)
    {
        if(nonzero[info->coupling[i].mag] ||
            nonzero[info->coupling[i].ang])
        {
            nonzero[info->coupling[i].mag]=1;
            nonzero[info->coupling[i].ang]=1;
        }
    }

    /* recover the residue into our working vectors */
    for(i=0;i<info->submaps;i++)
    {
        int ch_in_bundle=0;
        for(j=0;j<vi->channels;j++)
        {
            if(!info->chmuxlist || info->chmuxlist[j]==i)
            {
                if(nonzero[j])
                    zerobundle[ch_in_bundle]=1;
                else
                    zerobundle[ch_in_bundle]=0;
                pcmbundle[ch_in_bundle]=vd->pcm[j];
                ch_in_bundle++;
            }
        }

        fmod_tremor_res_inverse(vd,pb, ci->residue_param+info->submaplist[i].residue,
            pcmbundle,zerobundle,ch_in_bundle);
    }

    //for(j=0;j<vi->channels;j++)
    //_analysis_output("coupled",seq+j,vb->pcm[j],-8,n/2,0,0);

    /* channel coupling */
    for(i=info->coupling_steps-1;i>=0;i--)
    {
        float *pcmM=vd->pcm[info->coupling[i].mag];
        float *pcmA=vd->pcm[info->coupling[i].ang];

        for(j=0;j<n/2;j++)
        {
            float mag=pcmM[j];
            float ang=pcmA[j];

            if(mag>0)
                if(ang>0)
                {
                    pcmM[j]=mag;
                    pcmA[j]=mag-ang;
                }
                else
                {
                    pcmA[j]=mag;
                    pcmM[j]=mag+ang;
                }
            else
                if(ang>0)
                {
                    pcmM[j]=mag;
                    pcmA[j]=mag+ang;
                }
                else
                {
                    pcmA[j]=mag;
                    pcmM[j]=mag-ang;
                }
        }
    }

    //for(j=0;j<vi->channels;j++)
    //_analysis_output("residue",seq+j,vb->pcm[j],-8,n/2,0,0);

    /* compute and apply spectral envelope */
    for(i=0;i<vi->channels;i++)
    {
        float *pcm=vd->pcm[i];
        int submap=0;
        int floorno;

        if(info->submaps>1)
            submap=info->chmuxlist[i];
        floorno=info->submaplist[submap].floor;

        if(ci->floor_type[floorno])
        {
            /* floor 1 */
            fmod_tremor_floor1_inverse2(vd,ci->floor_param[floorno],floormemo[i],pcm);
        }
    }

    //for(j=0;j<vi->channels;j++)
    //_analysis_output("mdct",seq+j,vb->pcm[j],-24,n/2,0,1);
    
    for(i=0;i<vi->channels;i++)
        fmod_tremor_mdct_backward(vd->W, vd->pcm[i]);

    //for(j=0;j<vi->channels;j++)
    //_analysis_output("imdct",seq+j,vb->pcm[j],-24,n,0,0);

    /* all done! */
    return(0);
}

#endif