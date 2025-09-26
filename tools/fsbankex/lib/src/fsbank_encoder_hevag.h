#ifndef _FSBANK_ENCODER_HEVAG_H
#define _FSBANK_ENCODER_HEVAG_H

#include "fsbank_encoder.h"
#include "fmod_os_misc.h"
#include "../lib/hevag/inc/vagconv2.h"

namespace FSBANK
{
    class Encoder_HEVAG : public Encoder
    {
      public:
 
        FSBANK_RESULT       init();
        FSBANK_RESULT       encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        typedef void        (F_STDCALL *SceVagConvertInit)(short conversion_mode);
        typedef void        (F_STDCALL *SceVagConvert)(short x[], short y[], short block_attribute);
        typedef void        (F_STDCALL *SceVagConvertFin)(short y[]);

        inline unsigned int getSupportedFormats()   const { return CAPS_PCM16;             }
        inline unsigned int getEncodeBlockSize()    const { return SCE_VAG_BLOCKSIZE;      }
        inline const char  *getLibraryName()        const { return ADD_LIBEXT("vagconv2"); }
        inline const char  *getLibraryLocation()    const { return "FMOD PS Vita SDK";     }
        inline bool         getThreadSafe()         const { return false;                  }
          
        SceVagConvertInit   mSceVagConvertInit;
        SceVagConvert       mSceVagConvert;
        SceVagConvertFin    mSceVagConvertFin;
    };
};

#endif // _FSBANK_ENCODER_HEVAG_H
