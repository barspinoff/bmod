#ifndef _FSBANK_DISPATCHER_H
#define _FSBANK_DISPATCHER_H

#include "fsbank.h"
#include "fsbank_dispatchjob.h"
#include "fsbank_subsoundsource.h"
#include "fmod_linkedlist.h"
#include "fmod_thread.h"

namespace FSBANK
{
    struct DispatchAssignment
    {
        DispatchJob        *mJob;
        FMOD::Thread        mThread;
        unsigned int        mThreadIndex;
    };
    
    class Dispatcher
    {
      private:
        
        static const unsigned int MAX_RETRIES = 1;

      public:
        
        Dispatcher();

        FSBANK_RESULT           init(unsigned int maxRunningJobs);
        FSBANK_RESULT           release();
        FSBANK_RESULT           open(SubSoundSource *subSoundSource);
        FSBANK_RESULT           close();
        FSBANK_RESULT           execute();

      private:
        
        static void             workerThreadCallback(void *userData);

        FSBANK_RESULT           runJob(DispatchJob *job);
        FSBANK_RESULT           validateRunningJob(unsigned int jobIndex);
        FSBANK_RESULT           processJobs();
        bool                    runningJobsIsEmpty() const;
        int                     runningJobsFreeIndex() const;

        unsigned int            mMaxRunningJobs;
        DispatchAssignment     *mRunningJobs;
        FMOD::LinkedListNode    mWaitingJobsHead;
        FMOD::LinkedListNode    mRetryJobsHead;
        bool                    mInitialised;
    };
};

#endif // _FSBANK_DISPATCHER_H
