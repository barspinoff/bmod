#include "fsbank_dsp_lowpass.h"
#include "fmod_soundi.h"

namespace FSBANK
{

DSPLowpass::DSPLowpass()
{
    FMOD_memset(&mB, 0, sizeof(mB));
    FMOD_memset(&mA, 0, sizeof(mA));
    FMOD_memset(&mFilterState, 0, sizeof(mFilterState));
    
    mActualCutoff       = 0.0f;
    mFilterOrder        = 0;
    mSrcFormat          = FMOD_SOUND_FORMAT_NONE;
    mNumChannels        = 0;
    mSrcBytesPerSample  = 0;
    mInitialised        = false;
}


FSBANK_RESULT DSPLowpass::init(float cutoffFrequency, float sampleRate, FMOD_SOUND_FORMAT srcFormat, unsigned int numChannels)
{
    FMOD_RESULT fmResult            = FMOD_OK;
    int         srcBitsPerSample    = 0;

    if (numChannels > FSBANK_LOWPASS_MAX_CHANNELS)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM); ;
    }

    FMOD_memset(mFilterState, 0, sizeof(mFilterState));

    fmResult = FMOD::SoundI::getBitsFromFormat(srcFormat, &srcBitsPerSample);
    FMOD_ERRCHECK(fmResult);

    mActualCutoff       = FSBANK_LOWPASS_DECIMATE_LP_CUTOFF * cutoffFrequency;
    mFilterOrder        = butterworth_coefs(FSBANK_LOWPASS_DECIMATE_LP_STAGES, mActualCutoff, sampleRate, mB, mA);
    mSrcFormat          = srcFormat;
    mNumChannels        = numChannels;
    mSrcBytesPerSample  = srcBitsPerSample / 8;
    mInitialised        = true;

    return FSBANK_OK;
}


