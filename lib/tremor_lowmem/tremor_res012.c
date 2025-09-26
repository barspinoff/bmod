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

function: residue backend 0, 1 and 2 implementation

********************************************************************/

#include <fmod_settings.h>

#ifdef FMOD_SUPPORT_FSB_VORBIS

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "tremor_ogg.h"
#include "tremor_codec.h"
#include "tremor_codec_internal.h"
#include "tremor_codebook.h"
#include "tremor_misc.h"
#include "tremor_os.h"

/* fmod_tremor_info is for range checking */
int fmod_tremor_res_unpack(fmod_tremor_info_residue *info, fmod_tremor_info *vi,fmod_tremor_buffer *opb)
{
    int j,k;
    fmod_tremor_codec_setup_info *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;
    memset(info,0,sizeof(*info));

    info->type=fmod_tremor_buffer_read(opb,16);
    if(info->type>2 || info->type<0)goto errout;
    info->begin=fmod_tremor_buffer_read(opb,24);
    info->end=fmod_tremor_buffer_read(opb,24);
    info->grouping=fmod_tremor_buffer_read(opb,24)+1;
    info->partitions=(char)fmod_tremor_buffer_read(opb,6)+1;
    info->groupbook=(unsigned char)fmod_tremor_buffer_read(opb,8);
    if(info->groupbook>=ci->books)goto errout;

    info->stagemasks=_fmod_tremor_malloc(info->partitions*sizeof(*info->stagemasks));
    info->stagebooks=_fmod_tremor_malloc(info->partitions*8*sizeof(*info->stagebooks));

    for(j=0;j<info->partitions;j++)
    {
        int cascade=fmod_tremor_buffer_read(opb,3);
        if(fmod_tremor_buffer_read(opb,1))
            cascade|=(fmod_tremor_buffer_read(opb,5)<<3);
        info->stagemasks[j]=cascade;
    }

    for(j=0;j<info->partitions;j++)
    {
        for(k=0;k<8;k++)
        {
            if((info->stagemasks[j]>>k)&1)
            {
                unsigned char book=(unsigned char)fmod_tremor_buffer_read(opb,8);
                if(book>=ci->books)goto errout;
                info->stagebooks[j*8+k]=book;
                if(k+1>info->stages)info->stages=k+1;
            }else
                info->stagebooks[j*8+k]=0xff;
        }
    }

    if(fmod_tremor_buffer_eop(opb))goto errout;

    return 0;
errout:
    return 1;
}

int fmod_tremor_res_mem_needed(fmod_tremor_info *vi,fmod_tremor_buffer *opb)
{
    int j,k;
    int partitions;
    unsigned char* stagemasks;
    int mem_needed=0;
    fmod_tremor_codec_setup_info *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;

    fmod_tremor_buffer_adv(opb,16);
    fmod_tremor_buffer_adv(opb,24);
    fmod_tremor_buffer_adv(opb,24);
    fmod_tremor_buffer_adv(opb,24);
    partitions=fmod_tremor_buffer_read(opb,6)+1;
    fmod_tremor_buffer_adv(opb,8);

    mem_needed += (partitions*sizeof(unsigned char));    
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    mem_needed += partitions*8*sizeof(unsigned char);        
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    stagemasks = (unsigned char*) alloca(partitions * sizeof(unsigned char));

    for(j=0;j<partitions;j++)
    {
        int cascade=fmod_tremor_buffer_read(opb,3);
        if(fmod_tremor_buffer_read(opb,1))
            cascade|=(fmod_tremor_buffer_read(opb,5)<<3);
        stagemasks[j]=cascade;
    }

    for(j=0;j<partitions;j++)
    {
        for(k=0;k<8;k++)
        {
            if((stagemasks[j]>>k)&1)
                fmod_tremor_buffer_adv(opb,8);
        }
    }

    if(fmod_tremor_buffer_eop(opb)) return -1;

    return mem_needed;
}


