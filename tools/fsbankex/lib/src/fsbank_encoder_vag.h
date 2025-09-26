#ifndef _FSBANK_ENCODER_VAG_H
#define _FSBANK_ENCODER_VAG_H

#include "fsbank_encoder.h"
#include "fmod_os_misc.h"
#include "../lib/vag/inc/encvag.h"

namespace FSBANK
{
    class Encoder_VAG : public Encoder
    {
      public:

        FSBANK_RESULT       init();
        FSBANK_RESULT       encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        typedef void        (F_STDCALL *EncVagInit)(short conversion_mode);
        typedef void        (F_STDCALL *EncVag)(short x[], short y[], short block_attribute );

        inline unsigned int getSupportedFormats()   const { return CAPS_PCM16;           }
        inline unsigned int getEncodeBlockSize()    const { return BLKSIZ;               }
        inline const char  *getLibraryName()        const { return ADD_LIBEXT("encvag"); }
        inline const char  *getLibraryLocation()    const { return "FMOD PSP SDK";       }
        inline bool         getThreadSafe()         const { return false;                }
          
        EncVagInit          mVAGInit;
        EncVag              mVAGEncode;
    };
};

#endif // _FSBANK_ENCODER_VAG_H
