#include "fsbank.h"
#include "fmod_linkedlist.h"
#include "fmod_os_misc.h"

#ifndef _FSBANK_LOGMANAGER
#define _FSBANK_LOGMANAGER

#define LOG_ERROR_RETURN(_result, ...) \
    { \
        LogManager::getInstance().logError(_result, __VA_ARGS__); \
        return _result; \
    }

#define LOG_WARN(_result, ...) \
    { \
        if (FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_WARNINGSASERRORS)) \
        { \
            LogManager::getInstance().logError(_result, __VA_ARGS__); \
            return _result; \
        } \
        else \
        { \
            LogManager::getInstance().logWarning(_result, __VA_ARGS__); \
        } \
    }

namespace FSBANK
{
    class LogManager
    {

      private:

        struct RegisteredJobForThread
        {
            FMOD_UINT_NATIVE    threadID;
            int                 subSoundIndex;
            int                 threadIndex;
        };

      public:

        static LogManager          &getInstance();

        FSBANK_RESULT               init(unsigned int maxJobs, bool silentMode);
        FSBANK_RESULT               release();
        FSBANK_RESULT               fetchNextProgressItem(const FSBANK_PROGRESSITEM **progressItem);
        FSBANK_RESULT               releaseProgressItem(const FSBANK_PROGRESSITEM *progressItem);
        // FIXME many places that call logXXX don't check return codes
        FSBANK_RESULT               logState(FSBANK_STATE state, void *data = 0);
        FSBANK_RESULT               logError(FSBANK_RESULT errorCode, const char *format, ...);
        FSBANK_RESULT               logWarning(FSBANK_RESULT warnCode, const char *format, ...);
        FSBANK_RESULT               registerJobForThread(int threadIndex, int subSoundIndex);

      private:
        
        LogManager();

        FSBANK_RESULT               allocateFreeNodes(unsigned int numNodesToAlloc);
        FSBANK_RESULT               findRegisteredJob(const RegisteredJobForThread **jobForThread);

        static LogManager           gLogManager;
        FMOD::LinkedListNode        mWaitingHead;
        FMOD::LinkedListNode        mConsumedHead;
        FMOD::LinkedListNode        mFreeHead;
        FMOD_OS_CRITICALSECTION    *mListCrit;
        RegisteredJobForThread     *mRegisteredJobs;
        unsigned int                mMaxRegisteredJobs;
        bool                        mDeactivated;
        bool                        mInitialised;
    };

    inline LogManager &LogManager::getInstance()
    {
        return gLogManager;
    }

};

#endif // _FSBANK_LOGMANAGER