int fmod_tremor_res_inverse(fmod_tremor_dsp_state *vd, fmod_tremor_buffer* pb, fmod_tremor_info_residue *info, float **in,int *nonzero,int ch)
{
    int i,j,k,s,used=0;
    fmod_tremor_codec_setup_info     *ci=(fmod_tremor_codec_setup_info *)vd->vi->codec_setup;
    fmod_tremor_codebook *phrasebook=ci->book_param+info->groupbook;
    int samples_per_partition=info->grouping;
    int partitions_per_word=phrasebook->dim;
    int pcmend=ci->blocksizes[vd->W];

    if(info->type<2)
    {
        int max=pcmend>>1;
        int end=(info->end<max?info->end:max);
        int n=end-info->begin;

        if(n>0)
        {
            int partvals=n/samples_per_partition;
            int partwords=(partvals+partitions_per_word-1)/partitions_per_word;

            for(i=0;i<ch;i++)
            {
                if(nonzero[i])
                {
                    in[used++]=in[i];
                }
            }
            ch=used;

            if(used)
            {
                char **partword=(char **)alloca(ch*sizeof(*partword));
                for(j=0;j<ch;j++)
                {
                    partword[j]=(char *)alloca(partwords*partitions_per_word* sizeof(*partword[j]));
                }

                for(s=0;s<info->stages;s++)
                {
                    for(i=0;i<partvals;)
                    {
                        if(s==0)
                        {
                            /* fetch the partition word for each channel */

                            partword[0][i+partitions_per_word-1]=1;
                            for(k=partitions_per_word-2;k>=0;k--)
                            {
                                partword[0][i+k]=partword[0][i+k+1]*info->partitions;
                            }

                            for(j=1;j<ch;j++)
                            {
                                for(k=partitions_per_word-1;k>=0;k--)
                                {
                                    partword[j][i+k]=partword[j-1][i+k];
                                }
                            }

                            for(j=0;j<ch;j++)
                            {
                                int temp=fmod_tremor_book_decode(phrasebook,pb);
                                if(temp==-1)goto eopbreak;

                                /* this can be done quickly in assembly due to the quotient
                                always being at most six bits */
                                for(k=0;k<partitions_per_word;k++)
                                {
                                    ogg_uint32_t div=partword[j][i+k];
                                    partword[j][i+k]=temp/div;
                                    temp-=partword[j][i+k]*div;
                                }
                            }
                        }

                        /* now we decode residual values for the partitions */
                        for(k=0;k<partitions_per_word && i<partvals;k++,i++)
                            for(j=0;j<ch;j++)
                            {
                                long offset=info->begin+i*samples_per_partition;
                                if(info->stagemasks[(int)partword[j][i]]&(1<<s))
                                {
                                    fmod_tremor_codebook *stagebook=ci->book_param+
                                        info->stagebooks[(partword[j][i]<<3)+s];
                                    if(info->type)
                                    {
                                        if(fmod_tremor_book_decodev_add(stagebook,in[j]+offset,pb,
                                            samples_per_partition)==-1)
                                            goto eopbreak;
                                    }
                                    else
                                    {
                                        if(fmod_tremor_book_decodevs_add(stagebook,in[j]+offset,pb,
                                            samples_per_partition)==-1)
                                            goto eopbreak;
                                    }
                                }
                            }
                    }
                }
            }
        }
    }
    else
    {
        int max=(pcmend*ch)>>1;
        int end=(info->end<max?info->end:max);
        int n=end-info->begin;

        if(n>0)
        {
            int partvals=n/samples_per_partition;
            int partwords=(partvals+partitions_per_word-1)/partitions_per_word;

            char *partword=
                (char *)alloca(partwords*partitions_per_word*sizeof(*partword));
            int beginoff=info->begin/ch;

            for(i=0;i<ch;i++)if(nonzero[i])break;
            if(i==ch)return(0); /* no nonzero vectors */

            samples_per_partition/=ch;

            for(s=0;s<info->stages;s++)
            {
                for(i=0;i<partvals;)
                {
                    if(s==0)
                    {
                        int temp;
                        partword[i+partitions_per_word-1]=1;
                        for(k=partitions_per_word-2;k>=0;k--)
                        {
                            partword[i+k]=partword[i+k+1]*info->partitions;
                        }

                        /* fetch the partition word */
                        temp=fmod_tremor_book_decode(phrasebook,pb);
                        if(temp==-1)goto eopbreak;

                        /* this can be done quickly in assembly due to the quotient
                        always being at most six bits */
                        for(k=0;k<partitions_per_word;k++)
                        {
                            ogg_uint32_t div=partword[i+k];
                            partword[i+k]=temp/div;
                            temp-=partword[i+k]*div;
                        }
                    }

                    /* now we decode residual values for the partitions */
                    for(k=0;k<partitions_per_word && i<partvals;k++,i++)
                    {
                        if(info->stagemasks[(int)partword[i]]&(1<<s))
                        {
                            fmod_tremor_codebook *stagebook=ci->book_param+
                                info->stagebooks[(partword[i]<<3)+s];

                            if(fmod_tremor_book_decodevv_add(stagebook,in,
                                i*samples_per_partition+beginoff,ch,
                                pb,
                                samples_per_partition)==-1)
                                goto eopbreak;
                        }
                    }
                }
            }
        }
    }
eopbreak:

    return 0;
}

#endif