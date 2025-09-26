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

function: PCM data vector blocking, windowing and dis/reassembly

********************************************************************/

#include <fmod_settings.h>

#ifdef FMOD_SUPPORT_FSB_VORBIS

#include <stdlib.h> 
#include <string.h>
#include "tremor_ogg.h"
#include "tremor_mdct.h"
#include "tremor_codec.h"
#include "tremor_codec_internal.h"
#include "tremor_misc.h"
#include "tremor_window_lookup.h"

int fmod_tremor_dsp_restart(fmod_tremor_dsp_state *v)
{
    if(!v)return -1;
    {
        fmod_tremor_info *vi=v->vi;
        fmod_tremor_codec_setup_info *ci;

        if(!vi)return -1;
        ci=vi->codec_setup;
        if(!ci)return -1;

        v->out_end=-1;
        v->out_begin=-1;

        v->granulepos=-1;
        v->sequence=-1;
        v->sample_count=-1;

        v->lW = 0;
        
        v->centerW=ci->blocksizes[1]>>1;
    }
    return 0;
}

#define PCM_FLOAT_TO_16(x) ((ogg_int16_t)(FMOD_MIN(FMOD_MAX(-1.0f, (x)), 1.0f)*32767.f))

void fmod_tremor_dsp_lapout(ogg_int16_t *pcm, float* windowleft, float* windowright, float* left, float* right, int pcmstep, int precopy, int window1, int window2, int postcopy)
{
    int i;

    for (i = 0; i < precopy; i++)
    {
        left--;
        *pcm = PCM_FLOAT_TO_16(*left);
        pcm += pcmstep;
    }
    for (i = 0; i < window1; i++)
    {        
        windowleft--;
        left--;
        *pcm = PCM_FLOAT_TO_16((*windowleft * *left) + (*right * *windowright));
        windowright++;
        right++;
        pcm += pcmstep;
    }
    for (i = 0; i < window2; i++)
    {
        right--;
        windowleft--;        
        *pcm = PCM_FLOAT_TO_16((*windowleft * *left) - (*right * *windowright));
        windowright++;
        left++;
        pcm += pcmstep;
    }
    for (i = 0; i < postcopy; i++)
    {    
        right--;
        *pcm = PCM_FLOAT_TO_16(-*right);
        pcm += pcmstep;
    }
}


/* pcm==0 indicates we just want the pending samples, no more */
#if !defined(FMOD_VORBIS_OPTIMISATIONS)
int fmod_tremor_dsp_pcmout(fmod_tremor_dsp_state *vd,ogg_int16_t *pcm,int samples)
{
    fmod_tremor_info *vi = vd->vi;
    fmod_tremor_codec_setup_info *ci = (fmod_tremor_codec_setup_info *)vi->codec_setup;
    if(vd->out_begin > -1 && vd->out_begin < vd->out_end)
    {
        int n = vd->out_end - vd->out_begin;
        if(pcm)
        {
            int i;
            int step = vi->channels;
            int begin,end;
            if(n > samples)
            {
                n = samples;
            }
            begin = vd->out_begin;
            end = vd->out_begin + n;

            for(i = 0; i < vi->channels; i++)
            {
                ogg_int16_t* o = pcm + i;
                int ns_2=ci->blocksizes[0]>>1;
                int ns_4=ci->blocksizes[0]>>2;
                int nl_2=ci->blocksizes[1]>>1;
                int nl_4=ci->blocksizes[1]>>2;

                /* the overlap/add section */
                if(vd->lW)
                {
                    if(vd->W)
                    {
                        /* large/large */
                        int precopy = 0, postcopy = 0;

                        int window1 = begin > nl_4 ? 0 : FMOD_MIN(nl_4, end) - FMOD_MAX(begin, 0);
                        int window2 = end < nl_4 ? 0 : FMOD_MIN(nl_2, end) - FMOD_MAX(nl_4, begin);

                        int offset = (begin > nl_4) ? (nl_2 - begin) : begin;
                                                
                        float* left = vd->mdctright[i] + (nl_4 - offset);
                        float* right = vd->pcm[i] + offset;

                        float* windowleft = vwin2048 + nl_2 - begin;
                        float* windowright = vwin2048 + begin;

                        //assert(precopy + window1 + window2 + postcopy == n);
                                                
                        fmod_tremor_dsp_lapout(o, windowleft, windowright, left, right, step, precopy, window1, window2, postcopy);

                    }
                    else
                    {
                        /* large/small */
                        int postcopy = 0;

                        int precopy = begin > (nl_4-ns_4) ? 0 : FMOD_MIN(end, (nl_4-ns_4)) - FMOD_MAX(0, begin);

                        int window1 = end < (nl_4-ns_4) || begin > nl_4 ? 0 : FMOD_MIN(nl_4, end) - FMOD_MAX(begin, (nl_4-ns_4));
                        int window2 = end < nl_4 ? 0 : FMOD_MIN((nl_4+ns_4), end) - FMOD_MAX(begin, nl_4);
                        
                        int offsetleft = begin > nl_4 ? nl_2 - begin : begin ;
                        int offsetright = (begin-(nl_4-ns_4)) > ns_4 ?  (ns_2 - (begin-(nl_4-ns_4))) : FMOD_MAX(0, begin-(nl_4-ns_4));

                        float* left = vd->mdctright[i] + nl_4 - offsetleft;
                        float* right = vd->pcm[i] + offsetright;

                        float* windowleft = vwin256 + ns_2 - FMOD_MAX(0, begin - (nl_4-ns_4));
                        float* windowright = vwin256 + FMOD_MAX(0, begin - (nl_4-ns_4));
                        
                        //assert(precopy + window1 + window2 + postcopy == n);
                        fmod_tremor_dsp_lapout(o, windowleft, windowright, left, right, step, precopy, window1, window2, postcopy);                       
                    }
                }
                else
                {
                    if(vd->W)
                    {
                        /* small/large */                                
                        int precopy = 0;

                        int window1 = begin > ns_4 ? 0 : FMOD_MIN(ns_4, end) - FMOD_MAX(begin, 0);
                        int window2 = begin > ns_2 || end < ns_4 ? 0 : FMOD_MIN(ns_2, end) - FMOD_MAX(begin, ns_4);

                        int postcopy = end < ns_2 ? 0 : FMOD_MIN((nl_4+ns_4), end) - FMOD_MAX(begin, ns_2);
                        
                        int offset = (begin > ns_4) ? (ns_2 - begin) : begin;

                        float* left = vd->mdctright[i] + ns_4 - offset;
                        float* right = vd->pcm[i] + (nl_4-ns_4) + offset;

                        float* windowleft = vwin256 + ns_2 - begin;
                        float* windowright = vwin256 + begin;
                        
                        //assert(precopy + window1 + window2 + postcopy == n);
                        fmod_tremor_dsp_lapout(o, windowleft, windowright, left, right, step, precopy, window1, window2, postcopy);
                    }
                    else
                    {
                        /* small/small */
                        int precopy = 0, postcopy = 0;
                        
                        int window1 = begin > ns_4 ? 0 : FMOD_MIN(ns_4, end) - FMOD_MAX(begin, 0);
                        int window2 = end < ns_4 ? 0 : FMOD_MIN(ns_2, end) - FMOD_MAX(begin, ns_4);
                        
                        int offset = (begin > ns_4) ? (ns_2 - begin) : begin;

                        float* left = vd->mdctright[i] + ns_4 - offset;
                        float* right = vd->pcm[i] + offset;

                        float* windowleft = vwin256 + ns_2 - begin;
                        float* windowright = vwin256 + begin;
                        
                        //assert(precopy + window1 + window2 + postcopy == n);
                        fmod_tremor_dsp_lapout(o, windowleft, windowright, left, right, step, precopy, window1, window2, postcopy);
                    }
                }
            }
        }
        return n;
    }
    return 0;
}
#endif

