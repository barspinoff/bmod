#include "fsbank_dispatcher.h"
#include "fsbank_system.h"
#include "fsbank_misc.h"
#include "fsbank_logmanager.h"
#include "fsbank_decoder.h"
#include "fmod_memory.h"
#include "fmod_autocleanup.h"
#include <assert.h>

namespace FSBANK
{

Dispatcher::Dispatcher()
{
    mWaitingJobsHead.initNode();
    mRetryJobsHead.initNode();    
    
    mMaxRunningJobs = 0;
    mRunningJobs    = NULL;
    mInitialised    = false;
}


FSBANK_RESULT Dispatcher::init(unsigned int maxRunningJobs)
{
    FMOD_RESULT     fmResult    = FMOD_OK;
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    
    mMaxRunningJobs = maxRunningJobs;

    fbResult = Decoder::getInstance().init();
    FSBANK_ERRCHECK(fbResult);

    mRunningJobs = (DispatchAssignment *)FMOD_Memory_Calloc(sizeof(DispatchAssignment) * mMaxRunningJobs);
    FSBANK_ERRCHECK(mRunningJobs == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);
    
    for (unsigned int i = 0; i < mMaxRunningJobs; i++)
    {
        mRunningJobs[i].mJob            = NULL;
        mRunningJobs[i].mThreadIndex    = i;
        
        fmResult = mRunningJobs[i].mThread.initThread("FSBank worker thread", workerThreadCallback, &mRunningJobs[i], FMOD::Thread::PRIORITY_NORMAL, NULL, 0, true, 0, NULL);
        FMOD_ERRCHECK(fmResult);
    }

    mInitialised = true;
    return FSBANK_OK;
}


FSBANK_RESULT Dispatcher::release()
{
    close();

    for (unsigned int i = 0; i < mMaxRunningJobs; i++)
    {
        mRunningJobs[i].mThread.closeThread();
    }

    if (mRunningJobs)
    {
        FMOD_Memory_Free(mRunningJobs);
        mRunningJobs = NULL;
    }
    
    Decoder::getInstance().release();
    
    FMOD_Memory_Free(this);
    return FSBANK_OK;
}


FSBANK_RESULT Dispatcher::open(SubSoundSource *subSoundSource)
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    DispatchJob    *newJob      = NULL;
    FMOD::AutoRelease<DispatchJob> autoNewJob;

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    autoNewJob = newJob = (DispatchJob *)FMOD_Object_Alloc(DispatchJob);
    FSBANK_ERRCHECK(newJob == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    fbResult = newJob->init(subSoundSource);
    FSBANK_ERRCHECK(fbResult);

    newJob->addBefore(&mWaitingJobsHead);
    autoNewJob.releasePtr();

    return FSBANK_OK;
}


FSBANK_RESULT Dispatcher::close()
{
    FMOD::LinkedListNode *current = NULL;

    while ((current = mWaitingJobsHead.getNext()) != &mWaitingJobsHead)
    {
        DispatchJob *job = SAFE_CAST(DispatchJob, current);
        
        assert(job != NULL);
        job->removeNode();
        job->release();
    }

    while ((current = mRetryJobsHead.getNext()) != &mRetryJobsHead)
    {
        DispatchJob *job = SAFE_CAST(DispatchJob, current);
        
        assert(job != NULL);
        job->removeNode();
        job->release();
    }

    for (unsigned int i = 0; i < mMaxRunningJobs; i++)
    {
        if (mRunningJobs[i].mJob != NULL)
        {     
            mRunningJobs[i].mJob->release();
            mRunningJobs[i].mJob = NULL;
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT Dispatcher::execute()
{
    FSBANK_RESULT fbResult = FSBANK_OK;

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    fbResult = processJobs();
    if (fbResult != FSBANK_OK)
    {
        // Ensure all jobs are stopped before continuing
        for (unsigned int i = 0; i < mMaxRunningJobs; i++)
        {
            while (mRunningJobs[i].mJob && !mRunningJobs[i].mJob->isFinished())
            {
                FMOD_OS_Time_Sleep(50);
            }
        }
    }

    return fbResult;
}


FSBANK_RESULT Dispatcher::processJobs()
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    FMOD_RESULT     fmResult        = FMOD_OK;
    FSBankSystem   *system          = NULL;
    bool            continueOnError = FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_IGNOREERRORS);
    unsigned int    failedCount     = 0;

    while (!mWaitingJobsHead.isEmpty() || !mRetryJobsHead.isEmpty() || !runningJobsIsEmpty())
    {
        // Start up some jobs from the waiting list (can have up to max jobs running here)
        while (!mWaitingJobsHead.isEmpty() && runningJobsFreeIndex() >= 0)
        {
            fbResult = runJob(SAFE_CAST(DispatchJob, mWaitingJobsHead.getNext()));
            FSBANK_ERRCHECK(fbResult);
        }

        // Start a job from the retry list (only one at a time)
        if (mWaitingJobsHead.isEmpty() && !mRetryJobsHead.isEmpty() && runningJobsIsEmpty())
        {
            fbResult = runJob(SAFE_CAST(DispatchJob, mRetryJobsHead.getNext()));
            FSBANK_ERRCHECK(fbResult);
        }

        // Remove any completed jobs
        for (unsigned int jobIndex = 0; jobIndex < mMaxRunningJobs; jobIndex++)
        {
            fbResult = validateRunningJob(jobIndex);
            if (fbResult != FSBANK_OK && continueOnError)
            {
                failedCount++;
            }
            else
            {
                FSBANK_ERRCHECK(fbResult);
            }
        }

        // Just yield, multithread performance needs this loop to react fast
        fmResult = FMOD_OS_Time_Sleep(0);
        FMOD_ERRCHECK(fmResult);

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    if (failedCount != 0)
    {
        return FSBANK_ERR_CANNOT_CONTINUE;
    }

    return FSBANK_OK;
}


FSBANK_RESULT Dispatcher::runJob(DispatchJob *job)
{
    int jobIndex = runningJobsFreeIndex();

    if (job == NULL || jobIndex < 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }
    
    // Remove from waiting or retry queue and assign to running list
    job->removeNode();
    mRunningJobs[jobIndex].mJob = job;
    mRunningJobs[jobIndex].mThread.wakeupThread();

    return FSBANK_OK;
}

    
void Dispatcher::workerThreadCallback(void *userData)
{
    DispatchAssignment *ass = (DispatchAssignment *)userData;

    LogManager::getInstance().registerJobForThread(ass->mThreadIndex, ass->mJob->getSubSoundSource()->subSoundIndex);
    
    ass->mJob->execute();
}


FSBANK_RESULT Dispatcher::validateRunningJob(unsigned int jobIndex)
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    DispatchJob    *job         = mRunningJobs[jobIndex].mJob;
    FSBANK_RESULT   jobResult   = FSBANK_OK;
    bool            finished    = false;

    if (jobIndex >= mMaxRunningJobs)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    if (job == NULL)
    {
        // Not an active job, no validating to do
        return FSBANK_OK;
    }

    finished  = job->isFinished();
    jobResult = job->getState();

    // Job completed successfully
    if (jobResult == FSBANK_OK && finished == true)
    {
        mRunningJobs[jobIndex].mJob = NULL;
        
        fbResult = job->release();
        FSBANK_ERRCHECK(fbResult);
    }
    // Job ran out of memory, retry
    else if (jobResult == FSBANK_ERR_MEMORY && job->getRetryCount() < MAX_RETRIES)
    {
        mRunningJobs[jobIndex].mJob = NULL;

        job->resetForRetry();
        job->addBefore(&mRetryJobsHead);
    }
    // Job has an unhandled error
    else if (jobResult != FSBANK_OK)
    {
        mRunningJobs[jobIndex].mJob = NULL;

        fbResult = job->release();
        FSBANK_ERRCHECK(fbResult);

        FSBANK_ERRCHECK(jobResult);
    }

    return FSBANK_OK;
}


bool Dispatcher::runningJobsIsEmpty() const
{
    for (unsigned int i = 0; i < mMaxRunningJobs; i++)
    {
        if (mRunningJobs[i].mJob != NULL)
        {
            return false;
        }
    }

    return true;
}


int Dispatcher::runningJobsFreeIndex() const
{
    for (unsigned int i = 0; i < mMaxRunningJobs; i++)
    {
        if (mRunningJobs[i].mJob == NULL)
        {
            return i;
        }
    }

    return -1;
}

};
