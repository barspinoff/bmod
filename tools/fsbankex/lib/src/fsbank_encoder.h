#ifndef _FSBANK_ENCODER_H
#define _FSBANK_ENCODER_H

#include "fsbank.h"
#include "fsbank_rawsound.h"
#include "fsbank_subsoundsource.h"
#include "fsbank_cache.h"
#include "fmod.hpp"

#if defined(PLATFORM_WINDOWS64)
    #define ADD_LIBEXT(libName) libName"64.dll";
#elif defined(PLATFORM_WINDOWS)
    #define ADD_LIBEXT(libName) libName".dll";
#elif defined(PLATFORM_MAC)
    #define ADD_LIBEXT(libName) libName".dylib";
#elif defined(PLATFORM_LINUX)
    #define ADD_LIBEXT(libName) "./"libName".so";
#elif defined(PLATFORM_LINUX64)
    #define ADD_LIBEXT(libName) "./"libName"64.so";    
#endif

namespace FSBANK
{
    class Encoder
    {
      protected:

        static const unsigned int   CAPS_NONE           = 0x00000000;
        static const unsigned int   CAPS_PCM8_UNSIGNED  = 0x00000001;
        static const unsigned int   CAPS_PCM8_SIGNED    = 0x00000002;
        static const unsigned int   CAPS_PCM16          = 0x00000004;
        static const unsigned int   CAPS_PCM24          = 0x00000008;
        static const unsigned int   CAPS_PCM32          = 0x00000010;
        static const unsigned int   CAPS_PCMFLOAT       = 0x00000020;

      public:
        
        static FSBANK_RESULT    aquireEncoder(FSBANK_FORMAT encodeformat, Encoder **encoder);
        virtual FSBANK_RESULT   release();
        FSBANK_RESULT           encodeData(RawSound *rawSound, SubSoundSource *subSoundSource, CacheFile *cacheFile);

      protected:
        
        virtual FSBANK_RESULT   init() { return FSBANK_OK; }
        virtual FSBANK_RESULT   encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile) = 0;
        
        virtual unsigned int    getSupportedFormats() const { return CAPS_NONE; }
        virtual float           getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const { return sampleRate; }
        virtual bool            getChannelCountSupported(unsigned int numChannels) const { return numChannels < 16; }
        virtual unsigned int    getEncodeBlockSize() const { return 1; }
        virtual const char     *getLibraryName() const { return NULL; }
        virtual const char     *getLibraryLocation() const { return "FMOD SDK"; }
        virtual bool            getThreadSafe() const { return true; }
        
        FSBANK_RESULT           endianSwapData(void *srcData, unsigned int lengthBytes, FMOD_SOUND_FORMAT srcFormat);
        FSBANK_RESULT           deinterleaveToMemory(const void *srcData, unsigned int srcLengthBytes, FMOD_SOUND_FORMAT srcFormat, unsigned int srcNumChannels, void *destData, unsigned int desiredChannel, unsigned int desiredNumChannels);
        FSBANK_RESULT           interleaveToCache(const void *srcData, unsigned int srcLengthBytes, unsigned int interleaveSizeBytes, unsigned int destNumChannels, CacheFile *destCacheFile, unsigned int desiredChannel, unsigned int desiredChunk = 0);
               
        FMOD_OS_LIBRARY        *mLibHandle;

      private:

        FSBANK_RESULT           loadLibrary();
        FSBANK_RESULT           validateFormat(RawSound *rawSound);
        FSBANK_RESULT           validateRateAndLength(RawSound *rawSound, SubSoundSource *subSoundSource, const CacheFile *cacheFile);
        FSBANK_RESULT           writeCommonCacheInfo(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);
        FSBANK_RESULT           reformatPCM8toPCM16(RawSound *rawSound);
        FSBANK_RESULT           reformatPCM24toPCM16(RawSound *rawSound);
        FSBANK_RESULT           reformatPCM32toPCM16(RawSound *rawSound);
        FSBANK_RESULT           reformatPCMFLOATtoPCM16(RawSound *rawSound);
        FSBANK_RESULT           reformatPCM8toPCMFLOAT(RawSound *rawSound);
        FSBANK_RESULT           reformatPCM16toPCMFLOAT(RawSound *rawSound);
        FSBANK_RESULT           reformatPCM24toPCMFLOAT(RawSound *rawSound);
        FSBANK_RESULT           reformatPCM32toPCMFLOAT(RawSound *rawSound);
        FSBANK_RESULT           flipPCM8Sign(char *srcData, unsigned int lengthBytes);
        FSBANK_RESULT           stretchSound(const void *srcData, unsigned int srcLengthBytes, FMOD_SOUND_FORMAT srcFormat, unsigned int srcNumChannels, float srcSampleRate, void *destData, unsigned int destLengthBytes, bool antialiasing);
    };
};

#endif // _FSBANK_ENCODER_H
