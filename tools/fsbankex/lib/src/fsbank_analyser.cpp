#include "fsbank_analyser.h"
#include "fsbank_misc.h"
#include "fsbank_dsp_lowpass.h"
#include "fsbank_system.h"
#include "fsbank_logmanager.h"
#include "fmod_autocleanup.h"

namespace FSBANK
{

Analyser::Analyser()
{

}


FSBANK_RESULT Analyser::aquireAnalyser(Analyser **analyser)
{
    if (analyser == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }

    *analyser = FMOD_Object_Alloc(Analyser);
    FSBANK_ERRCHECK(*analyser == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);
    
    return FSBANK_OK;
}


FSBANK_RESULT Analyser::release()
{
    FMOD_Memory_Free(this);
    return FSBANK_OK;
}


FSBANK_RESULT Analyser::analyseData(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult            = FSBANK_OK;
    float           desiredSampleRate   = 0.0f;

    LogManager::getInstance().logState(FSBANK_STATE_ANALYSING);

    if (subSoundSource->desiredSampleRate != 0.0f)
    {
        desiredSampleRate = subSoundSource->desiredSampleRate;
    }
    else if ((subSoundSource->buildFlags & FSBANK_BUILD_OPTIMIZESAMPLERATE) != 0)
    {
        // Choose the lowest rate with a minimum signal-to-noise ratio of 60dB
        fbResult = seekOptimisedSampleRate(rawSound, 60.0f, &desiredSampleRate);
        FSBANK_ERRCHECK(fbResult);

        if (subSoundSource->percentOptimizedRate)
        {
            desiredSampleRate *= (subSoundSource->percentOptimizedRate / 100.0f);
        }
    }
    else
    {
        desiredSampleRate = rawSound->getSampleRate();
    }

    cacheFile->setSampleRate(desiredSampleRate);
    return FSBANK_OK;
}


FSBANK_RESULT Analyser::seekOptimisedSampleRate(const RawSound *rawSound, float minimumSNR, float *optimisedRate)
{
    const unsigned int  recursionLevel      = 6;
    FSBANK_RESULT       fbResult            = FSBANK_OK;
    float              *filterBuffer        = NULL;
    float               freqUpperBound      = rawSound->getSampleRate();
    float               freqLowerBound      = 3000.0f;
    float               freqCurrent         = (freqUpperBound + freqLowerBound) / 2.0f;
    float               freqLastGood        = rawSound->getSampleRate();
    DSPLowpass          dspLowpass;
    FMOD::AutoFree      autoFilterBuffer;

    filterBuffer = (float *)FMOD_Memory_Alloc(rawSound->getLength() * rawSound->getNumChannels() * sizeof(float));
    autoFilterBuffer = filterBuffer;
    FSBANK_ERRCHECK(filterBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    for (int i = 0; i < recursionLevel; i++)
    {
        bool    withinThreshold = false;
        float   actualCutoff    = freqCurrent / 2.0f;

        fbResult = dspLowpass.init(actualCutoff, rawSound->getSampleRate(), rawSound->getFormat(), rawSound->getNumChannels());
        FSBANK_ERRCHECK(fbResult);

        fbResult = dspLowpass.execute(rawSound->getData(), filterBuffer, rawSound->getLength());
        FSBANK_ERRCHECK(fbResult);

        fbResult = dspLowpass.init(actualCutoff, rawSound->getSampleRate(), FMOD_SOUND_FORMAT_PCMFLOAT, rawSound->getNumChannels());
        FSBANK_ERRCHECK(fbResult);

        fbResult = dspLowpass.executeReverse(filterBuffer, filterBuffer, rawSound->getLength());
        FSBANK_ERRCHECK(fbResult);

        fbResult = dspLowpass.init(actualCutoff, rawSound->getSampleRate(), rawSound->getFormat(), rawSound->getNumChannels());
        FSBANK_ERRCHECK(fbResult);

        fbResult = dspLowpass.compareWithinThreshold(rawSound->getData(), filterBuffer, rawSound->getLength(), minimumSNR, &withinThreshold);
        FSBANK_ERRCHECK(fbResult);

        if (withinThreshold)
        {
            freqLastGood    = freqCurrent;
            freqUpperBound  = freqCurrent;
        }
        else
        {
            freqLowerBound  = freqCurrent;
        }
            
        freqCurrent = (freqUpperBound + freqLowerBound) / 2.0f;

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    *optimisedRate = freqLastGood;
    return FSBANK_OK;
}

};