int fmod_tremor_dsp_read(fmod_tremor_dsp_state *v,int s)
{
    if(s && v->out_begin+s>v->out_end)return(OV_EINVAL);
    v->out_begin+=s;
    return(0);
}

long fmod_tremor_packet_blocksize(fmod_tremor_info *vi,fmod_tremor_buffer *opb)
{
    fmod_tremor_codec_setup_info     *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;
    int                  mode;
    int modebits=0;
    int v=ci->modes;


    /* Check the packet type */
    if(fmod_tremor_buffer_read(opb,1)!=0)
    {
        /* Oops.  This is not an audio data packet */
        return(OV_ENOTAUDIO);
    }

    while(v>1)
    {
        modebits++;
        v>>=1;
    }

    /* read our mode and pre/post windowsize */
    mode=fmod_tremor_buffer_read(opb,modebits);
    if(mode==-1)return(OV_EBADPACKET);
    return(ci->blocksizes[ci->mode_param[mode].blockflag]);
}


static int ilog(ogg_uint32_t v)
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

int fmod_tremor_dsp_synthesis(fmod_tremor_dsp_state *vd, fmod_tremor_buffer* pb, int decodep)
{
    fmod_tremor_info *vi=vd->vi;
    fmod_tremor_codec_setup_info *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;
    int mode,i;

    /* Check the packet type */
    if(fmod_tremor_buffer_read(pb,1)!=0)
    {
        /* Oops.  This is not an audio data packet */
        return OV_ENOTAUDIO ;
    }

    /* read our mode and pre/post windowsize */
    mode=fmod_tremor_buffer_read(pb,ilog(ci->modes));
    if(mode==-1 || mode>=ci->modes) return OV_EBADPACKET;

    /* shift information we still need from last window */
    vd->lW=vd->W;
    vd->W=ci->mode_param[mode].blockflag;
    
    for(i = 0; i < vi->channels; i++)
    {
        memcpy(vd->mdctright[i], vd->pcm[i] + (ci->blocksizes[vd->lW]>>2), sizeof(float)*(ci->blocksizes[vd->lW]>>2));
    }

    if(vd->W)
    {
        int temp;
        fmod_tremor_buffer_read(pb,1);
        temp=fmod_tremor_buffer_read(pb,1);
        if(temp==-1) return OV_EBADPACKET;
    }

    /* packet decode and portions of synthesis that rely on only this block */
    if(decodep)
    {
        fmod_tremor_mapping_inverse(vd,pb, ci->map_param+ci->mode_param[mode].mapping);
    }
        
    if(vd->out_begin==-1)
    {
        vd->out_begin=0;
        vd->out_end=0;
    }
    else
    {
        vd->out_begin=0;
        vd->out_end=ci->blocksizes[vd->lW]/4+ci->blocksizes[vd->W]/4;
    }

    
    if(vd->sequence==-1)
    {
        vd->granulepos=-1;
        vd->sample_count=-1;
    }

    vd->sequence++;

    if(vd->sample_count==-1)
    {
        vd->sample_count=0;
    }
    else
    {
        vd->sample_count+=
            ci->blocksizes[vd->lW]/4+ci->blocksizes[vd->W]/4;
    }

    if(vd->granulepos==-1)
    {
        vd->granulepos = 0;
    }
    else
    {
        vd->granulepos+=
            ci->blocksizes[vd->lW]/4+ci->blocksizes[vd->W]/4;        
    }

    return(0);
}

#endif