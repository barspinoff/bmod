#ifndef _FSBANK_CACHE
#define _FSBANK_CACHE

#include "fsbank.h"
#include "fsbank_file.h"
#include "fsbank_subsoundsource.h"
#include "fmod.h"
#include "fmod_string.h"

namespace FSBANK
{
    class CacheFile
    {
      public:

        enum CHUNK_TYPE
        {
            CHUNK_TYPE_XMASEEKTABLE,
            CHUNK_TYPE_SYNCPOINT,
            CHUNK_TYPE_GCADPCMCONTEXT,
            CHUNK_TYPE_CELTBITSTREAMVERSION,
            CHUNK_TYPE_AT9CONFIGDATA,
            CHUNK_TYPE_XWMAFORMATDATA,
            CHUNK_TYPE_VORBISCODECSETUPDATA,

            CHUNK_TYPE_MAX
        };

      private:

        static const unsigned int CACHE_VERSION = 4;

        struct CACHE_PROPERTIES
        {
            char                id[4];
            unsigned int        version;
            unsigned int        fileSize;

            FSBANK_FORMAT       buildFormat;
            FSBANK_BUILDFLAGS   buildFlags;
            unsigned int        buildQuality;
            float               buildDesiredSampleRate;
            float               buildPercentOptimizedRate;
            
            FMOD_SOUND_FORMAT   sourceFormat;
            unsigned int        encodedLength;
            unsigned int        encodedLengthBytes;
            unsigned int        numChannels;
            float               sampleRate;
            unsigned int        loopStart;
            unsigned int        loopEnd;
        };

        struct CACHE_CHUNK
        {
            CHUNK_TYPE      type;
            unsigned int    length;
            unsigned int    count;
        };

        struct LOADED_CACHE_CHUNK
        {
            unsigned int    length;
            unsigned int    count;
            const char     *data;
        };

      public:
        
        static FSBANK_RESULT    aquireCache(const SubSoundSource *subSoundSource, bool forOutput, CacheFile **cacheFile);
        static FSBANK_RESULT    setWorkingDirectory(const char *directory, bool unicode);
        static FSBANK_RESULT    getCacheFilePath(const SubSoundSource *subSoundSource, char *cacheFilePath, unsigned int cacheFilePathLength, bool unicode);

        FSBANK_RESULT           init(const SubSoundSource *subSoundSource, bool forOutput);
        FSBANK_RESULT           release();
        FSBANK_RESULT           readEncodedData(File *outputFile);
        FSBANK_RESULT           writeEncodedData(const void *data, unsigned int length, int offset = -1);
        FSBANK_RESULT           readChunkData(CHUNK_TYPE type, const void **data, unsigned int *length, unsigned int *count);
        FSBANK_RESULT           writeChunkData(CHUNK_TYPE type, const void *data, unsigned int length, unsigned int count);
        FSBANK_RESULT           finalise();
        bool                    isValid() const;

        FSBANK_FORMAT           getBuildFormat() const;
        void                    setBuildFormat(FSBANK_FORMAT format);
        FSBANK_BUILDFLAGS       getBuildFlags() const;
        void                    setBuildFlags(FSBANK_BUILDFLAGS flags);
        unsigned int            getBuildQuality() const;
        void                    setBuildQuality(unsigned int quality);
        float                   getBuildDesiredSampleRate() const;
        void                    setBuildDesiredSampleRate(float sampleRate);
        float                   getBuildPercentOptimizedRate() const;
        void                    setBuildPercentOptimizedRate(float percent);

        FMOD_SOUND_FORMAT       getSourceFormat() const;
        void                    setSourceFormat(FMOD_SOUND_FORMAT format);
        unsigned int            getEncodedLength() const;
        void                    setEncodedLength(unsigned int length);
        unsigned int            getEncodedLengthBytes() const;
        unsigned int            getNumChannels() const;
        void                    setNumChannels(unsigned int numChannels);
        float                   getSampleRate() const;
        void                    setSampleRate(float sampleRate);
        unsigned int            getLoopStart() const;
        void                    setLoopStart(unsigned int loopStart);
        unsigned int            getLoopEnd() const;
        void                    setLoopEnd(unsigned int loopEnd);

