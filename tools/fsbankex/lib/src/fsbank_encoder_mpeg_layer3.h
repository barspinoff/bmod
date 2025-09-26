#ifndef _FSBANK_ENCODER_MPEG_LAYER3_H
#define _FSBANK_ENCODER_MPEG_LAYER3_H

#include "fsbank_encoder_mpeg.h"
#include "../lib/mp3/inc/lame.h"

namespace FSBANK
{
    class Encoder_MPEG_Layer3 : public Encoder_MPEG
    {
      public:

        FSBANK_RESULT                   init();
        FSBANK_RESULT                   encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        typedef lame_global_flags*      (*LAME_INIT)(void);
        typedef int                     (*LAME_SET_IN_SAMPLERATE)(lame_global_flags *gfp, int rate);  
        typedef int                     (*LAME_SET_PRESET)(lame_global_flags *gfp, int preset);  
        typedef int                     (*LAME_SET_OUT_SAMPLERATE)(lame_global_flags *gfp, int rate);  
        typedef int                     (*LAME_SET_MODE)(lame_global_flags *gfp, MPEG_mode mode);  
        typedef int                     (*LAME_SET_NUM_CHANNELS)(lame_global_flags *gfp, int channels);
        typedef int                     (*LAME_SET_ORIGINAL)(lame_global_flags *gfp, int original);  
        typedef int                     (*LAME_SET_DISABLE_RESERVOIR)(lame_global_flags *gfp, int reservoir);
        typedef int                     (*LAME_SET_VBR)(lame_global_flags *gfp, vbr_mode mode);
        typedef int                     (*LAME_INIT_PARAMS)(lame_global_flags *gfp);
        typedef int                     (*LAME_GET_VERSION)(const lame_global_flags *gfp);
        typedef int                     (*LAME_ENCODE_BUFFER)(lame_global_flags *gfp, const short int buffer_l[], const short int buffer_r[], int nsamples, unsigned char *mp3buf, int mp3buf_size);
        typedef int                     (*LAME_ENCODE_BUFFER_INTERLEAVED)(lame_global_flags *gfp, short int pcm[], int num_samples, unsigned char *mp3buf, int mp3buf_size);
        typedef int                     (*LAME_ENCODE_FLUSH)(lame_global_flags *gfp, unsigned char *mp3buf, int size);
        typedef int                     (*LAME_CLOSE)(lame_global_flags *gfp);

		inline const char              *getLibraryName() const { return ADD_LIBEXT("libmp3lame"); }
        FSBANK_RESULT                   configureEncoder(lame_global_flags *config, unsigned int numChannels, unsigned int sampleRate, unsigned short bitRate, unsigned int *workBufferLength, unsigned int *encodeBufferLengthBytes) const;

        LAME_INIT                       mMP3Init;
        LAME_SET_IN_SAMPLERATE          mMP3SetInSampleRate;
        LAME_SET_PRESET                 mMP3SetPreset;
        LAME_SET_OUT_SAMPLERATE         mMP3SetOutSampleRate;
        LAME_SET_MODE                   mMP3SetMode;
        LAME_SET_NUM_CHANNELS           mMP3SetNumChannels;
        LAME_SET_ORIGINAL               mMP3SetOriginal;
        LAME_SET_DISABLE_RESERVOIR      mMP3SetDisableReservoir;
        LAME_SET_VBR                    mMP3SetVBR;
        LAME_INIT_PARAMS                mMP3InitParams;
        LAME_GET_VERSION                mMP3GetVersion;
        LAME_ENCODE_BUFFER              mMP3EncodeBuffer;
        LAME_ENCODE_BUFFER_INTERLEAVED  mMP3EncodeBufferInterleaved;
        LAME_ENCODE_FLUSH               mMP3EncodeFlush;
        LAME_CLOSE                      mMP3Close;
    };
};

#endif // _FSBANK_ENCODER_MPEG_LAYER3_H
