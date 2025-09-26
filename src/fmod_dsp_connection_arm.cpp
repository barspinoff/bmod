#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_SIMD

#include "fmod_dsp_connectioni.h"
#include "fmod_os_misc.h"

extern "C"
{

#ifdef FMOD_SUPPORT_VFP
void FMOD_DSP_Connection_MixMonoToStereo_VFP(float **inbuffer, float **outbuffer, unsigned int length, float lvolume, float rvolume);
void FMOD_DSP_Connection_MixStereoToStereo_VFP(float **inbuffer, float **outbuffer, unsigned int length, float lvolume, float rvolume);
#endif
#ifdef FMOD_SUPPORT_NEON
void FMOD_DSP_Connection_MixMonoToStereo_Neon(float **inbuffer, float **outbuffer, unsigned int length, float lvolume, float rvolume);
void FMOD_DSP_Connection_MixStereoToStereo_Neon(float **inbuffer, float **outbuffer, unsigned int length, float lvolume, float rvolume);
#endif

void FMOD_DSP_Connection_MixMonoToStereo_SIMD(float *inbuffer, float *outbuffer, unsigned int length, float lvolume, float rvolume)
{
    unsigned int len = length >> 3; // Process 8 frames per loop
    
    if (len)
    {
        if (0) { }
#ifdef FMOD_SUPPORT_NEON
        else if (FMOD_OS_SupportsNeon())
        {
            FMOD_DSP_Connection_MixMonoToStereo_Neon(&inbuffer, &outbuffer, len, lvolume, rvolume);
        }
#endif
#ifdef FMOD_SUPPORT_VFP
        else
        {
            FMOD_DSP_Connection_MixMonoToStereo_VFP(&inbuffer, &outbuffer, len, lvolume, rvolume);
        }
#endif
    }

    len = length & 7;
    while (len)
    {
        outbuffer[0] += (inbuffer[0] * lvolume);
        outbuffer[1] += (inbuffer[0] * rvolume);
        
        inbuffer  += 1;
        outbuffer += 2;
        len       --;
    }
}
    

void FMOD_DSP_Connection_MixStereoToStereo_SIMD(float *inbuffer, float *outbuffer, unsigned int length, float lvolume, float rvolume)
{
    unsigned int len = length >> 2; // Process 4 frames per loop

    if (len)
    {
        if (0) { }
#ifdef FMOD_SUPPORT_NEON
        else if (FMOD_OS_SupportsNeon())
        {
            FMOD_DSP_Connection_MixStereoToStereo_Neon(&inbuffer, &outbuffer, len, lvolume, rvolume);
        }
#endif
#ifdef FMOD_SUPPORT_VFP
        else
        {
            FMOD_DSP_Connection_MixStereoToStereo_VFP(&inbuffer, &outbuffer, len, lvolume, rvolume);
        }
#endif
    }

    len = length & 3;
    while (len)
    {
        outbuffer[0] += (inbuffer[0] * lvolume);
        outbuffer[1] += (inbuffer[1] * rvolume);
        
        inbuffer  += 2;
        outbuffer += 2;
        len       --;
    }
}


void FMOD_DSP_Connection_MixMonoTo5_1_SIMD(float *inbuffer, float *outbuffer, unsigned int length, float *volume0to3, float *volume4to1, float *volume2to5)
{
    float l00 = volume0to3[0];
    float l10 = volume0to3[1];
    float l20 = volume0to3[2];
    float l30 = volume0to3[3];
    float l40 = volume4to1[0];
    float l50 = volume4to1[1];
    
    unsigned int len = length >> 2;
    while (len)
    {               
        outbuffer[0]  += (inbuffer[0] * l00);
        outbuffer[1]  += (inbuffer[0] * l10);
        outbuffer[2]  += (inbuffer[0] * l20);
        outbuffer[3]  += (inbuffer[0] * l30);
        
        outbuffer[4]  += (inbuffer[0] * l40);
        outbuffer[5]  += (inbuffer[0] * l50);
        outbuffer[6]  += (inbuffer[1] * l00);
        outbuffer[7]  += (inbuffer[1] * l10);
        
        outbuffer[8]  += (inbuffer[1] * l20);
        outbuffer[9]  += (inbuffer[1] * l30);
        outbuffer[10] += (inbuffer[1] * l40);
        outbuffer[11] += (inbuffer[1] * l50);

        outbuffer[12]  += (inbuffer[2] * l00);
        outbuffer[13]  += (inbuffer[2] * l10);
        outbuffer[14]  += (inbuffer[2] * l20);
        outbuffer[15]  += (inbuffer[2] * l30);
        
        outbuffer[16]  += (inbuffer[2] * l40);
        outbuffer[17]  += (inbuffer[2] * l50);
        outbuffer[18]  += (inbuffer[3] * l00);
        outbuffer[19]  += (inbuffer[3] * l10);
        
        outbuffer[20]  += (inbuffer[3] * l20);
        outbuffer[21]  += (inbuffer[3] * l30);
        outbuffer[22]  += (inbuffer[3] * l40);
        outbuffer[23]  += (inbuffer[3] * l50);
        
        outbuffer += 24;
        inbuffer  += 4;
        
        len--;
    }

    len = length & 3;
    if (len)
    {
        while (len)
        {
            outbuffer[0]  += (inbuffer[0] * l00);
            outbuffer[1]  += (inbuffer[0] * l10);
            outbuffer[2]  += (inbuffer[0] * l20);
            outbuffer[3]  += (inbuffer[0] * l30);
            outbuffer[4]  += (inbuffer[0] * l40);
            outbuffer[5]  += (inbuffer[0] * l50);

            inbuffer  ++;
            outbuffer +=6;
            len       --;
        }
    }
}


void FMOD_DSP_Connection_Mix5_1To5_1_SIMD(float *inbuffer, float *outbuffer, unsigned int length, float *volume0to3, float *volume4to1, float *volume2to5)
{
    float l[6];
    l[0] = volume0to3[0];
    l[1] = volume0to3[1];
    l[2] = volume0to3[2];
    l[3] = volume0to3[3];
    l[4] = volume4to1[0];
    l[5] = volume4to1[1];
         
    unsigned int len = length >> 2;
    while (len)
    {                   
        outbuffer[0]  += (inbuffer[0]  * l[0]);
        outbuffer[1]  += (inbuffer[1]  * l[1]);
        outbuffer[2]  += (inbuffer[2]  * l[2]);
        outbuffer[3]  += (inbuffer[3]  * l[3]);
        outbuffer[4]  += (inbuffer[4]  * l[4]);
        outbuffer[5]  += (inbuffer[5]  * l[5]);
        outbuffer[6]  += (inbuffer[6]  * l[0]);
        outbuffer[7]  += (inbuffer[7]  * l[1]);
        outbuffer[8]  += (inbuffer[8]  * l[2]);
        outbuffer[9]  += (inbuffer[9]  * l[3]);
        outbuffer[10] += (inbuffer[10] * l[4]);
        outbuffer[11] += (inbuffer[11] * l[5]);

        outbuffer[12]  += (inbuffer[12] * l[0]);
        outbuffer[13]  += (inbuffer[13] * l[1]);
        outbuffer[14]  += (inbuffer[14] * l[2]);
        outbuffer[15]  += (inbuffer[15] * l[3]);
        outbuffer[16]  += (inbuffer[16] * l[4]);
        outbuffer[17]  += (inbuffer[17] * l[5]);
        outbuffer[18]  += (inbuffer[18] * l[0]);
        outbuffer[19]  += (inbuffer[19] * l[1]);
        outbuffer[20]  += (inbuffer[20] * l[2]);
        outbuffer[21]  += (inbuffer[21] * l[3]);
        outbuffer[22]  += (inbuffer[22] * l[4]);
        outbuffer[23]  += (inbuffer[23] * l[5]);
    
        outbuffer += 24;
        inbuffer += 24;
        len--;
    }

    len = length & 3;
    if (len)
    {
        while (len)
        {
            outbuffer[0]  += (inbuffer[0] * l[0]);
            outbuffer[1]  += (inbuffer[1] * l[1]);
            outbuffer[2]  += (inbuffer[2] * l[2]);
            outbuffer[3]  += (inbuffer[3] * l[3]);
            outbuffer[4]  += (inbuffer[4] * l[4]);
            outbuffer[5]  += (inbuffer[5] * l[5]);

            inbuffer  +=6;
            outbuffer +=6;
            len       --;
        }
    }
}

}   /* extern "C" */

#endif  /* FMOD_SUPPORT_SIMD */

