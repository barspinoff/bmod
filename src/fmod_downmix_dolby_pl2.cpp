#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_DOLBY_PL2

#include "fmod_downmix_dolby_pl2.h"
#include "fmod_memory.h"

namespace FMOD
{

/*
[
    [DESCRIPTION]

    [REMARKS]
]
*/
FMOD_RESULT DownMixPL2::init(unsigned int dspBufferSize, unsigned int rate, FMOD_SPEAKERMODE outputSpeakerMode, void *extraData)
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "DownMixPL2::init", "dspBufferSize: %d  rate: %d.\n", dspBufferSize, rate));

    mNumInputChannels  = NINCHANS;
    mNumOutputChannels = NOUTCHANS;
    
    DSPshort sampleRateCode;
    if      (rate == 48000)  sampleRateCode = FSCODE_48K;
    else if (rate == 44100)  sampleRateCode = FSCODE_44K;
    else if (rate == 32000)  sampleRateCode = FSCODE_32K;
    else
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "DownMixPL2::init", "Output rate must be 48KHz, 44.1KHz or 32KHz\n"));
        return FMOD_ERR_OUTPUT_INIT;
    }

    mInputList.dspsSampleRateCode = sampleRateCode;
    mInputList.dspsBlockSize = dspBufferSize;

    for (int chanIndex = 0; chanIndex < NINCHANS; chanIndex++)
    {
        mInputList.dspsPCMInputOffset[chanIndex] = NINCHANS;
    }
    for (int chanIndex = 0; chanIndex < NOUTCHANS; chanIndex++)
    {
        mInputList.dspsPCMOutputOffset[chanIndex] = NOUTCHANS;
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "DownMixPL2::init", "done.\n"));

    return FMOD_OK;
}


/*
[
    [DESCRIPTION]

    [REMARKS]
]
*/
FMOD_RESULT DownMixPL2::encode(float *inBuffer, float *outBuffer, unsigned int numSamples)
{
    mInputList.p_dspfPCMInputPtr[LEFT] = inBuffer + FMOD_SPEAKER_FRONT_LEFT;
    mInputList.p_dspfPCMInputPtr[CNTR] = inBuffer + FMOD_SPEAKER_FRONT_CENTER;
    mInputList.p_dspfPCMInputPtr[RGHT] = inBuffer + FMOD_SPEAKER_FRONT_RIGHT;
    mInputList.p_dspfPCMInputPtr[LSUR] = inBuffer + FMOD_SPEAKER_BACK_LEFT;
    mInputList.p_dspfPCMInputPtr[RSUR] = inBuffer + FMOD_SPEAKER_BACK_RIGHT;
    mInputList.p_dspfPCMInputPtr[LFE]  = inBuffer + FMOD_SPEAKER_LOW_FREQUENCY;

    mInputList.p_dspfPCMOutputPtr[LT] = outBuffer + FMOD_SPEAKER_FRONT_LEFT;
    mInputList.p_dspfPCMOutputPtr[RT] = outBuffer + FMOD_SPEAKER_FRONT_RIGHT;

    PLII_Encode(&mInputList, 1); // 1 means low complexity mode, avoids biquads

    return FMOD_OK;
}

} /* namespace FMOD */

#endif /* FMOD_SUPPORT_DOLBY_PL2 */
