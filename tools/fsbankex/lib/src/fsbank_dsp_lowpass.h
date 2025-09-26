#ifndef _FSBANK_DSP_LOWPASS_H
#define _FSBANK_DSP_LOWPASS_H

#include "fsbank_misc.h"
#include "fmod_types.h"

namespace FSBANK
{
    #define FSBANK_LOWPASS_MAX_CHANNELS         16   
    #define FSBANK_LOWPASS_DECIMATE_LP_CUTOFF   0.9f
    #define FSBANK_LOWPASS_DECIMATE_LP_STAGES   4
    #define FSBANK_LOWPASS_DECIMATE_LP_ORDER    (2 * FSBANK_LOWPASS_DECIMATE_LP_STAGES)
    #define FSBANK_LOWPASS_DECIMATE_MIN_RATE    4000.0f

    class DSPLowpass
    {
      public:
        
        DSPLowpass();

        FSBANK_RESULT       init(float cutoffFrequency, float sampleRate, FMOD_SOUND_FORMAT srcFormat, unsigned int numChannels);
        FSBANK_RESULT       execute(const void *srcData, float *destData, unsigned int lengthSamples);
        FSBANK_RESULT       executeReverse(const void *srcData, float *destData, unsigned int lengthSamples);
        FSBANK_RESULT       compareWithinThreshold(const void *srcData, const void *filteredData, unsigned int lengthSamples, float minimumSNR, bool *withinThreshold);

    private:
        
        float               mB[FSBANK_LOWPASS_DECIMATE_LP_ORDER + 1];
        float               mA[FSBANK_LOWPASS_DECIMATE_LP_ORDER + 1];
        float               mFilterState[FSBANK_LOWPASS_MAX_CHANNELS][FSBANK_LOWPASS_DECIMATE_LP_ORDER];
        float               mActualCutoff;
        int                 mFilterOrder;
        FMOD_SOUND_FORMAT   mSrcFormat;
        unsigned int        mNumChannels;
        unsigned int        mSrcBytesPerSample;
        bool                mInitialised;

        int                 convolve(float *in1, int len1, float *in2, int len2, float *out);
        int                 butterworth_coefs(int stages, float fc, float fs, float *b, float *a);
        float               apply_df2Trans(float sample, float *b, float *a, float *state, int order);
        FMOD_INLINE float   convertToNormFloat(const char *data, FMOD_SOUND_FORMAT format);
    };
};

#endif // _FSBANK_DSP_LOWPASS_H
