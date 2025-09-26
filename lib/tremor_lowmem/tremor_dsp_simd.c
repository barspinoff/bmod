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

#include <stdlib.h> 
#include <string.h>
#include "tremor_ogg.h"
#include "tremor_mdct.h"
#include "tremor_codec.h"
#include "tremor_codec_internal.h"
#include "tremor_misc.h"
#include "tremor_window_lookup.h"

#include <fmod_settings.h>

#if defined(FMOD_VORBIS_OPTIMISATIONS)

#include <fmod_simd_util.h>

static const fmod_simdu8 GatherPcm16Mono = { SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD0_HWORD2, SHUFFLE_QWORD0_HWORD4, SHUFFLE_QWORD0_HWORD6, SHUFFLE_QWORD1_HWORD0, SHUFFLE_QWORD1_HWORD2, SHUFFLE_QWORD1_HWORD4, SHUFFLE_QWORD1_HWORD6 };

void fmod_tremor_dsp_lapout_mono(ogg_int16_t *pcm, int offset, float* windowleft, float* windowright, float* left, float* right, int precopy, int window1, int window2, int postcopy)
{    
    const int channels_per_sample = 1;
    const int bytes_per_sample = channels_per_sample * sizeof(short);
    const int samples_per_quadword = sizeof(fmod_simd) / bytes_per_sample;

    int i;
    fmod_simd* l = (fmod_simd*)left;
    fmod_simd* r = (fmod_simd*)right;
    fmod_simd* lw = (fmod_simd*)windowleft;
    fmod_simd* rw = (fmod_simd*)windowright;
    
    for (i = 0; i < precopy; i+=samples_per_quadword)
    {
        l-=2;
        {
        const fmod_simd l0 = fmod_simd_float2signed(fmod_simd_reversew(fmod_simd_loadoffset(l, 0)), 31);
        const fmod_simd l1 = fmod_simd_float2signed(fmod_simd_reversew(fmod_simd_loadoffset(l, 16)), 31);
        const fmod_simd p2 = fmod_simd_shuffle(l1, l0, fmod_simd_from_uint8(GatherPcm16Mono));
        const fmod_simd p3 = fmod_simd_slqby(p2, fmod_simd_from_word(offset * bytes_per_sample));
        const int remaining = FMOD_MIN(precopy - i, samples_per_quadword) - offset;
        fmod_simd_storeunaligned_partial(pcm, p3, remaining * bytes_per_sample);
        offset = 0;
        pcm += remaining*channels_per_sample;
        }
    }
    for (i = 0; i < window1; i+=samples_per_quadword)
    {        
        lw-=2;
        l-=2;
        {
        const fmod_simd l0 = fmod_simd_reversew(fmod_simd_loadoffset(l, 0));
        const fmod_simd l1 = fmod_simd_reversew(fmod_simd_loadoffset(l, 16));
        const fmod_simd lw0 = fmod_simd_reversew(fmod_simd_loadoffset(lw, 0));
        const fmod_simd lw1 = fmod_simd_reversew(fmod_simd_loadoffset(lw, 16));
        const fmod_simd r0 = fmod_simd_loadoffset(r, 0);
        const fmod_simd r1 = fmod_simd_loadoffset(r, 16);
        const fmod_simd rw0 = fmod_simd_loadoffset(rw, 0);
        const fmod_simd rw1 = fmod_simd_loadoffset(rw, 16);
                
        const fmod_simd t0 = fmod_simd_mulf(r0, rw0);
        const fmod_simd t1 = fmod_simd_mulf(r1, rw1);
        const fmod_simd t2 = fmod_simd_maddf(lw1, l1, t0);
        const fmod_simd t3 = fmod_simd_maddf(lw0, l0, t1);
        
        const fmod_simd p2 = fmod_simd_shuffle(fmod_simd_float2signed(t2, 31), fmod_simd_float2signed(t3, 31), fmod_simd_from_uint8(GatherPcm16Mono)); 
        
        const fmod_simd p3 = fmod_simd_slqby(p2, fmod_simd_from_word(offset * bytes_per_sample));
        const int remaining = FMOD_MIN(window1 - i, samples_per_quadword) - offset;
        fmod_simd_storeunaligned_partial(pcm, p3, remaining * bytes_per_sample);
        offset = 0;
        pcm += remaining*channels_per_sample;
        }

        rw+=2;
        r+=2;
    }
    for (i = 0; i < window2; i+=samples_per_quadword)
    {
        r-=2;
        lw-=2;        
        {
        const fmod_simd l0 = fmod_simd_loadoffset(l, 0);
        const fmod_simd l1 = fmod_simd_loadoffset(l, 16);
        const fmod_simd lw0 = fmod_simd_reversew(fmod_simd_loadoffset(lw, 0));
        const fmod_simd lw1 = fmod_simd_reversew(fmod_simd_loadoffset(lw, 16));
        const fmod_simd r0 = fmod_simd_reversew(fmod_simd_loadoffset(r, 0));
        const fmod_simd r1 = fmod_simd_reversew(fmod_simd_loadoffset(r, 16));
        const fmod_simd rw0 = fmod_simd_loadoffset(rw, 0);
        const fmod_simd rw1 = fmod_simd_loadoffset(rw, 16);
                
        const fmod_simd t0 = fmod_simd_mulf(r1, rw0);
        const fmod_simd t1 = fmod_simd_mulf(r0, rw1);
        const fmod_simd t2 = fmod_simd_msubf(lw1, l0, t0);
        const fmod_simd t3 = fmod_simd_msubf(lw0, l1, t1);
        const fmod_simd p2 = fmod_simd_shuffle(fmod_simd_float2signed(t2, 31), fmod_simd_float2signed(t3, 31), fmod_simd_from_uint8(GatherPcm16Mono));   
        
        const fmod_simd p3 = fmod_simd_slqby(p2, fmod_simd_from_word(offset * bytes_per_sample));
        const int remaining = FMOD_MIN(window2 - i, samples_per_quadword) - offset;
        fmod_simd_storeunaligned_partial(pcm, p3, remaining * bytes_per_sample);
        offset = 0;
        pcm += remaining*channels_per_sample;
        }

        rw+=2;
        l+=2;
    }
    for (i = 0; i < postcopy; i+=samples_per_quadword)
    {    
        r-=2;
        {
        const fmod_simd r0 = fmod_simd_fneg(fmod_simd_reversew(fmod_simd_loadoffset(r, 0)));
        const fmod_simd r1 = fmod_simd_fneg(fmod_simd_reversew(fmod_simd_loadoffset(r, 16)));

        
        const fmod_simd p2 = fmod_simd_shuffle(fmod_simd_float2signed(r1, 31), fmod_simd_float2signed(r0, 31), fmod_simd_from_uint8(GatherPcm16Mono));
        
        const fmod_simd p3 = fmod_simd_slqby(p2, fmod_simd_from_word(offset * bytes_per_sample));
        const int remaining = FMOD_MIN(postcopy - i, samples_per_quadword) - offset;
        fmod_simd_storeunaligned_partial(pcm, p3, remaining * bytes_per_sample);
        offset = 0;
        pcm += remaining*channels_per_sample;
        }
    }
}


