#ifndef _FMOD_CODEC_FSB_BASE_H
#define _FMOD_CODEC_FSB_BASE_H

#include "fmod_settings.h"

#ifdef _FMOD_CODEC_FSB_BASE_H

#include "fmod_codeci.h"
#include "fmod_syncpoint.h"

namespace FMOD
{
    class CodecXMA;
    class CodecWav;
    class CodecMPEG;
    class CodecVAG;
    class CodecCELT;
    class ChannelSoftware;

    class CodecFSBBase : public Codec
    {
        friend class ChannelSoftware;
        friend class DSPCodec;

    protected:
        #if defined(FMOD_SUPPORT_XMA) || defined(FMOD_SUPPORT_ACPXMA)
        CodecXMA                      *mXMA;
        bool                           mDecodeXMA;
        #endif
        #ifdef FMOD_SUPPORT_IMAADPCM
        CodecWav                      *mADPCM;
        bool                           mDecodeADPCM;
        #endif
        #ifdef FMOD_SUPPORT_MPEG
        CodecMPEG                     *mMPEG;
        #endif
        #ifdef FMOD_SUPPORT_VAG
        CodecVAG                      *mVAG;
        #endif
        #ifdef FMOD_SUPPORT_CELT
        CodecCELT                     *mCELT;
        #endif
    };
}

#endif  /* FMOD_SUPPORT_FSB_BASE */

#endif

