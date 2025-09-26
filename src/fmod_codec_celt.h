#ifndef _FMOD_CODEC_CELT_H
#define _FMOD_CODEC_CELT_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_CELT

#include "fmod_codeci.h"
#include "../lib/libcelt/celt.h"
#include "../lib/libcelt/modes.h"
#include "../lib/libcelt/rate.h"        /* For MAX_PULSES    */
#include "../lib/libcelt/mdct.h"        /* For mdct_lookup   */

#define FMOD_CELT_MAGIC             0xf30dc317

#if 1
    #define FMOD_CELT_FRAMESIZESAMPLES  512
    #define FMOD_CELT_MAXFRAMESIZEBYTES 1024
#else
    #define FMOD_CELT_FRAMESIZESAMPLES  256
    #define FMOD_CELT_MAXFRAMESIZEBYTES 512
#endif

#define FMOD_CELT_RATE              44100

#if defined(PLATFORM_64BIT)
    #define FMOD_CELT_DECODERSIZE       18412
#elif defined (PLATFORM_PS3)
    #define FMOD_CELT_DECODERSIZE       18400   /* 16 byte aligned for PS3 */
#else
    #define FMOD_CELT_DECODERSIZE       18396
#endif

#define FMOD_CELT_USEINT16      /* Note - Need to decode to PCM16 for PS3 for streams. (only PCM16 is supported on PS3) */

#ifdef FMOD_CELT_USEINT16
    #define FMOD_CELT_PCMFORMAT         FMOD_SOUND_FORMAT_PCM16
    #define FMOD_CELT_PCMCTYPE          signed short
#else
    #define FMOD_CELT_PCMFORMAT         FMOD_SOUND_FORMAT_PCMFLOAT
    #define FMOD_CELT_PCMCTYPE          float
#endif

/*
    CELTDecoder memory usage:

    FMOD: MemPool::alloc                 :     76 bytes (01A7FD40) (alloc 387) - 32 bit
        or
    FMOD: MemPool::alloc                 :    136 bytes (01A7FD40) (alloc 387) - 64 bit

    FMOD: MemPool::alloc                 :   5120 bytes (0214FA38) (alloc 388)
    FMOD: MemPool::alloc                 :    192 bytes (02150E88) (alloc 389)
    FMOD: MemPool::alloc                 :      8 bytes (0121FFB8) (alloc 386)

    =                                        5456 bytes, round up to 5520 bytes
*/

namespace FMOD
{
    typedef enum
    {
        FMOD_CELT_MODE_MONO,
        FMOD_CELT_MODE_STEREO,
        FMOD_CELT_MODE_MONOANDSTEREO
    } FMOD_CELT_MODETYPE;

    typedef struct
    {
        unsigned int magic;
        unsigned int framesize;
    } FMOD_CELT_FRAMEHEADER;


    class CodecCELT : public Codec
    {
        friend class CodecFSB;
        friend class CodecFSB5;
        friend class ChannelSoftware;
        friend class DSPCodecPool;

        DECLARE_MEMORYTRACKER_NONVIRTUAL

      private:

        CELTMode    *mMode;
        char        *mDecoderMem;
        char        *mDecoderMemMem;

        FMOD_CODEC_WAVEFORMAT mWaveFormat;

        FMOD_RESULT openInternal        (FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
        FMOD_RESULT closeInternal       ();
        FMOD_RESULT readInternal        (void *buffer, unsigned int size, unsigned int *read);
        FMOD_RESULT setPositionInternal (int subsound, unsigned int position, FMOD_TIMEUNIT postype);
        FMOD_RESULT resetInternal       ();

        FMOD_RESULT decodeHeader        (void *buffer, unsigned int *framesize);

      public:
        CELTDecoder *mDecoder[8]; /* Need one for each stereo stream in a multichannel sound */

        static FMOD_RESULT F_CALLBACK openCallback(FMOD_CODEC_STATE *codec, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
        static FMOD_RESULT F_CALLBACK closeCallback(FMOD_CODEC_STATE *codec);
        static FMOD_RESULT F_CALLBACK readCallback(FMOD_CODEC_STATE *codec, void *buffer, unsigned int size, unsigned int *read);
        static FMOD_RESULT F_CALLBACK setPositionCallback(FMOD_CODEC_STATE *codec, int subsound, unsigned int position, FMOD_TIMEUNIT postype);
        static FMOD_RESULT F_CALLBACK resetCallback(FMOD_CODEC_STATE *codec);

        #ifdef FMOD_SUPPORT_MEMORYTRACKER
        static FMOD_RESULT F_CALLBACK getMemoryUsedCallback(FMOD_CODEC_STATE *codec, MemoryTracker *tracker);
        #endif

        static FMOD_RESULT F_CALLBACK initCallback(FMOD_CODEC_STATE *codec, int numstreams);

        static FMOD_CODEC_DESCRIPTION_EX *getDescriptionEx();       
    };
}

#endif // FMOD_SUPPORT_CELT
#endif // _FMOD_CODEC_CELT_H
