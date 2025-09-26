#ifndef _FSBANK_SYSTEM_H
#define _FSBANK_SYSTEM_H

#include "fsbank.h"
#include "fsbank_dispatcher.h"
#include "fsbank_writer.h"

// Internal build flags
#define FSBANK_BUILD_XMASEEKTABLELITTLEENDIAN 0x80000000  /* Save the XMA seek table as little endian. */

namespace FSBANK
{
    class FSBankSystem
    {
      public:
        
        static FSBankSystem        &getInstance();

        FSBANK_RESULT               init(FSBANK_FSBVERSION version, FSBANK_INITFLAGS flags, unsigned int numSimultaneousJobs, const char *cacheDirectory);
        FSBANK_RESULT               release();
        FSBANK_RESULT               build(const FSBANK_SUBSOUND *subSounds, unsigned int numSubSounds, FSBANK_FORMAT encodeFormat, FSBANK_BUILDFLAGS buildFlags, unsigned int quality, const char *encryptKey, const char *outputFileName);
        bool                        getBuildCancel() const;
        void                        setBuildCancel();
        FSBANK_RESULT               fetchNextProgressItem(const FSBANK_PROGRESSITEM **progressItem);
        FSBANK_RESULT               releaseProgressItem(const FSBANK_PROGRESSITEM *progressItem);
        FSBANK_RESULT               memoryGetStats(unsigned int *currentAllocated, unsigned int *maximumAllocated);
        FSBANK_RESULT               memoryInit(FSBANK_MEMORY_ALLOCCALLBACK userAlloc, FSBANK_MEMORY_REALLOCCALLBACK userRealloc, FSBANK_MEMORY_FREECALLBACK userFree);
        FMOD_OS_CRITICALSECTION    *getEncoderCrit() const;
        bool                        isInitFlagSet(FSBANK_INITFLAGS flag) const;

        static FSBANK_RESULT        createSubSoundSources(const FSBANK_SUBSOUND *subSounds, unsigned int numSubSounds, FSBANK_FORMAT encodeFormat, FSBANK_BUILDFLAGS buildFlags, unsigned int quality, SubSoundSource **sourcesOut);

      private:
        
        FSBankSystem();

        static FSBankSystem         gFSBankSystem;
        FSBANK_INITFLAGS            mInitFlags;
        FMOD_OS_CRITICALSECTION    *mEncoderCrit;
        Dispatcher                 *mDispatcher;
        Writer                     *mWriter;
        bool                        mCancelBuild;
        bool                        mInitialised;
        FSBANK_FSBVERSION           mFSBVersion;
    };

    inline FSBankSystem &FSBankSystem::getInstance()
    {
        return gFSBankSystem;
    }

    inline FMOD_OS_CRITICALSECTION *FSBankSystem::getEncoderCrit() const
    {
        return mEncoderCrit;
    }

    inline bool FSBankSystem::getBuildCancel() const
    {   
        return mCancelBuild;
    }

    inline void FSBankSystem::setBuildCancel()
    {
        mCancelBuild = true;
    }

    inline bool FSBankSystem::isInitFlagSet(FSBANK_INITFLAGS flag) const
    {
        return (mInitFlags & flag) != 0;
    }
};

#endif // _FSBANK_SYSTEM_H
