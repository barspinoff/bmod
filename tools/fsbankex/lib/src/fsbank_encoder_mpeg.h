#ifndef _FSBANK_ENCODER_MPEG_H
#define _FSBANK_ENCODER_MPEG_H

#include "fsbank_encoder.h"

namespace FSBANK
{
    class Encoder_MPEG : public Encoder
    {
      protected:

        unsigned int        getSupportedFormats() const;
        unsigned int        getEncodeBlockSize() const;
        float               getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const;
        FSBANK_RESULT       calculateBitrate(unsigned int quality, float sampleRate, unsigned int *bitRate) const;
        FSBANK_RESULT       decodeFrameSize(void *data, unsigned int *frameSize) const;
    };

    inline unsigned int Encoder_MPEG::getSupportedFormats() const
    {
        return CAPS_PCM16;
    }

    inline unsigned int Encoder_MPEG::getEncodeBlockSize() const
    {
        // MPEG-1 frame size = 1152, MPEG-2 frame size = 576
        return 1152;
    }

    inline float Encoder_MPEG::getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const
    {
        if      (sampleRate <= 16000.0f) return 16000.0f;
        else if (sampleRate <= 22050.0f) return 22050.0f;
        else if (sampleRate <= 24000.0f) return 24000.0f;
        else if (sampleRate <= 32000.0f) return 32000.0f;
        else if (sampleRate <= 44100.0f) return 44100.0f;
        else                             return 48000.0f;
    }
};

#endif // _FSBANK_ENCODER_MPEG_H
