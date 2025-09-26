#ifndef _FSBANK_ENCODER_PCM_H
#define _FSBANK_ENCODER_PCM_H

#include "fsbank_encoder.h"

namespace FSBANK
{
    class Encoder_PCM : public Encoder
    {
      public:
        
        FSBANK_RESULT encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        inline unsigned int getSupportedFormats() const { return  CAPS_PCM16; }
    };

    class Encoder_PCM_BigEndian : public Encoder
    {
      public:
        
        FSBANK_RESULT encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);
      
      private:

        inline unsigned int getSupportedFormats() const { return CAPS_PCM16; }
    };
};

#endif // _FSBANK_ENCODER_PCM_H
