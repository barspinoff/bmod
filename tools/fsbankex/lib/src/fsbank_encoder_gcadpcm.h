#ifndef _FSBANK_ENCODER_GCADPCM_H
#define _FSBANK_ENCODER_GCADPCM_H

#include "fsbank_encoder.h"
#include "fmod_os_misc.h"

namespace FSBANK
{
    class Encoder_GCADPCM : public Encoder
    {
      private:

        typedef struct
        {
            signed short    coef[16]; 
            unsigned short  gain; 
            unsigned short  pred_scale; 
            signed short    yn1; 
            signed short    yn2; 
            unsigned short  loop_pred_scale; 
            signed short    loop_yn1; 
            signed short    loop_yn2; 
        } GCADPCMInfo;

      public:

        FSBANK_RESULT                   init();
        FSBANK_RESULT                   encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        typedef void                    (*GC_FUNC_GETLOOPCONTEXT)(unsigned char *src, GCADPCMInfo *cxt, unsigned long samples);
        typedef unsigned long           (*GC_FUNC_GETBYTESFORADPCMBUFFER)(unsigned long samples);
        typedef void                    (*GC_FUNC_ENCODE)(signed short *src, unsigned char *dst, GCADPCMInfo *cxt, unsigned long samples);

        inline unsigned int             getSupportedFormats()   const { return CAPS_PCM16;            }
        inline unsigned int             getEncodeBlockSize()    const { return 14;                    }
        inline const char              *getLibraryName()        const { return ADD_LIBEXT("dsptool"); }
        inline const char              *getLibraryLocation()    const { return "FMOD Wii or 3DS SDK"; }
          
        GC_FUNC_ENCODE                  mGCADPCMEncode;
        GC_FUNC_GETLOOPCONTEXT          mGCADPCMGetLoopContext;
        GC_FUNC_GETBYTESFORADPCMBUFFER  mGCADPCMGetBytesForADPCMBuffer;
    };
};

#endif // _FSBANK_ENCODER_GCADPCM_H
