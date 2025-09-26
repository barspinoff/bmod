#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_WINAMPPLUGIN

#include "fmod_dsp_filter.h"
#include "fmod_dsp_winampplugin.h"
#include "fmod_outputi.h"
#include "fmod_soundi.h"
#include "fmod_systemi.h"

namespace FMOD
{

    FMOD_DSP_DESCRIPTION_EX dspwinampplugin;

    const int WINAMP_EFFECT_BUFFER_LENGTH = 256;

    short* DSPWinampPlugin::mEffectBuffer;
    // reference counter
    int DSPWinampPlugin::mEffectBufferCount;

	FMOD_DSP_DESCRIPTION_EX* DSPWinampPlugin::getDescriptionEx()
	{
		FMOD_memset(&dspwinampplugin, 0, sizeof(FMOD_DSP_DESCRIPTION_EX));

        // name is stamped in later.
        dspwinampplugin.create             = createCallback;
        dspwinampplugin.release            = releaseCallback;
        dspwinampplugin.reset              = resetCallback;
        dspwinampplugin.read               = (FMOD_DSP_READCALLBACK)readCallback;

        dspwinampplugin.setparameter       = setParameterCallback;
        dspwinampplugin.getparameter       = getParameterCallback;
        dspwinampplugin.config             = configCallback;

        dspwinampplugin.mType              = FMOD_DSP_TYPE_LADSPAPLUGIN;
        dspwinampplugin.mCategory          = FMOD_DSP_CATEGORY_FILTER;
        dspwinampplugin.mSize              = sizeof(DSPWinampPlugin);

        return &dspwinampplugin;
	}

    FMOD_RESULT DSPWinampPlugin::readInternal(float* inbuffer, float* outbuffer, int length, int inchannels, int outchannels)
    {
        int remaining = outchannels * length;
        int block = remaining;
        int rate = mSystem->mOutputRate;

        while (remaining > 0)
        {
            if (block > WINAMP_EFFECT_BUFFER_LENGTH)
                block = WINAMP_EFFECT_BUFFER_LENGTH;

            for (int i = 0; i < remaining; i++)
            {
                float sample = *inbuffer++;

                if (sample < -1.0f)
                    mEffectBuffer[i] = -32767;
                else if (sample > 1.0f)
                    mEffectBuffer[i] = 32767;
                else
                    mEffectBuffer[i] = short(sample * 32767.0f);
            }

            mEffect->ModifySamples(mEffect, mEffectBuffer, remaining / outchannels, 16, outchannels, rate);

            int copied = 0;
            if (block >= 4)
            {
                int len = ((block - 4) / 4) + 1;
                copied = len * 4;

                for (int i = 0; i < len; i++)
                {
                    outbuffer[4 * i] = (float)mEffectBuffer[4 * i] / 32767.0f;
                    outbuffer[4 * i + 1] = (float)mEffectBuffer[4 * i + 1] / 32767.0f;
                    outbuffer[4 * i + 2] = (float)mEffectBuffer[4 * i + 2] / 32767.0f;
                    outbuffer[4 * i + 3] = (float)mEffectBuffer[4 * i + 3] / 32767.0f;
                }
            }
            for (copied; copied < block; copied++)
                outbuffer[copied] = (float)mEffectBuffer[copied] / 32767.0f;

            remaining -= block;
            block = remaining;
        }



        return FMOD_OK;
    }

    FMOD_RESULT DSPWinampPlugin::create()
    {
        if (mEffectBufferCount == 0)
        {
            mEffectBuffer = (short*)FMOD_Memory_Calloc(sizeof(short) * WINAMP_EFFECT_BUFFER_LENGTH);

            if (mEffectBuffer == NULL)
                return FMOD_ERR_MEMORY;
        }

        mEffectBufferCount++;

        if (mEffect->Init(mEffect) != 0)
            return FMOD_ERR_PLUGIN;

        return FMOD_OK;
    }

    FMOD_RESULT DSPWinampPlugin::release()
    {
        if (--mEffectBufferCount == 0)
        {
            FMOD_Memory_Free(mEffectBuffer);
            mEffectBuffer = NULL;
        }

        mEffect->Quit(mEffect);

        return FMOD_OK;
    }

    FMOD_RESULT DSPWinampPlugin::config(void* hwnd, int show)
    {
        mEffect->hwndParent = hwnd;
        mEffect->Config(mEffect);

        return FMOD_OK;
    }

    FMOD_RESULT F_CALLBACK DSPWinampPlugin::createCallback(FMOD_DSP_STATE* dsp)
    {
        return ((DSPWinampPlugin*)dsp)->create();
    }

    FMOD_RESULT F_CALLBACK DSPWinampPlugin::releaseCallback(FMOD_DSP_STATE* dsp)
    {
        return ((DSPWinampPlugin*)dsp)->release();
    }

    FMOD_RESULT F_CALLBACK DSPWinampPlugin::resetCallback(FMOD_DSP_STATE* dsp)
    {
        return FMOD_OK;
    }

    FMOD_RESULT F_CALLBACK DSPWinampPlugin::readCallback(FMOD_DSP_STATE* dsp, float* inbuffer, float* outbuffer, int length, int inchannels, int outchannels)
    {
        return ((DSPWinampPlugin*)dsp)->readInternal(inbuffer, outbuffer, length, inchannels, outchannels);
    }

    FMOD_RESULT F_CALLBACK DSPWinampPlugin::setParameterCallback(FMOD_DSP_STATE* dsp_state, int index, float value)
    {
        return FMOD_OK;
    }

    FMOD_RESULT F_CALLBACK DSPWinampPlugin::getParameterCallback(FMOD_DSP_STATE* dsp_state, int index, float* value, char* valuestr)
    {
        return FMOD_OK;
    }

    FMOD_RESULT F_CALLBACK DSPWinampPlugin::configCallback(FMOD_DSP_STATE* dsp, void* hwnd, int show)
    {
        return ((DSPWinampPlugin*)dsp)->config(hwnd, show);
    }

};

#endif