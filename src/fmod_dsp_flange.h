#ifndef _FMOD_DSP_FLANGE_H
#define _FMOD_DSP_FLANGE_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_FLANGE

#include "fmod.h"
#include "fmod_dsp_filter.h"

namespace FMOD
{   
    const int DSP_FLANGE_COSTABBITS = 13;
    const int DSP_FLANGE_COSTABSIZE = (1 << DSP_FLANGE_COSTABBITS);
    const int DSP_FLANGE_TABLERANGE = (DSP_FLANGE_COSTABSIZE * 4);
    const int DSP_FLANGE_TABLEMASK  = (DSP_FLANGE_TABLERANGE - 1);
    const float DSP_FLANGE_MAXDELAY = 40.0f;
    const float DSP_FLANGE_SCALE    = 16384.0f;    /* 15 bit instead of 32bit, to allow for clipping.  Trade off is 1 bit precision. */

    #if !defined(PLATFORM_PS3) && !defined(PLATFORM_WINDOWS_PS3MODE)
    #define DSP_FLANGE_USECOSTAB
    #endif
    //#define FLANGE_USEFLOAT

    class DSPFlange : public DSPFilter
    {
      private:

        float           mDepth;
        float           mDepthUpdate;
        float           mDryMix;
        float           mDryMixUpdate;
        float           mWetMix;
        float           mWetMixUpdate;
        float           mRateHz;
        float           mRateHzUpdate;
    
#if defined(PLATFORM_PS3) || defined(PLATFORM_WINDOWS_PS3MODE)
        signed short    FMOD_PPCALIGN16(mFlangeBufferMem[16384]); //32768 bytes
#else
        void           *mFlangeBufferMem;
#endif
        #ifdef FLANGE_USEFLOAT
        float          *mFlangeBuffer;
        #else
        signed short   *mFlangeBuffer;
        #endif

        unsigned int    FMOD_PPCALIGN16(mFlangeBufferLength);
        unsigned int    FMOD_PPCALIGN16(mFlangeBufferLengthBytes);
        unsigned int    FMOD_PPCALIGN16(mFlangeBufferPosition);
        float           FMOD_PPCALIGN16(mFlangeTick);
        float           FMOD_PPCALIGN16(mFlangeSpeed);
        float           FMOD_PPCALIGN16(mDepthSamples);
        float           FMOD_PPCALIGN16(mDepthSamplesCurrent);
        int             FMOD_PPCALIGN16(mOutputRate);

#ifdef DSP_FLANGE_USECOSTAB
        float mCosTab[DSP_FLANGE_COSTABSIZE];

        FMOD_INLINE float cosine(float x)
        {
            int y;

            x *= DSP_FLANGE_TABLERANGE;
            y = (int)x;
            if (y < 0)
            {
                y = -y; 
            }

            y &= DSP_FLANGE_TABLEMASK;
            switch (y >> DSP_FLANGE_COSTABBITS)
            {
                case 0 : return  mCosTab[y]; 
                case 1 : return -mCosTab[(DSP_FLANGE_COSTABSIZE - 1) - (y - (DSP_FLANGE_COSTABSIZE * 1))]; 
                case 2 : return -mCosTab[                              (y - (DSP_FLANGE_COSTABSIZE * 2))]; 
                case 3 : return  mCosTab[(DSP_FLANGE_COSTABSIZE - 1) - (y - (DSP_FLANGE_COSTABSIZE * 3))]; 
            }

            return 0.0f;
        }
        FMOD_INLINE float sine(float x)    { return cosine(x - 0.25f); }
#else
        FMOD_INLINE float cosine(float _x) { return FMOD_COS((_x) * FMOD_PI2); }
        FMOD_INLINE float sine(float _x)   { return FMOD_SIN((_x) * FMOD_PI2); }
#endif

        FMOD_RESULT     createInternal();
        FMOD_RESULT     releaseInternal();
        FMOD_RESULT     resetInternal();
        FMOD_RESULT     readInternal(float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels);
        FMOD_RESULT     setParameterInternal(int index, float value);
        FMOD_RESULT     getParameterInternal(int index, float *value, char *valuestr);

      public:

        static FMOD_DSP_DESCRIPTION_EX *getDescriptionEx();        

        static FMOD_RESULT F_CALLBACK createCallback(FMOD_DSP_STATE *dsp);
        static FMOD_RESULT F_CALLBACK releaseCallback(FMOD_DSP_STATE *dsp);
        static FMOD_RESULT F_CALLBACK resetCallback(FMOD_DSP_STATE *dsp);
        static FMOD_RESULT F_CALLBACK readCallback(FMOD_DSP_STATE *dsp, float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels);
        static FMOD_RESULT F_CALLBACK setParameterCallback(FMOD_DSP_STATE *dsp, int index, float value);
        static FMOD_RESULT F_CALLBACK getParameterCallback(FMOD_DSP_STATE *dsp, int index, float *value, char *valuestr);
#ifdef FMOD_SUPPORT_MEMORYTRACKER
        static FMOD_RESULT F_CALLBACK getMemoryUsedCallback(FMOD_DSP_STATE *dsp, MemoryTracker *tracker);
#endif
    };
}

#endif

#endif  

