#ifndef _FSBANK_ENCODER_CELT_H
#define _FSBANK_ENCODER_CELT_H

// All platforms support CELT for encoding, ensure settings is included first or CELT support will be reversed
#include "fmod_settings.h"
#define FMOD_SUPPORT_CELT

#include "fsbank_encoder.h"
#include "fmod_os_misc.h"
#include "fmod_codec_celt.h"
#include "../../../../lib/libcelt/celt.h"

namespace FSBANK
{
    class Encoder_CELT : public Encoder
    {
      public:

        FSBANK_RESULT           init();
        FSBANK_RESULT           encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);

      private:

        typedef CELTMode*       (*CELT_MODE_CREATE)    (celt_int32 Fs, int frame_size, int *error);
        typedef void            (*CELT_MODE_DESTROY)   (CELTMode *mode);
        typedef int             (*CELT_MODE_INFO)      (const CELTMode *mode, int request, celt_int32 *value);
        typedef CELTEncoder*    (*CELT_ENCODER_CREATE) (const CELTMode *mode, int channels, int *error);
        typedef void            (*CELT_ENCODER_DESTROY)(CELTEncoder *st);
        typedef int             (*CELT_ENCODE)         (CELTEncoder *st, const celt_int16 *pcm, int frame_size, unsigned char *compressed, int nbCompressedBytes);
        typedef int             (*CELT_ENCODER_CTL)    (CELTEncoder * st, int request, ...);        

        inline unsigned int     getSupportedFormats() const { return CAPS_PCM16; }
        inline float            getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const { return FMOD_CELT_RATE; }
        inline unsigned int     getEncodeBlockSize() const { return FMOD_CELT_FRAMESIZESAMPLES; }       
        inline const char      *getLibraryName() const { return ADD_LIBEXT("celt_encoder"); }

        CELT_MODE_CREATE        mCELTModeCreate;
        CELT_MODE_DESTROY       mCELTModeDestroy;
        CELT_MODE_INFO          mCELTModeInfo;
        CELT_ENCODER_CREATE     mCELTEncoderCreate;
        CELT_ENCODER_DESTROY    mCELTEncoderDestroy;
        CELT_ENCODE             mCELTEncode;
        CELT_ENCODER_CTL        mCELTEncoderCtl;
    };
};

#endif // _FSBANK_ENCODER_CELT_H
