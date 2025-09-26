#ifndef _FSBANK_ENCODER_XWMA_H
#define _FSBANK_ENCODER_XWMA_H

#include "fsbank_encoder.h"
#include "../lib/xwma/inc/xwmaencoder.h"
#include <assert.h>

namespace FSBANK
{
    class Encoder_XWMA : public Encoder
    {
      public:

        FSBANK_RESULT init();
        FSBANK_RESULT encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        typedef void (*XWMAFree)(void *buffer);
        typedef HRESULT (*XWMAEncoder)(const void *pInputBuffer, unsigned int inputBufferSize, const WAVEFORMATEX *pInputFormat, unsigned int outputBitrate, char **ppEncodedBuffer, unsigned int *pEncodedBufferSize, WAVEFORMATEX **ppEncodedBufferFormat, unsigned int *pEncodedBufferFormatSize, unsigned int **ppDecodedPacketCumulativeBytes, unsigned int *pDecodedPacketCumulativeBytesSize);
          
        inline unsigned int getSupportedFormats() const { return CAPS_PCM16; }
        inline const char *getLibraryName() const { return ADD_LIBEXT("xwmaencoder"); }
        inline const char *getLibraryLocation() const { return "FMOD Xbox360 SDK"; }
        inline float getClosestSupportedSampleRate(float sampleRate, unsigned int numChannel) const;
        inline bool getChannelCountSupported(unsigned int numChannels) const;

        FSBANK_RESULT calculateBitrate(unsigned int sampleRate, unsigned int numChannels, unsigned int quality, unsigned int *bitrate);
          
        XWMAEncoder mXWMAEncoder;
        XWMAFree  mXWMAFree;
    };
        
    inline float Encoder_XWMA::getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const
    {
        if (numChannels == 1)
        {
            if (sampleRate <= 22050.0f) return 22050.0f;
            else if (sampleRate <= 32000.0f) return 32000.0f;
            else return 44100.0f;
        }
        else if (numChannels == 2)
        {
            if (sampleRate <= 22050.0f) return 22050.0f;
            else if (sampleRate <= 32000.0f) return 32000.0f;
            else if (sampleRate <= 44100.0f) return 44100.0f;
            else return 48000.0f;
        }
        else if (numChannels == 6)
        {
            if (sampleRate <= 44100.0f) return 44100.0f;
            else return 48000.0f;
        }
        else
        {
            assert(false);  // Channel count is enforced, this should not happen
            return 48000.0f;
        }
    }

    inline bool Encoder_XWMA::getChannelCountSupported(unsigned int numChannels) const
    {
        if (numChannels == 1 || numChannels == 2 || numChannels == 6)
        {
            return true;
        }

        return false;
    }
};

#endif // _FSBANK_ENCODER_XWMA_H
