#ifndef _FSBANK_DSP_RESAMPLER_H
#define _FSBANK_DSP_RESAMPLER_H

#include "fsbank_misc.h"
#include "fmod_types.h"

namespace FSBANK
{
    class DSPResampler
    {
      public:
        
        DSPResampler();

        FSBANK_RESULT       init(double ratio, FMOD_SOUND_FORMAT srcFormat, unsigned int numChannels);
        FSBANK_RESULT       execute(const void *srcData, float *destData, unsigned int lengthSamples);

    private:

        FMOD_SINT64P        mResampleSpeed;
        FMOD_SOUND_FORMAT   mSrcFormat;
        unsigned int        mNumChannels;
        bool                mInitialised;
    };
};

#endif // _FSBANK_DSP_RESAMPLER_H