      private:

        static char             mWorkingDirectory[FMOD_STRING_MAXPATHLEN * sizeof(short)];
          
        File                   *mFile;
        bool                    mCacheValid;
        unsigned int            mNextEncoderWriteOffset;
        CACHE_PROPERTIES        mProperties;
        LOADED_CACHE_CHUNK      mLoadedCacheChunks[CHUNK_TYPE_MAX];

        CacheFile();

        FSBANK_RESULT           reset();
        FSBANK_RESULT           attemptLoadChunkData(CHUNK_TYPE type);
        FSBANK_RESULT           checkCacheUpToDate(const SubSoundSource *subSoundSource, const char *cacheFilePath, bool unicode, bool *cacheUpToDate);
        FSBANK_RESULT           checkCacheValid(const SubSoundSource *subSoundSource, bool *isValid);
        FSBANK_RESULT           writeToFile();
    };

    inline bool CacheFile::isValid() const
    {
        return mCacheValid;
    }

    inline FSBANK_FORMAT CacheFile::getBuildFormat() const
    {
        return mProperties.buildFormat;
    }

    inline void CacheFile::setBuildFormat(FSBANK_FORMAT format)
    {
        mProperties.buildFormat = format;
    }

    inline FSBANK_BUILDFLAGS CacheFile::getBuildFlags() const
    {
        return mProperties.buildFlags;
    }

    inline void CacheFile::setBuildFlags(FSBANK_BUILDFLAGS flags)
    {
        mProperties.buildFlags = flags;
    }

    inline unsigned int CacheFile::getBuildQuality() const
    {
        return mProperties.buildQuality;
    }

    inline void CacheFile::setBuildQuality(unsigned int quality)
    {
        mProperties.buildQuality = quality;
    }

    inline float CacheFile::getBuildDesiredSampleRate() const
    {
        return mProperties.buildDesiredSampleRate;
    }

    inline void CacheFile::setBuildDesiredSampleRate(float sampleRate)
    {
        mProperties.buildDesiredSampleRate = sampleRate;
    }

    inline float CacheFile::getBuildPercentOptimizedRate() const
    {
        return mProperties.buildPercentOptimizedRate;
    }

    inline void CacheFile::setBuildPercentOptimizedRate(float percent)
    {
        mProperties.buildPercentOptimizedRate = percent;
    }

    inline FMOD_SOUND_FORMAT CacheFile::getSourceFormat() const
    {
        return mProperties.sourceFormat;
    }

    inline void CacheFile::setSourceFormat(FMOD_SOUND_FORMAT format)
    {
        mProperties.sourceFormat = format;
    }

    inline unsigned int CacheFile::getEncodedLength() const
    {
        return mProperties.encodedLength;
    }

    inline void CacheFile::setEncodedLength(unsigned int length)
    {
        mProperties.encodedLength = length;
    }

    inline unsigned int CacheFile::getEncodedLengthBytes() const
    {
        return mProperties.encodedLengthBytes;
    }

    inline unsigned int CacheFile::getNumChannels() const
    {
        return mProperties.numChannels;
    }

    inline void CacheFile::setNumChannels(unsigned int numChannels)
    {
        mProperties.numChannels = numChannels;
    }

    inline float CacheFile::getSampleRate() const
    {
        return mProperties.sampleRate;
    }

    inline void CacheFile::setSampleRate(float sampleRate)
    {
        mProperties.sampleRate = sampleRate;
    }

    inline unsigned int CacheFile::getLoopStart() const
    {
        return mProperties.loopStart;
    }

    inline void CacheFile::setLoopStart(unsigned int loopStart)
    {
        mProperties.loopStart = loopStart;
    }

    inline unsigned int CacheFile::getLoopEnd() const
    {
        return mProperties.loopEnd;
    }

    inline void CacheFile::setLoopEnd(unsigned int loopEnd)
    {
        mProperties.loopEnd = loopEnd;
    }
};

#endif
