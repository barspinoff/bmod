#ifndef _FMOD_DOWNMIX_SRS_H
#define _FMOD_DOWNMIX_SRS_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_SRSCIRCLESURROUND

#include "fmod.h"

#include "fmod_downmix.h"

#ifdef __cplusplus
extern "C" {
#endif
    #include "../lib/SRS_CSEncoder/csencoderapi.h"
#ifdef __cplusplus
}
#endif

namespace FMOD
{
    class DownMixCircleSurround : public DownMix
    {
        CSEncoderChannel    *mEncoder;
        CSEncoderState      *mEncoderState;
        
      public:
        FMOD_RESULT init        (unsigned int dspbuffersize, unsigned int rate, FMOD_SPEAKERMODE outputspeakermode, void *extradata = 0);
        FMOD_RESULT shutdown    ();
        FMOD_RESULT encode      (float *inbuffer, float *outbuffer, unsigned int numsamples);

      private:
    };
}

#endif

#endif // _FMOD_DOWNMIX_SRS_H
