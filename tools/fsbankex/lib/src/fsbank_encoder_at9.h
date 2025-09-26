#ifndef _FSBANK_ENCODER_AT9_H
#define _FSBANK_ENCODER_AT9_H

#include "fsbank_encoder.h"
#include "fmod_os_misc.h"
#include "../lib/at9/inc/libatrac9.h"

namespace FSBANK
{
    class Encoder_AT9 : public Encoder
    {
      public:
 
        FSBANK_RESULT init();
        FSBANK_RESULT encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:
          
        typedef HANDLE_ATRAC9(*sceAt9GetHandle)(void);
        typedef void(*sceAt9ReleaseHandle)(HANDLE_ATRAC9 handle);
        typedef int(*sceAt9EncInit)(HANDLE_ATRAC9 handle, const SceAt9EncInitParam *pInitParam, const SceAt9EncExtParam  *pExtParam);
        typedef int(*sceAt9EncEncode)(HANDLE_ATRAC9 handle, const void *pPcmBuffer, int pcmSamples, unsigned char *pOutputBuffer, int *pOutputBytes);
        typedef int(*sceAt9EncFlush)(HANDLE_ATRAC9 handle, unsigned char *pOutputBuffer, int *pOutputBytes, int *pTerminateFlag);
        typedef int(*sceAt9GetCodecInfo)(HANDLE_ATRAC9 handle, SceAt9CodecInfo *pCodecInfo);

        inline unsigned int getSupportedFormats() const { return CAPS_PCM16; }
        inline float getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const { return SCE_AT9_SAMPLING_RATE_48KHZ; }
        inline unsigned int getEncodeBlockSize() const { return SCE_AT9_MAX_SUPER_FRAME_SAMPLES; }
        inline const char *getLibraryName() const { return ADD_LIBEXT("libatrac9"); }
        inline const char *getLibraryLocation() const { return "Sony PS Vita SDK"; }
        inline bool getThreadSafe() const { return false; }

        FSBANK_RESULT calculateFrameSize(unsigned int quality, unsigned int *frameSize) const;

        sceAt9GetHandle mAt9GetHandle;
        sceAt9ReleaseHandle mAt9ReleaseHandle;
        sceAt9EncInit mAt9EncInit;
        sceAt9EncEncode mAt9EncEncode;
        sceAt9EncFlush mAt9EncFlush;
        sceAt9GetCodecInfo mAt9GetCodecInfo;
    };
};

#endif // _FSBANK_ENCODER_AT9_H
