/*
    fmod_event_net_node.cpp - Network node base class
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#include "fmod_settings.h"
#include "fmod_event_net_node.h"
#include "fmod_event_net_cmdqueue.h"
#include "fmod_event_neti.h"
#include "fmod_time.h"
#include "fmod_debug.h"
#include "fmod_winsock_errors.h"
#include <stdio.h>


namespace FMOD
{


THREAD_RETURNTYPE THREAD_CALLCONV NetThreadWrapper(void *param)
{
    EventNetNode *node = (EventNetNode *)param;
    node->netThread();
    THREAD_RETURN
}


EventNetNode::EventNetNode()
{
    mReadQueue       = 0;
    mWriteQueue      = 0;
    mNetThreadHandle = 0;
    mNetThreadExit   = 0;
    mSocket          = 0;
    mPort            = FMOD_EVENT_NET_TARGETPORT;
    mBytesRead       = 0;
    mBytesWritten    = 0;
    mReadBPS         = 0;
    mWriteBPS        = 0;
    mElapsedTime     = 0;
    mLastTime        = 0;
}


FMOD_RESULT EventNetNode::init(unsigned int port)
{
    mPort = port ? port : FMOD_EVENT_NET_TARGETPORT;

    mReadQueue = new NetCmdQueue;
    mReadQueue->init(FMOD_EVENT_NET_CMDQUEUESIZE);
    mWriteQueue = new NetCmdQueue;
    mWriteQueue->init(FMOD_EVENT_NET_CMDQUEUESIZE);

    FMOD_OS_CriticalSection_Create(&mCrit, false);

    return FMOD_OS_Thread_Create("FMOD EventNetNode Thread", NetThreadWrapper, this, FMOD_THREAD_PRIORITY_NORMAL, 0, 16 * 1024, &mNetThreadHandle);
}


FMOD_RESULT EventNetNode::release()
{
    if (mNetThreadHandle)
    {
        if (mNetThreadExit == 0)
        {
            mNetThreadExit = 1;
            do
            {
                FMOD_OS_Time_Sleep(2);

            } while (mNetThreadExit != 2);
        }

        mNetThreadHandle = 0;
    }

    FMOD_OS_CriticalSection_Free(mCrit);

    if (mReadQueue)
    {
        mReadQueue->release();
        delete mReadQueue;
        mReadQueue = 0;
    }

    if (mWriteQueue)
    {
        mWriteQueue->release();
        delete mWriteQueue;
        mWriteQueue = 0;
    }

    return FMOD_OK;
}


FMOD_RESULT EventNetNode::update()
{
    int numcmds, count;

    numcmds = mReadQueue->getNumCmds();

//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::update", "%d cmds\n", numcmds));

    for (count = 0; count < numcmds; count++)
    {
        char buf[FMOD_EVENT_NET_MAXCMDSIZE];

        if (mReadQueue->popCmd((char *)buf, FMOD_EVENT_NET_MAXCMDSIZE))
        {
            FMOD_RESULT result = executeCmd((void *)buf);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::update", "executeCmd failed (%d)\n", result));
                return result;
            }
        }
        else
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::update", "error popping cmd\n"));
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventNetNode::readData()
{
    int bytesread;
    int bytestoread = mReadQueue->getLengthFreeCont();

    if (bytestoread)
    {
//AJS        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::readData", "recv(%d, %p, %d)\n", mSocket, mReadQueue->getStartFree(), bytestoread));

        bytesread = recv(mSocket, (char *)mReadQueue->getStartFree(), bytestoread, 0);        
        if (bytesread == 0)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::readData", "!bytesread - connection closed gracefully\n"));
            return FMOD_ERR_NET_SOCKET_ERROR;
        }
        else if (bytesread == SOCKET_ERROR)
        {
            int err = WSAGetLastError();
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::readData", "SOCKET_ERROR (%d = %s)\n", err, FMOD_WINSOCK_ERROR(err)));
            return FMOD_ERR_NET_SOCKET_ERROR;
        }
        else
        {
//AJS            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::readData", "recv %d bytes\n ", bytesread));
            mReadQueue->useBytes(bytesread);
            mBytesRead += bytesread;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventNetNode::writeData()
{
    int bytessent;
    int bytestosend = mWriteQueue->getLengthUsedCont();

    if (bytestosend)
    {
//AJS        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::writeData", "send(%d, %p, %d)\n", mSocket, mWriteQueue->getStartUsed(), bytestosend));

        bytessent = send(mSocket, (char *)mWriteQueue->getStartUsed(), bytestosend, 0);
        if (!bytessent)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::writeData", "!bytessent - abnormal - connection closed gracefully\n"));
            return FMOD_ERR_NET_SOCKET_ERROR;
        }
        else if (bytessent == SOCKET_ERROR)
        {
            int err = WSAGetLastError();
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::writeData", "SOCKET_ERROR (%d = %s)\n", err, FMOD_WINSOCK_ERROR(err)));
            return FMOD_ERR_NET_SOCKET_ERROR;
        }
        else
        {
//AJS            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::writeData", "sent %d bytes\n", bytessent));
            mWriteQueue->freeBytes(bytessent);
            mBytesWritten += bytessent;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventNetNode::sendCommand(void *cmd, int length)
{
    FMOD_RESULT        result     = FMOD_OK;
    EventNetCmdHeader *thiscmd    = (EventNetCmdHeader *)cmd;
    EventNetCmdHeader *thiscmdret = (EventNetCmdHeader *)thiscmd->cmdret;
    unsigned int       end_time, start_time;

//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::sendCommand", "cmd = %d  len = %d  flg = %x  (sock %d)\n", thiscmd->id, thiscmd->length, thiscmd->flags, mSocket));

#ifdef PLATFORM_ENDIAN_BIG
    thiscmd->length = FMOD_SWAPENDIAN_DWORD(thiscmd->length);
    thiscmd->flags  = FMOD_SWAPENDIAN_WORD(thiscmd->flags);
    thiscmd->id     = FMOD_SWAPENDIAN_WORD(thiscmd->id);
#endif


    FMOD_OS_Time_GetMs(&start_time);
    FMOD_OS_CriticalSection_Enter(mCrit);
    FMOD_OS_Time_GetMs(&end_time);

//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::sendCommand", "enter = %d ms\n", end_time - start_time));

    FMOD_OS_Time_GetMs(&start_time);
    if (!mWriteQueue->pushCmd(cmd, length))
    {
        result = FMOD_ERR_MEMORY;
    }
    FMOD_OS_Time_GetMs(&end_time);
//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::sendCommand", "mWriteQueue->pushCmd = %d ms\n", end_time - start_time));

    FMOD_OS_CriticalSection_Leave(mCrit);

    if (result != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::sendCommand", "write queue full\n"));
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    thiscmd->length = FMOD_SWAPENDIAN_DWORD(thiscmd->length);
    thiscmd->flags  = FMOD_SWAPENDIAN_WORD(thiscmd->flags);
    thiscmd->id     = FMOD_SWAPENDIAN_WORD(thiscmd->id);
#endif

    if (!(thiscmd->flags & FMOD_EVENT_NET_CMDRETURN))
    {
        if (thiscmdret)
        {
            unsigned int thistime, lasttime;
            int timeleft = FMOD_EVENT_NET_CMDRETURN_TIMEOUT;

            result = FMOD_OS_Time_GetMs(&lasttime);
            if (result != FMOD_OK)
            {
                return result;
            }

#ifdef PLATFORM_ENDIAN_BIG
            thiscmdret->length = FMOD_SWAPENDIAN_DWORD(thiscmdret->length);
            thiscmdret->flags  = FMOD_SWAPENDIAN_WORD(thiscmdret->flags);
            thiscmdret->id     = FMOD_SWAPENDIAN_WORD(thiscmdret->id);
#endif

//AJS            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::sendCommand", "entering wait for return\n"));
            while (!(thiscmdret->flags & FMOD_EVENT_NET_CMDCOMPLETE))
            {
                FMOD_OS_Time_Sleep(NODE_SLEEP_TIME);

                FMOD_OS_CriticalSection_Enter(mCrit);
                EventNetNode::update();
                FMOD_OS_CriticalSection_Leave(mCrit);

                result = FMOD_OS_Time_GetMs(&thistime);
                if (result != FMOD_OK)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::sendCommand", "FMOD_Time_Get failed\n"));
                    return result;
                }
                timeleft -= (int)(thistime - lasttime);
                if (timeleft <= 0)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::sendCommand", "timed out waiting for completion (sock %d)\n", mSocket));
                    return FMOD_ERR_NET_SOCKET_ERROR;
                }
                lasttime = thistime;
            }
        }
    }

//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetNode::sendCommand", "ok\n"));

    return FMOD_OK;
}


}