FSBANK_RESULT DSPLowpass::execute(const void *srcData, float *destData, unsigned int lengthSamples)
{
    const char  *srcDataPtr     = (const char *)srcData;
    float       *destDataPtr    = destData;
    
    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    for (unsigned int sample = 0; sample < lengthSamples; sample++)
    {
        for (unsigned int channel = 0; channel < mNumChannels; channel++)
        {
            float value = convertToNormFloat(srcDataPtr, mSrcFormat);

            *destDataPtr = apply_df2Trans(value, mB, mA, mFilterState[channel], mFilterOrder);
            
            srcDataPtr  += mSrcBytesPerSample;
            destDataPtr += 1;
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT DSPLowpass::executeReverse(const void *srcData, float *destData, unsigned int lengthSamples)
{
    const char  *srcDataPtr     = (const char *)srcData + (lengthSamples * mNumChannels * mSrcBytesPerSample) - mSrcBytesPerSample;
    float       *destDataPtr    = destData + (lengthSamples * mNumChannels) - 1;
    
    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    for (int sample = lengthSamples - 1; sample >= 0; sample--)
    {
        for (int channel = mNumChannels - 1; channel >= 0; channel--)
        {   
            float value = convertToNormFloat(srcDataPtr, mSrcFormat);

            *destDataPtr = apply_df2Trans(value, mB, mA, mFilterState[channel], mFilterOrder);

            srcDataPtr  -= mSrcBytesPerSample;
            destDataPtr -= 1;
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT DSPLowpass::compareWithinThreshold(const void *srcData, const void *filteredData, unsigned int lengthSamples, float minimumSNR, bool *withinThreshold)
{
    const unsigned int  startEndOffset  = 2 * FSBANK_LOWPASS_DECIMATE_LP_ORDER; // Compensate for the filter ramping up
    const char         *srcDataPtr      = (const char *)srcData;
    const float        *filteredDataPtr = (const float *)filteredData;
    float               threshold       = FMOD_POW(10.0f, (-minimumSNR / 10.0f)); // Noise power threshold from dB
    float               noiseEnergy     = 0.0f;
    float               inputEnergy     = 0.0f;
    
    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    for (unsigned int sample = startEndOffset; sample < lengthSamples - startEndOffset; sample++)
    {
        for (unsigned int channel = 0; channel < mNumChannels; channel++)
        {
            float value = convertToNormFloat(srcDataPtr, mSrcFormat); 

            noiseEnergy     += (value - *filteredDataPtr) * (value - *filteredDataPtr);
            inputEnergy     += value * value;
            
            srcDataPtr      += mSrcBytesPerSample;
            filteredDataPtr += 1;
        }
    }

    *withinThreshold = (noiseEnergy <= threshold * inputEnergy);
    return FSBANK_OK;
}


int DSPLowpass::convolve(float *in1, int len1, float *in2, int len2, float *out)
{
    int convlen = len1 + len2 - 1;

    for (int i = 0; i < convlen; i++)
    {
	    float sum = 0.0f;

        int n_lo = i - len2 + 1;
        if (n_lo < 0)
        {
            n_lo = 0;
        }

	    int n_hi = len1 - 1;
        if (n_hi > i)
        {
            n_hi = i;
        }

	    float *p1 = in1 + n_lo;
	    float *p2 = in2 + i - n_lo;
	    for (int n = n_lo; n <= n_hi; n++)
        {
		    sum += *p1 * *p2;
		    p1++;
		    p2--;
		}

	    *out++ = sum;
	}

    return convlen;
}


int DSPLowpass::butterworth_coefs(int stages, float fc, float fs, float *b, float *a)
{
    static const int maxstages = 4;
    static const float damp[maxstages][maxstages] = {{  0.7071067812f,  0.0f,           0.0f,           0.0f},
                                                    {   0.3826834324f,  0.9238795325f,  0.0f,           0.0f},
                                                    {   0.2588190451f,  0.7071067812f,  0.9659258263f,  0.0f},
                                                    {   0.1950903220f,  0.5555702330f,  0.8314696123f,  0.9807852804f}};
    float biquad_b[3], biquad_a[3];
    float conv_b[2 * maxstages + 1];
    float conv_a[2 * maxstages + 1];

    if (stages > maxstages)
    {
        stages = maxstages;
    }
    else if (stages < 1)
    {
        stages = 1;
    }

    if ((fc <= 0.0f) || (fs <= 0.0f))
    {
        return 0;
    }

    if (fc > fs * 0.5f)
    {
        fc = fs * 0.5f;
    }

    // limit stages to prevent HF instability and resonance
    // these cutoffs are arbitrary for now and should be looked into
    if (fc < 0.05f * fs && stages > 2)
    {
        stages = 2;
    }
    else if (fc < 0.1f * fs && stages > 3)
    {
        stages = 3;
    }

    float c = 1.0f / FMOD_TAN(FMOD_PI * fc / fs);
    float cc = c * c;

    conv_b[0] = 1.0f;
    conv_a[0] = 1.0f;
    int convcoefs = 1;

    for (int n = 0; n < stages; n++)
    {
        float d = damp[stages-1][n];

        biquad_b[0] = 1.0f / (1.0f + 2.0f*d*c + cc);
        biquad_b[1] = 2.0f * biquad_b[0];
        biquad_b[2] = biquad_b[0];

        biquad_a[0] = 1.0f;
        biquad_a[1] = 2.0f * biquad_b[0] * (1.0f - cc);
        biquad_a[2] = biquad_b[0] * (1.0f - 2.0f * d*c + cc);

        convolve(biquad_b, 3, conv_b, convcoefs, b);
        convcoefs = convolve(biquad_a, 3, conv_a, convcoefs, a);

        for(int i = 0; i < convcoefs; i++)
        {
            conv_b[i] = b[i];
            conv_a[i] = a[i];
        }
    }

    return convcoefs - 1; // return filter order
}


float DSPLowpass::apply_df2Trans(float sample, float *b, float *a, float *state, int order)
{
    // assume a[0] = 1.0f, b and a are of same order
    int n = 0;
    float y = b[0] * sample + state[0];
    for (n = 1; n < order; n++)
    {
        state[n-1] = b[n] * sample - a[n] * y + state[n];
    }
    state[n-1] = b[n] * sample - a[n] * y;

    return y;
}


FMOD_INLINE float DSPLowpass::convertToNormFloat(const char *data, FMOD_SOUND_FORMAT format)
{
    switch (format)
    {
        case FMOD_SOUND_FORMAT_PCM8:
        {
            signed char *xp = (signed char *)data;
            return (float)(*xp) * (1.0f / (float)(1<<7));
        }
        case FMOD_SOUND_FORMAT_PCM16:
        {
            short *xp = (short *)data;
            return (float)(*xp) * (1.0f / (float)(1<<15));
        }
        case FMOD_SOUND_FORMAT_PCM24:
        {
            FMOD_INT24 *xp  = (FMOD_INT24 *)data;
            signed int  val = 0;
            
            val  = ((unsigned int)xp->val[0] <<  8);
            val |= ((unsigned int)xp->val[1] << 16);
            val |= ((unsigned int)xp->val[2] << 24);
            val >>= 8;
            return (float)(val) * (1.0f / (float)(1<<23));
        }
        case FMOD_SOUND_FORMAT_PCM32:
        {
            int *xp = (int *)data;
            return (float)(*xp) * (1.0f / (float)(1<<31));
        }
        case FMOD_SOUND_FORMAT_PCMFLOAT:
        {
            return *((float *)data);
        }
    }

    return 0.0f;
}

};
