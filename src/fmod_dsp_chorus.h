#ifndef _FMOD_DSP_CHORUS_H
#define _FMOD_DSP_CHORUS_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_CHORUS

#include "fmod.h"
#include "fmod_dsp_filter.h"
        
namespace FMOD
{   
    const int DSP_CHORUS_COSTABBITS = 13;
    const int DSP_CHORUS_COSTABSIZE = (1 << DSP_CHORUS_COSTABBITS);
    const int DSP_CHORUS_TABLERANGE = (DSP_CHORUS_COSTABSIZE * 4);
    const int DSP_CHORUS_TABLEMASK  = (DSP_CHORUS_TABLERANGE - 1);
    const float DSP_CHORUS_MAXDELAY = 100.0f;
    const float DSP_CHORUS_SCALE    = 16384.0f;    /* 15 bit instead of 32bit, to allow for clipping.  Trade off is 1 bit precision. */

    #define TEMPBUFFSAMPLES     256
    #define TEMPBUFFHALFSAMPLES TEMPBUFFSAMPLES / 2
    //#define CHORUS_USEFLOAT

    #if !defined(PLATFORM_PS3) && !defined(PLATFORM_WINDOWS_PS3MODE)
    #define DSP_CHORUS_USECOSTAB
    #endif

    class DSPChorus : public DSPFilter
    {
      private:

        FMOD_PPCALIGN16(float           mDepth);
        FMOD_PPCALIGN16(float           mDepthUpdate);
        FMOD_PPCALIGN16(float           mDryMix);
        FMOD_PPCALIGN16(float           mDryMixUpdate);
        FMOD_PPCALIGN16(float           mWetMix[3]);
        FMOD_PPCALIGN16(float           mWetMixUpdate[3]);
        FMOD_PPCALIGN16(float           mFeedback);
        FMOD_PPCALIGN16(float           mFeedbackUpdate);
        FMOD_PPCALIGN16(float           mDelay);
        FMOD_PPCALIGN16(float           mDelayUpdate);
        FMOD_PPCALIGN16(float           mRateHz);
        FMOD_PPCALIGN16(float           mRateHzUpdate);

        #ifdef CHORUS_USEFLOAT
        FMOD_PPCALIGN16(float          *mChorusBuffer);
        #else
        FMOD_PPCALIGN16(signed short   *mChorusBuffer);
        #endif

#ifdef PLATFORM_PS3
        #define CHORUSBUFFERMEM_MAX 77824
        FMOD_PPCALIGN16(char            mChorusBufferMem[CHORUSBUFFERMEM_MAX]);
#else
        FMOD_PPCALIGN16(void           *mChorusBufferMem);
#endif
        FMOD_PPCALIGN16(unsigned int    mChorusBufferLength);
        FMOD_PPCALIGN16(unsigned int    mChorusBufferLengthBytes);
        FMOD_PPCALIGN16(unsigned int    mChorusBufferPosition);
        FMOD_PPCALIGN16(float           mChorusTick);
        FMOD_PPCALIGN16(float           mChorusSpeed);
        FMOD_PPCALIGN16(int             mOutputRate);
        FMOD_PPCALIGN16(float           mDepthSamples);
        FMOD_PPCALIGN16(float           mDepthSamplesCurrent);
        FMOD_PPCALIGN16(float           mPhase[3]);
		unsigned short					mOldSpeakerMask;

#ifdef DSP_CHORUS_USECOSTAB
        float mCosTab[DSP_CHORUS_COSTABSIZE];

        FMOD_INLINE float cosine(float x)
        {
            int y;

            x *= DSP_CHORUS_TABLERANGE;
            y = (int)x;
            if (y < 0)
            {
                y = -y; 
            }

            y &= DSP_CHORUS_TABLEMASK;
            switch (y >> DSP_CHORUS_COSTABBITS)
            {
                case 0 : return  mCosTab[y]; 
                case 1 : return -mCosTab[(DSP_CHORUS_COSTABSIZE - 1) - (y - (DSP_CHORUS_COSTABSIZE * 1))]; 
                case 2 : return -mCosTab[                              (y - (DSP_CHORUS_COSTABSIZE * 2))]; 
                case 3 : return  mCosTab[(DSP_CHORUS_COSTABSIZE - 1) - (y - (DSP_CHORUS_COSTABSIZE * 3))]; 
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

