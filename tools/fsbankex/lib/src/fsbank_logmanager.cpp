#include "fsbank_logmanager.h"
#include "fsbank_system.h"
#include "fsbank_misc.h"
#include "fmod_memory.h"
#include "fmod_autocleanup.h"
#include "fmod_localcriticalsection.h"
#include "fmod_string.h"
#include <assert.h>
#include <stdarg.h>

namespace FSBANK
{

LogManager LogManager::gLogManager;

LogManager::LogManager()
{
    mListCrit = NULL;
    mDeactivated = false;
    mInitialised = false;
}


FSBANK_RESULT LogManager::init(unsigned int maxRegisteredJobs, bool silentMode)
{
    FMOD_RESULT fmResult = FMOD_OK;

    if (silentMode)
    {
        mDeactivated = true;
    }
    else
    {
        fmResult = FMOD_OS_CriticalSection_Create(&mListCrit);
        FMOD_ERRCHECK(fmResult);

        mMaxRegisteredJobs = maxRegisteredJobs + 1; // One extra for the main thread

        mRegisteredJobs = (RegisteredJobForThread *)FMOD_Memory_Calloc(mMaxRegisteredJobs * sizeof(RegisteredJobForThread));
        FSBANK_ERRCHECK(mRegisteredJobs == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        mInitialised = true;
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT LogManager::release()
{
    if (!mInitialised)
    {
        return FSBANK_OK;
    }

    FMOD_OS_CriticalSection_Enter(mListCrit);
    {
        FMOD::LinkedListNode *node = NULL;

        while ((node = mWaitingHead.getNext()) != &mWaitingHead)
        {
            FMOD_Memory_Free(node->getData());
            node->removeNode();
            FMOD_Memory_Free(node);
        }

        while ((node = mConsumedHead.getNext()) != &mConsumedHead)
        {
            FMOD_Memory_Free(node->getData());
            node->removeNode();
            FMOD_Memory_Free(node);
        }

        while ((node = mFreeHead.getNext()) != &mFreeHead)
        {
            FMOD_Memory_Free(node->getData());
            node->removeNode();
            FMOD_Memory_Free(node);
        }
    }
    FMOD_OS_CriticalSection_Leave(mListCrit);

    FMOD_Memory_Free(mRegisteredJobs);
    FMOD_OS_CriticalSection_Free(mListCrit);

    mListCrit       = NULL;
    mDeactivated    = false;
    mInitialised    = false;
    
    return FSBANK_OK;
}


FSBANK_RESULT LogManager::fetchNextProgressItem(const FSBANK_PROGRESSITEM **progressItem)
{
    FMOD::LinkedListNode   *node        = NULL;
    FSBANK_PROGRESSITEM    *nodeData    = NULL;

    if (progressItem == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    if (mDeactivated || !mInitialised)
    {
        *progressItem = NULL;
        return FSBANK_OK;
    }

    FMOD::LocalCriticalSection crit(mListCrit, true);

    if (mWaitingHead.isEmpty())
    {
        *progressItem = NULL;
    }
    else
    {
        node     = mWaitingHead.getNext();
        nodeData = (FSBANK_PROGRESSITEM *)node->getData();
        
        node->removeNode();
        node->setData(nodeData);
        node->addBefore(&mConsumedHead);

        *progressItem = nodeData;
    }

    return FSBANK_OK;
}


FSBANK_RESULT LogManager::releaseProgressItem(const FSBANK_PROGRESSITEM *progressItem)
{
    FMOD::LinkedListNode   *node        = NULL;
    FSBANK_PROGRESSITEM    *nodeData    = NULL;

    if (mDeactivated || !mInitialised)
    {
        return FSBANK_OK;
    }

    if (progressItem == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    FMOD::LocalCriticalSection crit(mListCrit, true);

    for (node = mConsumedHead.getNext(); node != &mConsumedHead; node = node->getNext())
    {
        nodeData = (FSBANK_PROGRESSITEM *)node->getData();

        if (nodeData == progressItem)
        {
            if (nodeData->stateData != NULL)
            {
                FMOD_Memory_Free((void *)nodeData->stateData);
                nodeData->stateData = NULL;
            }

            node->removeNode();
            node->setData(nodeData);
            node->addBefore(&mFreeHead);

            break;
        }
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT LogManager::logState(FSBANK_STATE state, void *data)
{
    FSBANK_RESULT                   fbResult        = FSBANK_OK;
    FMOD::LinkedListNode           *node            = NULL;
    FSBANK_PROGRESSITEM            *nodeData        = NULL;
    const RegisteredJobForThread   *jobForThread    = NULL;
    FMOD::LocalCriticalSection      crit(mListCrit, true);

    if (mDeactivated)
    {
        return FSBANK_OK;
    }

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    if (mFreeHead.isEmpty())
    {
        fbResult = allocateFreeNodes(100);
        FSBANK_ERRCHECK(fbResult);
    }

    node        = mFreeHead.getNext();
    nodeData    = (FSBANK_PROGRESSITEM *)node->getData();

    fbResult = findRegisteredJob(&jobForThread);
    FSBANK_ERRCHECK(fbResult);

    if (jobForThread != NULL)
    {
        nodeData->subSoundIndex = jobForThread->subSoundIndex;
        nodeData->threadIndex   = jobForThread->threadIndex;
    }
    else
    {
        nodeData->subSoundIndex = -1;
        nodeData->threadIndex   = -1;
    }

    nodeData->state     = state;
    nodeData->stateData = data;

    node->removeNode();
    node->setData(nodeData);
    node->addBefore(&mWaitingHead);

    return FSBANK_OK;
}


FSBANK_RESULT LogManager::logError(FSBANK_RESULT errorCode, const char *format, ...)
{
    FSBANK_STATEDATA_FAILED    *errorData   = 0;
    va_list                     argList;    

    if (mDeactivated)
    {
        return FSBANK_OK;
    }

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    errorData = (FSBANK_STATEDATA_FAILED *)FMOD_Memory_Calloc(sizeof(FSBANK_STATEDATA_FAILED));
    FSBANK_ERRCHECK(errorData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    errorData->errorCode = errorCode;

	va_start(argList, format);
    FMOD_vsnprintf(errorData->errorString, sizeof(errorData->errorString), format, argList);
    va_end(argList);

    logState(FSBANK_STATE_FAILED, errorData);
    return FSBANK_OK;
}


FSBANK_RESULT LogManager::logWarning(FSBANK_RESULT warnCode, const char *format, ...)
{
    FSBANK_STATEDATA_WARNING   *warnData    = 0;
    va_list                     argList;    

    if (mDeactivated)
    {
        return FSBANK_OK;
    }

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    warnData = (FSBANK_STATEDATA_WARNING *)FMOD_Memory_Calloc(sizeof(FSBANK_STATEDATA_WARNING));
    FSBANK_ERRCHECK(warnData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    warnData->warnCode = warnCode;

    va_start(argList, format);
    FMOD_vsnprintf(warnData->warningString, sizeof(warnData->warningString), format, argList);
    va_end(argList);

    logState(FSBANK_STATE_WARNING, warnData);
    return FSBANK_OK;
}


FSBANK_RESULT LogManager::registerJobForThread(int threadIndex, int subSoundIndex)
{
    FMOD_RESULT         fmResult    = FMOD_OK;
    FMOD_UINT_NATIVE    threadID    = 0;
    
    if (mDeactivated)
    {
        return FSBANK_OK;
    }

    assert(mInitialised);

    if (threadIndex < -1 || threadIndex >= (int)mMaxRegisteredJobs || subSoundIndex < -1)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    fmResult = FMOD_OS_Thread_GetCurrentID(&threadID);
    FMOD_ERRCHECK(fmResult);

    mRegisteredJobs[threadIndex + 1].threadID       = threadID;
    mRegisteredJobs[threadIndex + 1].subSoundIndex  = subSoundIndex;
    mRegisteredJobs[threadIndex + 1].threadIndex    = threadIndex;
    
    return FSBANK_OK;
}


FSBANK_RESULT LogManager::findRegisteredJob(const RegisteredJobForThread **jobForThread)
{
    FMOD_RESULT         fmResult    = FMOD_OK;
    FMOD_UINT_NATIVE    threadID    = 0;
    
    if (jobForThread == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    assert(mInitialised);

    fmResult = FMOD_OS_Thread_GetCurrentID(&threadID);
    FMOD_ERRCHECK(fmResult);

    for (unsigned int i = 0; i < mMaxRegisteredJobs; i++)
    {
        if (mRegisteredJobs[i].threadID == threadID)
        {
            *jobForThread = &mRegisteredJobs[i];
            break;
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT LogManager::allocateFreeNodes(unsigned int numNodesToAlloc)
{
    assert(mInitialised);

    for (unsigned int i = 0; i < numNodesToAlloc; i++)
    {
        FMOD::LinkedListNode   *node        = NULL;
        FSBANK_PROGRESSITEM    *nodeData    = NULL;
        FMOD::AutoFree          autoNode;
        FMOD::AutoFree          autoNodeData;

        autoNode = node = (FMOD::LinkedListNode *)FMOD_Object_Alloc(FMOD::LinkedListNode);
        FSBANK_ERRCHECK(node == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        autoNodeData = nodeData = (FSBANK_PROGRESSITEM *)FMOD_Object_Alloc(FSBANK_PROGRESSITEM);
        FSBANK_ERRCHECK(nodeData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        node->setData(nodeData);
        node->addBefore(&mFreeHead);
        autoNode.releasePtr();
        autoNodeData.releasePtr();
    }

    return FSBANK_OK;
}

};
