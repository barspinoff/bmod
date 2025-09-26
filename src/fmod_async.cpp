#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_NONBLOCKING

#include "fmod_async.h"
#include "fmod_debug.h"
#include "fmod_dspi.h"
#include "fmod_soundi.h"
#include "fmod_string.h"
#include "fmod_systemi.h"

namespace FMOD
{

AsyncThread *AsyncThread::gAsyncThread[FMOD_ASYNC_MAXTHREADS] = { 0,0,0,0,0 };


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
void asyncThreadFunc(void *data)
{
    AsyncThread *asyncThread = (AsyncThread *)data;
    asyncThread->threadFunc();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
AsyncThread::AsyncThread()
{
    mCrit         = 0;
    mThreadActive = false;
    mBusy         = false;
    mCallbackHead.initNode();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT AsyncThread::shutDown()
{
    if (FMOD::gGlobal->gAsyncCrit)
    {
        int count;

        FMOD_OS_CriticalSection_Enter(FMOD::gGlobal->gAsyncCrit);
        for (count = 0; count < FMOD_ASYNC_MAXTHREADS; count++)
        {
            if (gAsyncThread[count])
            {
                gAsyncThread[count]->release();
                gAsyncThread[count] = 0;
            }
        }
        FMOD_OS_CriticalSection_Leave(FMOD::gGlobal->gAsyncCrit);
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT AsyncThread::addCallback(FMOD_ASYNC_CALLBACK callback)
{
    LinkedListNode *node = (LinkedListNode *)FMOD_Object_AllocType(LinkedListNode, FMOD_MEMORY_PERSISTENT);
    if (!node)
    {
        return FMOD_ERR_MEMORY;
    }

    FMOD_OS_CriticalSection_Enter(FMOD::gGlobal->gAsyncCrit);
    {
        node->addBefore(&mCallbackHead);
        node->setData((void *)callback);
    }
    FMOD_OS_CriticalSection_Leave(FMOD::gGlobal->gAsyncCrit);

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT AsyncThread::removeCallback(FMOD_ASYNC_CALLBACK callback)
{
    LinkedListNode *callbacknode;

    FMOD_OS_CriticalSection_Enter(FMOD::gGlobal->gAsyncCrit);
    {
        for (callbacknode = mCallbackHead.getNext(); callbacknode != &mCallbackHead; callbacknode = callbacknode->getNext())
        {
            if (callbacknode->getData() == (void *)callback)
            {
                callbacknode->removeNode();
                FMOD_Memory_Free(callbacknode);
                break;
            }
        }
    }
    FMOD_OS_CriticalSection_Leave(FMOD::gGlobal->gAsyncCrit);

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT AsyncThread::init(SystemI *system)
{
    FMOD_RESULT result;
    char s[256];

    result = FMOD_OS_CriticalSection_Create(&mCrit);
    if (result != FMOD_OK)
    {
        return result;
    }
    
    FMOD_snprintf(s, 256, "FMOD nonblocking thread (%d)", mIndex);
    
    result = mThread.initThread(s, asyncThreadFunc, this, ASYNC_THREADPRIORITY, 0, system->mAdvancedSettings.stackSizeNonBlocking, true, 0, system);
    if (result != FMOD_OK)
    {
        return result;
    }

    mThreadActive = true;

    FLOG((FMOD_DEBUG_USER_ANDREW, __FILE__, __LINE__, "AsyncThread::init", "created thread for %p\n", this));

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT AsyncThread::release()
{
    FMOD_OS_CriticalSection_Enter(mCrit);
    {
        if (mHead.getNext() != &mHead)
        {
            FLOG((FMOD_DEBUG_USER_ANDREW, __FILE__, __LINE__, "AsyncThread::reallyRelease", "%p queue not empty\n", this));
        }
        if (mBusy)
        {
            FLOG((FMOD_DEBUG_USER_ANDREW, __FILE__, __LINE__, "AsyncThread::reallyRelease", "%p still busy\n", this));
        }

        LinkedListNode *next, *current = mCallbackHead.getNext();
        while (current != &mCallbackHead)
        {
            next = current->getNext();
            current->removeNode();
            FMOD_Memory_Free(current);
            current = next;
        }
    }
    FMOD_OS_CriticalSection_Leave(mCrit);

    // FMOD_OS_CriticalSection_Enter(FMOD::gGlobal->gAsyncCrit);
    removeNode();
    // FMOD_OS_CriticalSection_Leave(FMOD::gGlobal->gAsyncCrit);

    mThreadActive = false;
    mThread.closeThread();

    if (mCrit)
    {
        FMOD_OS_CriticalSection_Free(mCrit);
    }

    FLOG((FMOD_DEBUG_USER_ANDREW, __FILE__, __LINE__, "AsyncThread::reallyRelease", "released thread for %p\n", this));

    FMOD_Memory_Free(this);

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT AsyncThread::wakeupThread()
{
    return mThread.wakeupThread();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT AsyncThread::threadFunc()
{
    FMOD_RESULT     result = FMOD_OK;
    SoundI         *sound = 0;
    SystemI        *system;
    LinkedListNode *current;

    if (mThreadActive)
    {
        FMOD_OS_CriticalSection_Enter(mCrit);
        {
            FMOD_DEBUG_RANDOMSTALL(20, 5);
        
            current = mHead.getNext();
            if (current != &mHead)
            {
                sound  = (SoundI *)current->getData();
                current->removeNode();
                mBusy = true;
            }
            else
            {
                current = 0;
            }
        }
        FMOD_OS_CriticalSection_Leave(mCrit);

        FMOD_DEBUG_RANDOMSTALL(20, 5);

        if (sound)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "AsyncThread::threadFunc", "Starting Asynchronous operation on sound %p\n", sound));
            FLOG_INDENT(4);

            system = sound->mSystem;

            if (sound->mOpenState == FMOD_OPENSTATE_LOADING)
            {
                if (sound->mMode & (FMOD_OPENMEMORY | FMOD_OPENMEMORY_POINT))
                {
                    result = system->createSoundInternal((const char *)sound->mAsyncData->mNameData, sound->mMode, sound->mAsyncData->mBufferSize, sound->mAsyncData->mBufferSizeType, sound->mAsyncData->mExInfoExists ? &sound->mAsyncData->mExInfo : 0, 0, true, &sound);
                }
                else
                {
                    result = system->createSoundInternal(sound->mAsyncData->mName, sound->mMode, sound->mAsyncData->mBufferSize, sound->mAsyncData->mBufferSizeType, sound->mAsyncData->mExInfoExists ? &sound->mAsyncData->mExInfo : 0, 0, true, &sound);
                }

                if (result == FMOD_OK && sound->mAsyncData->mExInfoExists)
                {
                    sound->mUserData = sound->mAsyncData->mExInfo.userdata;
                }
            }
#ifdef FMOD_SUPPORT_STREAMING
#ifdef FMOD_SUPPORT_NONBLOCKSETPOS
            else if (sound->mOpenState == FMOD_OPENSTATE_SETPOSITION)
            {
                Stream *stream = SAFE_CAST(Stream, sound);

                /*
                    Block here and wait for stream thread to stop doing stuff.
                */
                while (!(stream->mFlags & (FMOD_SOUND_FLAG_SETPOS_SAFE | FMOD_SOUND_FLAG_THREADFINISHED)))
                {
                    FMOD_OS_Time_Sleep(10);
                }

                if (!(stream->mFlags & FMOD_SOUND_FLAG_THREADFINISHED))
                {
                    result = stream->mChannel->setPositionEx(sound->mAsyncData->mPosition, sound->mAsyncData->mPositionType, true);
                    if (result == FMOD_OK)
                    {
                        stream->mChannel->mFlags &= ~CHANNELREAL_FLAG_PAUSEDFORSETPOS;

                	    FMOD_OS_CriticalSection_Enter(sound->mSystem->mStreamRealchanCrit);
                        if (stream->mChannel->mRealChannel[0])
                        {
                            stream->mChannel->setPaused(stream->mChannel->mFlags & CHANNELREAL_FLAG_PAUSED ? true : false);
                        }
                	    FMOD_OS_CriticalSection_Leave(sound->mSystem->mStreamRealchanCrit);
                    }
                    else if (result == FMOD_ERR_INVALID_HANDLE)
                    {
                        result = FMOD_OK;
                    }
                }
            }
#endif
            else if (sound->mOpenState == FMOD_OPENSTATE_SEEKING)
            {
                Stream *stream = SAFE_CAST(Stream, sound);
                
#ifdef FMOD_SUPPORT_SENTENCING
                if (stream->mSubSoundList)
                {
                    result = FMOD_OK;
                }
                else
#endif
                {
                    result = stream->updateSubSound(stream->mSubSoundIndex, false);
                }
                
                if (result == FMOD_OK)
                {
                    result = stream->setPosition(0, FMOD_TIMEUNIT_PCM);                               
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "AsyncThread::threadFunc", "done setposition\n"));
                    if (result == FMOD_OK)
                    {
                        result = stream->flush();
                        if (result == FMOD_OK)
                        {
                            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "AsyncThread::threadFunc", "done flush\n"));
                        }
                        else
                        {
                            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "AsyncThread::threadFunc", "stream->flush returned %d\n", result));
                        }
                    }
                    else
                    {
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "AsyncThread::threadFunc", "stream->setPosition returned %d\n", result));
                    }
                }
            }
#endif
            else
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "AsyncThread::threadFunc", "AsyncThread::threadFunc: unexpected mOpenState (%d).  Result = %d\n", sound->mOpenState, result));
            }
            
            FMOD_DEBUG_RANDOMSTALL(20, 5);
            
            sound->mAsyncData->mResult = result;
            sound->mFlags             |= FMOD_SOUND_FLAG_DONOTRELEASE;                                               /* Dissalow release... */
            sound->mOpenState          = (result == FMOD_OK) ? FMOD_OPENSTATE_READY : FMOD_OPENSTATE_ERROR;     /* .. but allow everything else. */

            if (sound->mAsyncData->mExInfoExists)
            {
                sound->mUserData = sound->mAsyncData->mExInfo.userdata;
            }                       
            if (sound->mSubSoundParent)
            {
                sound->mSubSoundParent->mOpenState = sound->mOpenState;
            }
            if (sound->mSubSoundShared)
            {
                sound->mSubSoundShared->mOpenState = sound->mOpenState;
            }
            else if (sound->isStream() && sound->mNumSubSounds == 1 && sound->mSubSound[0])
            {
                sound->mSubSound[0]->mOpenState = sound->mOpenState;
            }            
            mBusy                      = false;

            if (sound->mAsyncData->mExInfoExists && sound->mAsyncData->mExInfo.nonblockcallback)
            {
                sound->mAsyncData->mExInfo.nonblockcallback((FMOD_SOUND *)sound, result);
            }

            sound->mFlags &= ~FMOD_SOUND_FLAG_DONOTRELEASE;

            FLOG_INDENT(-4);
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "AsyncThread::threadFunc", "Finished Asynchronous operation on sound %p\n", sound));
        }

        /*
            Call any callbacks that have been added
        */
        LinkedListNode *node;

        FMOD_OS_CriticalSection_Enter(mCrit);
        {
            node = mCallbackHead.getNext();
        }
        FMOD_OS_CriticalSection_Leave(mCrit);

        while (node != &mCallbackHead)
        {
            FMOD_ASYNC_CALLBACK callback = (FMOD_ASYNC_CALLBACK)node->getData();

            result = callback(mIndex);
            if (result != FMOD_OK)
            {
                return result;
            }

            FMOD_OS_CriticalSection_Enter(mCrit);
            {
                node = node->getNext();
            }
            FMOD_OS_CriticalSection_Leave(mCrit);
        }

    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT AsyncThread::getAsyncThread(SystemI *system, int threadindex, AsyncThread **asyncthread)
{
    if (!gAsyncThread[threadindex])
    {
        FMOD_RESULT result;
        
        gAsyncThread[threadindex] = FMOD_Object_AllocType(AsyncThread, FMOD_MEMORY_PERSISTENT);
        if (!gAsyncThread[threadindex])
        {
            return FMOD_ERR_MEMORY;
        }
        gAsyncThread[threadindex]->mIndex = threadindex;

        result = gAsyncThread[threadindex]->init(system);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    *asyncthread = gAsyncThread[threadindex];

    return FMOD_OK;
}


}

#endif
