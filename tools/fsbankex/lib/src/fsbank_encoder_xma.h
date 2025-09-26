#ifndef _FSBANK_ENCODER_XMA_H
#define _FSBANK_ENCODER_XMA_H

#include "fsbank_encoder.h"
#include "fmod_os_misc.h"
#include "../lib/xma/inc/xmaencoder.h"

namespace FSBANK
{
    class Encoder_XMA : public Encoder
    {
      public:

        FSBANK_RESULT       init();
        FSBANK_RESULT       encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        typedef void        (*XMA2Free)(void *buffer);
        typedef HRESULT     (*XMA2InMemoryEncode)(unsigned long InputStreamCount, const XMAENCODERSTREAM *pStreams, unsigned long Compression, unsigned long Flags, unsigned long BlockSizeInKbytes, void **ppEncodedBuffer, unsigned long *pEncodedBufferSize, XMA2WAVEFORMAT **ppEncodedBufferFormat, unsigned long *pEncodedBufferFormatSize, unsigned long **ppSeekTable, unsigned long *pSeekTableSize);
          
        inline unsigned int getSupportedFormats()   const { return CAPS_PCM16;               }
        inline unsigned int getEncodeBlockSize()    const { return 512;                      }
        inline const char  *getLibraryName()        const { return ADD_LIBEXT("xmaencoder"); }
        inline const char  *getLibraryLocation()    const { return "FMOD Xbox360 SDK";       }
        float               getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const { return FMOD_MIN(sampleRate, 48000.0f); }
          
        XMA2Free            mXMA2Free;
        XMA2InMemoryEncode  mXMA2InMemoryEncode;
    };
};

#endif // _FSBANK_ENCODER_XMA_H
