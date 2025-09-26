/*
    fmod_event_net_cmdqueue.cpp - Network command queue class
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#include "fmod_event_net_cmdqueue.h"
#include "fmod_event_net_cmd.h"
#include "fmod_debug.h"
#include "fmod_memory.h"
#include <string.h>


namespace FMOD
{


NetCmdQueue::NetCmdQueue()
{
    mBuffer     = 0;
    mBufferEnd  = 0;
    mBufferSize = 0;
    mFreeCursor = 0;
    mUsedCursor = 0;
}


bool NetCmdQueue::init(int buffersize)
{
    mBuffer = (char *)FMOD_Memory_Alloc(buffersize);
    if (!mBuffer)
    {
        return false;
    }

    mBufferSize = buffersize;
    mBufferEnd  = mBuffer + buffersize - 1;     // mBufferEnd points to the last byte in the buffer
    mFreeCursor = mBuffer;
    mUsedCursor = mBuffer;

    return true;
}


void NetCmdQueue::release()
{
    if (mBuffer)
    {
        FMOD_Memory_Free(mBuffer);
        mBuffer = 0;
    }
}


int NetCmdQueue::getLengthUsed()
{
    int length;

    if (mUsedCursor <= mFreeCursor)
    {
        length = (int)(mFreeCursor - mUsedCursor);
    }
    else
    {
        length = (int)(mBufferSize - (mUsedCursor - mFreeCursor));
    }

    return length;
}


int NetCmdQueue::getLengthFree()
{
    int length = mBufferSize - getLengthUsed() - 1;

    return (length < 0) ? 0 : length;
}


int NetCmdQueue::getLengthUsedCont()
{
    int length = getLengthUsed();

    if ((mUsedCursor + length - 1) > mBufferEnd)
    {
        length = (int)(mBufferEnd - mUsedCursor + 1);
    }

    return length;
}


int NetCmdQueue::getLengthFreeCont()
{
    int length = getLengthFree();

    if ((mFreeCursor + length - 1) > mBufferEnd)
    {
        length = (int)(mBufferEnd - mFreeCursor + 1);
    }

    return length;
}


int NetCmdQueue::getLengthUsedFrom(char *buf)
{
    int length;

    if (buf <= mFreeCursor)
    {
        length = (int)(mFreeCursor - buf);
    }
    else
    {
        length = (int)(mBufferSize - (buf - mFreeCursor));
    }

    return length;
}


bool NetCmdQueue::useBytes(int bytes)
{
//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::useBytes", "bytes = %d\n", bytes));

    if (getLengthFree() < bytes)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::useBytes", "getLengthFree() (%d) < bytes (%d)\n", getLengthFree(), bytes));
        return false;
    }

    mFreeCursor += bytes;
    if (mFreeCursor > mBufferEnd)
    {
        mFreeCursor = mBuffer + (mFreeCursor - mBufferEnd) - 1;
    }

    return true;
}


bool NetCmdQueue::freeBytes(int bytes)
{
//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::freeBytes", "bytes = %d\n", bytes));

    if (getLengthUsed() < bytes)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::freeBytes", "getLengthUsed() (%d) < bytes (%d)\n", getLengthUsed(), bytes));
        return false;
    }

    mUsedCursor += bytes;
    if (mUsedCursor > mBufferEnd)
    {
        mUsedCursor = mBuffer + (mUsedCursor - mBufferEnd) - 1;
    }

    return true;
}


bool NetCmdQueue::pushCmd(void *cmd, int length)
{
//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::pushCmd", "cmd = %p  length = %d\n", cmd, length));

    int freebytescont, bytestocopy;

    if (getLengthFree() < length)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::pushCmd", "error - getLengthFree() (%d) < length (%d)\n", getLengthFree(), length));
        return false;
    }

    freebytescont = getLengthFreeCont();
    bytestocopy   = freebytescont < length ? freebytescont : length;
    memcpy(getStartFree(), cmd, bytestocopy);
    if (!useBytes(bytestocopy))
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::pushCmd", "useBytes(%d) failed\n", bytestocopy));
        return false;
    }

    length -= bytestocopy;
    cmd     = ((char *)cmd) + bytestocopy;
    if (length)
    {
        freebytescont = getLengthFreeCont();
        bytestocopy   = freebytescont < length ? freebytescont : length;
        memcpy(getStartFree(), cmd, bytestocopy);
        if (!useBytes(bytestocopy))
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::pushCmd", "useBytes(%d) failed (2)\n", bytestocopy));
            return false;
        }

        length -= bytestocopy;
        cmd     = ((char *)cmd) + bytestocopy;
        if (length)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::pushCmd", "error - length = %d\n", length));
            return false;
        }
    }

    return true;
}


int NetCmdQueue::getCmdLength(char *buf)
{
    int lengthused = getLengthUsedFrom(buf);
    unsigned short cmdlength = 0;

    if (lengthused < sizeof(EventNetCmdHeader))
    {
        if (lengthused)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::getCmdLength", "lengthused = %d\n", lengthused));
        }

        return 0;
    }

    cmdlength = (*buf++) & 0xff;
    if (buf > mBufferEnd)
    {
        buf = mBuffer;
    }
    cmdlength |= ((*buf << 8) & 0xff00);

    if (cmdlength <= lengthused)
    {
//AJS        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::getCmdLength", "cmdlength = %d\n", cmdlength));
        return cmdlength;
    }
    else
    {
//AJS        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::getCmdLength", "cmdlength (%d) > lengthused (%D) - got partial command\n", cmdlength, lengthused));
        return 0;
    }
}


bool NetCmdQueue::popCmd(void *cmd, int length)
{
//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::popCmd", "cmd = %p  length = %d\n", cmd, length));

    int cmdlength, lengthcont, bytestocopy;

    cmdlength = getCmdLength((char *)getStartUsed());
    if (cmdlength)
    {
//AJS        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::popCmd", "cmdlength = %d\n", cmdlength));

        if (cmd)
        {
            if (length < cmdlength)
            {
//AJS                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::popCmd", "length (%d) < cmdlength (%d)\n", length, cmdlength));
                return false;
            }
            else
            {
                lengthcont  = getLengthUsedCont();
                bytestocopy = lengthcont < cmdlength ? lengthcont : cmdlength;
                memcpy(cmd, getStartUsed(), bytestocopy);
                freeBytes(bytestocopy);

                cmd = ((char *)cmd + bytestocopy);
                cmdlength -= bytestocopy;

                if (cmdlength)
                {
                    lengthcont  = getLengthUsedCont();
                    bytestocopy = lengthcont < cmdlength ? lengthcont : cmdlength;
                    memcpy(cmd, getStartUsed(), bytestocopy);
                    freeBytes(bytestocopy);

                    cmd = ((char *)cmd + bytestocopy);
                    cmdlength -= bytestocopy;
                    if (cmdlength)
                    {
//AJS                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::popCmd", "error - still got cmdlength %d\n", cmdlength));
                        return false;
                    }
                }

//AJS                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::popCmd", "got cmd\n"));
                return true;
            }
        }
        else
        {
//AJS            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::popCmd", "ignored cmd (length = %d)\n", cmdlength));
            freeBytes(cmdlength);
            return true;
        }
    }
    else
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::popCmd", "error - cmdlength null\n"));
        return false;
    }
}


bool NetCmdQueue::peekCmd(void **cmd, int *length)
{
//AJS    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetCmdQueue::peekCmd", "\n"));

    int cmdlength;

    if (!cmd || !length)
    {
        return false;
    }

    cmdlength = getCmdLength((char *)getStartUsed());
    if (cmdlength)
    {
        *cmd = getStartUsed();
        *length = cmdlength;
        return true;
    }
    else
    {
        *cmd = 0;
        *length = 0;
        return false;
    }
}


int NetCmdQueue::getNumCmds()
{
    char *buf = (char *)getStartUsed();
    int cmdlength, numcmds = 0;

    while ((cmdlength = getCmdLength(buf)))
    {
        buf += cmdlength;
        if (buf > mBufferEnd)
        {
            buf = mBuffer + (buf - mBufferEnd) - 1;
        }
        numcmds++;
    }

    return numcmds;
}


}
