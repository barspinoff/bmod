#ifndef _FSBANK_ENCODER_IMAADPCM_H
#define _FSBANK_ENCODER_IMAADPCM_H

#include "fsbank_encoder.h"
#include "../lib/imaadpcm/inc/imaadpcm.h"

namespace FSBANK
{
    class Encoder_IMAADPCM : public Encoder
    {
      public:

        FSBANK_RESULT encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        inline unsigned int getSupportedFormats()   const { return CAPS_PCM8_SIGNED | CAPS_PCM16;   }
        inline unsigned int getEncodeBlockSize()    const { return XBOX_ADPCM_SAMPLES_PER_BLOCK;    }
    };

};

#endif // _FSBANK_ENCODER_IMAADPCM_H
