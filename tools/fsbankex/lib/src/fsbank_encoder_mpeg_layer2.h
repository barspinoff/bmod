#ifndef _FSBANK_ENCODER_MPEG_LAYER2_H
#define _FSBANK_ENCODER_MPEG_LAYER2_H

#include "fsbank_encoder_mpeg.h"
#include "../lib/mp2/inc/twolame.h"

namespace FSBANK
{
    class Encoder_MPEG_Layer2 : public Encoder_MPEG
    {
      public:

        FSBANK_RESULT               init();
        FSBANK_RESULT               encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        inline const char          *getLibraryName() const { return ADD_LIBEXT("twolame"); }
        
        typedef int                 TWOLAME_RESULT;
        typedef twolame_options*    (*TWOLAME_INIT)(void);
        typedef TWOLAME_RESULT      (*TWOLAME_SET_MODE)(twolame_options *glopts, TWOLAME_MPEG_mode mode);
        typedef TWOLAME_RESULT      (*TWOLAME_SET_VERSION)(twolame_options *glopts, TWOLAME_MPEG_version version);
        typedef TWOLAME_RESULT      (*TWOLAME_SET_NUMCHANNELS)(twolame_options *glopts, int num_channels);
        typedef TWOLAME_RESULT      (*TWOLAME_SET_IN_SAMPLERATE)(twolame_options *glopts, int samplerate);
        typedef TWOLAME_RESULT      (*TWOLAME_SET_OUT_SAMPLERATE)(twolame_options *glopts, int samplerate);
        typedef TWOLAME_RESULT      (*TWOLAME_SET_BITRATE)(twolame_options *glopts, int bitrate);
        typedef TWOLAME_RESULT      (*TWOLAME_INITPARAMS)(twolame_options *glopts);
        typedef int                 (*TWOLAME_GET_FRAMELENGTH)(twolame_options *glopts);
        typedef TWOLAME_RESULT      (*TWOLAME_ENCODEINTERLEAVED)(twolame_options *glopts, const short int pcm[], int num_samples, unsigned char *mp2buffer, int mp2buffer_size);
        typedef TWOLAME_RESULT      (*TWOLAME_CLOSE)(twolame_options **glopts);

        TWOLAME_INIT                mMP2Init;
        TWOLAME_SET_MODE            mMP2SetMode;
        TWOLAME_SET_VERSION         mMP2SetVersion;
        TWOLAME_SET_NUMCHANNELS     mMP2SetNumChannels;
        TWOLAME_SET_IN_SAMPLERATE   mMP2SetInSampleRate;
        TWOLAME_SET_OUT_SAMPLERATE  mMP2SetOutSampleRate;
        TWOLAME_SET_BITRATE         mMP2SetBitrate;
        TWOLAME_INITPARAMS          mMP2InitParams;
        TWOLAME_GET_FRAMELENGTH     mMP2GetFrameLength;
        TWOLAME_ENCODEINTERLEAVED   mMP2Encode;
        TWOLAME_CLOSE               mMP2Close;
    };
};

#endif // _FSBANK_ENCODER_MPEG_LAYER2_H