static const fmod_simdu8 GatherPcm16Stereo = { SHUFFLE_QWORD0_HWORD0, SHUFFLE_QWORD1_HWORD0, SHUFFLE_QWORD0_HWORD2, SHUFFLE_QWORD1_HWORD2, SHUFFLE_QWORD0_HWORD4, SHUFFLE_QWORD1_HWORD4, SHUFFLE_QWORD0_HWORD6, SHUFFLE_QWORD1_HWORD6 };


void fmod_tremor_dsp_lapout_stereo(ogg_int16_t *pcm, int offset, float* windowleft, float* windowright, float* left0, float* left1, float* right0, float* right1, int precopy, int window1, int window2, int postcopy)
{    
    const int channels_per_sample = 2;
    const int bytes_per_sample = channels_per_sample * sizeof(short);
    const int samples_per_quadword = sizeof(fmod_simd) / bytes_per_sample;

    // left and right refer to the sides of the window
    // suffix 0 and 1 is channel number
    int i;
    fmod_simd* l0 = (fmod_simd*)left0;
    fmod_simd* r0 = (fmod_simd*)right0;
    fmod_simd* l1 = (fmod_simd*)left1;
    fmod_simd* r1 = (fmod_simd*)right1;
    fmod_simd* lw = (fmod_simd*)windowleft;
    fmod_simd* rw = (fmod_simd*)windowright;

    for (i = 0; i < precopy; i+=samples_per_quadword)
    {
        l0-=1;
        l1-=1;
        {
        const fmod_simd l0_0 = fmod_simd_float2signed(fmod_simd_reversew(fmod_simd_loadoffset(l0, 0)), 31);
        const fmod_simd l1_0 = fmod_simd_float2signed(fmod_simd_reversew(fmod_simd_loadoffset(l1, 0)), 31);
        const fmod_simd p0 = fmod_simd_shuffle(l0_0, l1_0, fmod_simd_from_uint8(GatherPcm16Stereo));
        const fmod_simd p1 = fmod_simd_slqby(p0, fmod_simd_from_word(offset * bytes_per_sample));
        const int remaining = FMOD_MIN(precopy - i, samples_per_quadword) - offset;
        fmod_simd_storeunaligned_partial(pcm, p1, remaining * bytes_per_sample);
        offset = 0;
        pcm += remaining*channels_per_sample;
        }
    }
    for (i = 0; i < window1; i+=samples_per_quadword)
    {        
        lw-=1;
        l0-=1;
        l1-=1;
        {
        const fmod_simd l0_0 = fmod_simd_reversew(fmod_simd_loadoffset(l0, 0));
        const fmod_simd l1_0 = fmod_simd_reversew(fmod_simd_loadoffset(l1, 0));
        const fmod_simd lw0 = fmod_simd_reversew(fmod_simd_loadoffset(lw, 0));
        const fmod_simd r0_0 = fmod_simd_loadoffset(r0, 0);
        const fmod_simd r1_0 = fmod_simd_loadoffset(r1, 0);
        const fmod_simd rw0 = fmod_simd_loadoffset(rw, 0);
                
        const fmod_simd t0 = fmod_simd_mulf(r0_0, rw0);
        const fmod_simd t1 = fmod_simd_mulf(r1_0, rw0);
        const fmod_simd t2 = fmod_simd_maddf(lw0, l0_0, t0);
        const fmod_simd t3 = fmod_simd_maddf(lw0, l1_0, t1);
        
        const fmod_simd p0 = fmod_simd_shuffle(fmod_simd_float2signed(t2, 31), fmod_simd_float2signed(t3, 31), fmod_simd_from_uint8(GatherPcm16Stereo)); 
        
        const fmod_simd p1 = fmod_simd_slqby(p0, fmod_simd_from_word(offset * bytes_per_sample));
        const int remaining = FMOD_MIN(window1 - i, samples_per_quadword) - offset;
        fmod_simd_storeunaligned_partial(pcm, p1, remaining * bytes_per_sample);
        offset = 0;
        pcm += remaining*channels_per_sample;
        }

        rw+=1;
        r0+=1;
        r1+=1;
    }
    for (i = 0; i < window2; i+=samples_per_quadword)
    {
        r0-=1;
        r1-=1;
        lw-=1;        
        {
        const fmod_simd l0_0 = fmod_simd_loadoffset(l0, 0);
        const fmod_simd l1_0 = fmod_simd_loadoffset(l1, 0);
        const fmod_simd lw0 = fmod_simd_reversew(fmod_simd_loadoffset(lw, 0));
        const fmod_simd r0_0 = fmod_simd_reversew(fmod_simd_loadoffset(r0, 0));
        const fmod_simd r1_0 = fmod_simd_reversew(fmod_simd_loadoffset(r1, 0));
        const fmod_simd rw0 = fmod_simd_loadoffset(rw, 0);
                
        const fmod_simd t0 = fmod_simd_mulf(r0_0, rw0);
        const fmod_simd t1 = fmod_simd_mulf(r1_0, rw0);
        const fmod_simd t2 = fmod_simd_msubf(lw0, l0_0, t0);
        const fmod_simd t3 = fmod_simd_msubf(lw0, l1_0, t1);
        const fmod_simd p0 = fmod_simd_shuffle(fmod_simd_float2signed(t2, 31), fmod_simd_float2signed(t3, 31), fmod_simd_from_uint8(GatherPcm16Stereo));   
        
        const fmod_simd p1 = fmod_simd_slqby(p0, fmod_simd_from_word(offset * bytes_per_sample));
        const int remaining = FMOD_MIN(window2 - i, samples_per_quadword) - offset;
        fmod_simd_storeunaligned_partial(pcm, p1, remaining * bytes_per_sample);
        offset = 0;
        pcm += remaining*channels_per_sample;
        }

        rw+=1;
        l0+=1;
        l1+=1;
    }
    for (i = 0; i < postcopy; i+=samples_per_quadword)
    {    
        r0-=1;
        r1-=1;
        {
        const fmod_simd r0_0 = fmod_simd_fneg(fmod_simd_reversew(fmod_simd_loadoffset(r0, 0)));
        const fmod_simd r1_0 = fmod_simd_fneg(fmod_simd_reversew(fmod_simd_loadoffset(r1, 0)));

        
        const fmod_simd p0 = fmod_simd_shuffle(fmod_simd_float2signed(r0_0, 31), fmod_simd_float2signed(r1_0, 31), fmod_simd_from_uint8(GatherPcm16Stereo));
        
        const fmod_simd p1 = fmod_simd_slqby(p0, fmod_simd_from_word(offset * bytes_per_sample));
        const int remaining = FMOD_MIN(postcopy - i, samples_per_quadword) - offset;
        fmod_simd_storeunaligned_partial(pcm, p1, remaining * bytes_per_sample);
        offset = 0;
        pcm += remaining*channels_per_sample;
        }
    }
}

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
            int begin,end;
            int output_dummy_samples=0;
            int sample_alignment;
            int ns_2=ci->blocksizes[0]>>1;
            int ns_4=ci->blocksizes[0]>>2;
            int nl_2=ci->blocksizes[1]>>1;
            int nl_4=ci->blocksizes[1]>>2;

            if(n > samples)
            {
                n = samples;
            }
            begin = vd->out_begin;
            end = vd->out_begin + n;

            // optimised mono and stero version have extra alignment requirements
            if (vi->channels <= 2)
            {
                sample_alignment = (sizeof(fmod_simd) / sizeof(short)) / vi->channels;            
                output_dummy_samples = begin & (sample_alignment - 1);
                begin &= ~(sample_alignment - 1);
            }          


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

                    float* windowleft = vwin2048 + nl_2 - begin;
                    float* windowright = vwin2048 + begin;

                    if (vi->channels == 1)
                    {
                        float* left = vd->mdctright[0] + (nl_4 - offset);
                        float* right = vd->pcm[0] + offset;
                        fmod_tremor_dsp_lapout_mono(pcm, output_dummy_samples, windowleft, windowright, left, right, precopy, window1, window2, postcopy);
                    }
                    else if (vi->channels == 2)
                    {
                        float* left0 = vd->mdctright[0] + (nl_4 - offset);
                        float* right0 = vd->pcm[0] + offset;
                        float* left1 = vd->mdctright[1] + (nl_4 - offset);
                        float* right1 = vd->pcm[1] + offset;
                        fmod_tremor_dsp_lapout_stereo(pcm, output_dummy_samples, windowleft, windowright, left0, left1, right0, right1, precopy, window1, window2, postcopy);
                    }
                    else
                    {
                        for (i = 0; i < vi->channels; i++)
                        {
                            float* left = vd->mdctright[i] + (nl_4 - offset);
                            float* right = vd->pcm[i] + offset;
                            
                            fmod_tremor_dsp_lapout(pcm+i, windowleft, windowright, left, right, vi->channels, precopy, window1, window2, postcopy);
                        }
                    }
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
                    
                    float* windowleft = vwin256 + ns_2 - FMOD_MAX(0, begin - (nl_4-ns_4));
                    float* windowright = vwin256 + FMOD_MAX(0, begin - (nl_4-ns_4));
                        
                    if (vi->channels == 1)
                    {
                        float* left = vd->mdctright[0] + (nl_4 - offsetleft);
                        float* right = vd->pcm[0] + offsetright;
                        fmod_tremor_dsp_lapout_mono(pcm, output_dummy_samples, windowleft, windowright, left, right, precopy, window1, window2, postcopy);
                    }
                    else if (vi->channels == 2)
                    {
                        float* left0 = vd->mdctright[0] + (nl_4 - offsetleft);
                        float* right0 = vd->pcm[0] + offsetright;
                        float* left1 = vd->mdctright[1] + (nl_4 - offsetleft);
                        float* right1 = vd->pcm[1] + offsetright;
                        fmod_tremor_dsp_lapout_stereo(pcm, output_dummy_samples, windowleft, windowright, left0, left1, right0, right1, precopy, window1, window2, postcopy);
                    }
                    else
                    {
                        for (i = 0; i < vi->channels; i++)
                        {
                            float* left = vd->mdctright[i] + (nl_4 - offsetleft);
                            float* right = vd->pcm[i] + offsetright;
                            
                            fmod_tremor_dsp_lapout(pcm+i, windowleft, windowright, left, right, vi->channels, precopy, window1, window2, postcopy);
                        }
                    }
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
                    
                    float* windowleft = vwin256 + ns_2 - begin;
                    float* windowright = vwin256 + begin;
                        
                    if (vi->channels == 1)
                    {
                        float* left = vd->mdctright[0] + ns_4 - offset;
                        float* right = vd->pcm[0] + (nl_4-ns_4) + offset;
                        fmod_tremor_dsp_lapout_mono(pcm, output_dummy_samples, windowleft, windowright, left, right, precopy, window1, window2, postcopy);
                    }
                    else if (vi->channels == 2)
                    {
                        float* left0 = vd->mdctright[0] + ns_4 - offset;
                        float* right0 = vd->pcm[0] + (nl_4-ns_4) + offset;
                        float* left1 = vd->mdctright[1] + ns_4 - offset;
                        float* right1 = vd->pcm[1] + (nl_4-ns_4) + offset;
                        fmod_tremor_dsp_lapout_stereo(pcm, output_dummy_samples, windowleft, windowright, left0, left1, right0, right1, precopy, window1, window2, postcopy);
                    }
                    else
                    {
                        for (i = 0; i < vi->channels; i++)
                        {
                            float* left = vd->mdctright[i] + ns_4 - offset;
                            float* right = vd->pcm[i] + (nl_4-ns_4) + offset;
                            
                            fmod_tremor_dsp_lapout(pcm+i, windowleft, windowright, left, right, vi->channels, precopy, window1, window2, postcopy);
                        }
                    }
                }
                else
                {
                    /* small/small */
                    int precopy = 0, postcopy = 0;
                        
                    int window1 = begin > ns_4 ? 0 : FMOD_MIN(ns_4, end) - FMOD_MAX(begin, 0);
                    int window2 = end < ns_4 ? 0 : FMOD_MIN(ns_2, end) - FMOD_MAX(begin, ns_4);
                        
                    int offset = (begin > ns_4) ? (ns_2 - begin) : begin;
                    
                    float* windowleft = vwin256 + ns_2 - begin;
                    float* windowright = vwin256 + begin;
                        
                    if (vi->channels == 1)
                    {
                        float* left = vd->mdctright[0] + ns_4 - offset;
                        float* right = vd->pcm[0] + offset;
                        fmod_tremor_dsp_lapout_mono(pcm, output_dummy_samples, windowleft, windowright, left, right, precopy, window1, window2, postcopy);
                    }
                    else if (vi->channels == 2)
                    {
                        float* left0 = vd->mdctright[0] + ns_4 - offset;
                        float* right0 = vd->pcm[0] + offset;
                        float* left1 = vd->mdctright[1] + ns_4 - offset;
                        float* right1 = vd->pcm[1] + offset;
                        fmod_tremor_dsp_lapout_stereo(pcm, output_dummy_samples, windowleft, windowright, left0, left1, right0, right1, precopy, window1, window2, postcopy);
                    }
                    else
                    {
                        for (i = 0; i < vi->channels; i++)
                        {
                            float* left = vd->mdctright[i] + ns_4 - offset;
                            float* right = vd->pcm[i] + offset;
                            
                            fmod_tremor_dsp_lapout(pcm+i, windowleft, windowright, left, right, vi->channels, precopy, window1, window2, postcopy);
                        }
                    }
                }
            }
        }
        return n;
    }
    return 0;
}

#endif