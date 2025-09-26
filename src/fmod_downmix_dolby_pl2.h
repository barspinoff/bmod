#ifndef _FMOD_DOWNMIX_DOLBY_PL2_H
#define _FMOD_DOWNMIX_DOLBY_PL2_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_DOLBY_PL2

#include "fmod_downmix.h"
extern "C"
{
#include "../lib/Dolby/pl2_encoder/pl2_encode_common.h"
}

namespace FMOD
{
    class DownMixPL2 : public DownMix
    {
    public:
        FMOD_RESULT init(unsigned int dspBufferSize, unsigned int rate, FMOD_SPEAKERMODE outputSpeakerMode, void *extraData = 0);
        FMOD_RESULT encode(float *inBuffer, float *outBuffer, unsigned int numSamples);

    private:
        PLII_ENCODE_INPUT_LIST mInputList;
    };
}

#endif /* FMOD_SUPPORT_DOLBY_PL2 */

#endif /* _FMOD_DOWNMIX_DOLBY_PL2_H */
