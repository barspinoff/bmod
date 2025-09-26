#ifndef _FSBANK_RAWSOUND_H
#define _FSBANK_RAWSOUND_H

#include "fsbank.h"
#include "fmod.h"
#include "fmod_memory.h"
#include "fmod_string.h"

namespace FSBANK
{
    class RawSound
    {
      public:

        struct SyncData
        {
            unsigned int    offset;
            char            name[FMOD_STRING_MAXNAMELEN];
        };

        struct SyncData_NoName
        {
            unsigned int    offset;
        };

      public:

        RawSound();
        
        FSBANK_RESULT       release                 ();
          
        const void         *getData                 () const;
        void                setData                 (const void *data);
        unsigned int        getLength               () const;
        void                setLength               (unsigned int length);        
        FMOD_SOUND_FORMAT   getFormat               () const;
        void                setFormat               (FMOD_SOUND_FORMAT format);
        unsigned int        getNumChannels          () const;
        void                setNumChannels          (unsigned int numChannels);
        float               getSampleRate           () const;
        void                setSampleRate           (float sampleRate);
        unsigned int        getLoopStart            () const;
        void                setLoopStart            (unsigned int loopStart);
        unsigned int        getLoopEnd              () const;
        void                setLoopEnd              (unsigned int loopEnd);
        unsigned int        getNumSyncPoints        () const;
        void                setNumSyncPoints        (unsigned int numSyncPoints);
        bool                getSyncPointsHaveNames  () const;
        void                setSyncPointsHaveNames  (bool syncPointsHaveNames);
        const SyncData     *getSyncPoints           () const;
        void                setSyncPoints           (SyncData *syncPoints);
        
        unsigned int        getLengthBytes          () const;
        unsigned int        getLoopLength           () const;
        unsigned int        getBytesPerSample       () const;
        unsigned int        getBitsPerSample        () const;

      private:

        const void         *mData;
        unsigned int        mLength;
        FMOD_SOUND_FORMAT   mFormat;
        unsigned int        mNumChannels;
        float               mSampleRate;
        unsigned int        mLoopStart;
        unsigned int        mLoopEnd;
        unsigned int        mNumSyncPoints;
        bool                mSyncPointsHaveNames;
        const SyncData     *mSyncPoints;
    };

    inline const void *RawSound::getData() const
    {
        return mData;
    }

    inline void RawSound::setData(const void *data)
    {
        if (mData != NULL)
        {
            FMOD_Memory_Free((void *)mData);
        }

        mData = data;
    }

    inline unsigned int RawSound::getLength() const
    {
        return mLength;
    }

    inline void RawSound::setLength(unsigned int length)
    {
        mLength = length;
    }

    inline FMOD_SOUND_FORMAT RawSound::getFormat() const
    {
        return mFormat;
    }

    inline void RawSound::setFormat(FMOD_SOUND_FORMAT format)
    {
        mFormat = format;
    }

    inline unsigned int RawSound::getNumChannels() const
    {
        return mNumChannels;
    }

    inline void RawSound::setNumChannels(unsigned int numChannels)
    {
        mNumChannels = numChannels;
    }

    inline float RawSound::getSampleRate() const
    {
        return mSampleRate;
    }

    inline void RawSound::setSampleRate(float sampleRate)
    {
        mSampleRate = sampleRate;
    }

    inline unsigned int RawSound::getLoopStart() const
    {
        return mLoopStart;
    }

    inline void RawSound::setLoopStart(unsigned int loopStart)
    {
        mLoopStart = loopStart;
    }

    inline unsigned int RawSound::getLoopEnd() const
    {
        return mLoopEnd;
    }

    inline void RawSound::setLoopEnd(unsigned int loopEnd)
    {
        mLoopEnd = loopEnd;
    }

    inline unsigned int RawSound::getNumSyncPoints() const
    {
        return mNumSyncPoints;
    }

    inline void RawSound::setNumSyncPoints(unsigned int numSyncPoints)
    {
        mNumSyncPoints = numSyncPoints;
    }

    inline bool RawSound::getSyncPointsHaveNames() const
    {
        return mSyncPointsHaveNames;
    }

    inline void RawSound::setSyncPointsHaveNames(bool syncPointsHaveNames)
    {
        mSyncPointsHaveNames = syncPointsHaveNames;
    }

    inline const RawSound::SyncData *RawSound::getSyncPoints() const
    {
        return mSyncPoints;
    }

    inline void RawSound::setSyncPoints(SyncData *syncPoints)
    {
        if (mSyncPoints != NULL)
        {
            FMOD_Memory_Free((SyncData *)mSyncPoints);
        }

        mSyncPoints = syncPoints;
    }

    inline unsigned int RawSound::getLengthBytes() const
    {
        return getBytesPerSample() * mLength;
    }

    inline unsigned int RawSound::getLoopLength() const
    {
        return mLoopEnd - mLoopStart;
    }

    inline unsigned int RawSound::getBytesPerSample() const
    {
        return mNumChannels * (getBitsPerSample() / 8);
    }

    inline unsigned int RawSound::getBitsPerSample() const
    {
        switch (mFormat)
        {
            case FMOD_SOUND_FORMAT_PCM8     : { return 8; }
            case FMOD_SOUND_FORMAT_PCM16    : { return 16; }
            case FMOD_SOUND_FORMAT_PCM24    : { return 24; }
            case FMOD_SOUND_FORMAT_PCM32    : { return 32; }
            case FMOD_SOUND_FORMAT_PCMFLOAT : { return 32; }
        }

        return 0;
    }
};

#endif // _FSBANK_RAWSOUND_H
