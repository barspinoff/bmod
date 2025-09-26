#include "fsbank_dsp_resampler.h"
#include "fmod_dsp_resampler_spline.h"

namespace FSBANK
{

DSPResampler::DSPResampler()
{
    mResampleSpeed.mValue   = (FMOD_SINT64)0;
    mSrcFormat              = FMOD_SOUND_FORMAT_NONE;
    mNumChannels            = 0;
    mInitialised            = false;
}


FSBANK_RESULT DSPResampler::init(double ratio, FMOD_SOUND_FORMAT srcFormat, unsigned int numChannels)
{
    mResampleSpeed.mValue   = (FMOD_SINT64)(ratio * 4294967296.0);
    mSrcFormat              = srcFormat;
    mNumChannels            = numChannels;
    mInitialised            = true;
    
    return FSBANK_OK;
}


FSBANK_RESULT DSPResampler::execute(const void *srcData, float *destData, unsigned int lengthSamples)
{
    FMOD_UINT64P resamplePosition = {0};

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    FMOD_Resampler_Spline(destData, lengthSamples, (void *)srcData, mSrcFormat, &resamplePosition, &mResampleSpeed, mNumChannels);
    return FSBANK_OK;
}

};
