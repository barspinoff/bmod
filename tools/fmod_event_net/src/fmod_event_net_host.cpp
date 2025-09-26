/*
    fmod_event_net_host.cpp - Network host class
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#include "fmod_event_net_host.h"
#include "fmod_event_net_cmd.h"
#include "fmod_event_net_cmdqueue.h"
#include "fmod_time.h"
#include "fmod_debug.h"
#include <stdio.h>
#include <stdlib.h>


namespace FMOD
{


EventNetHost::EventNetHost()
{
    mNetEventSystem = 0;
    mAddr[0] = 0;
    mRemoteVersion = 0;
}


FMOD_RESULT EventNetHost::init(const char *url)
{
    unsigned int port;
    FMOD_RESULT  result;

    result = parseURL((char *)url, mAddr, &port);
    if (result != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::init", "invalid url\n"));
        return FMOD_ERR_INVALID_PARAM;
    }

    mNetThreadExit = 0;

    result = EventNetNode::init(port);
    if (result != FMOD_OK)
    {
        release();
        return result;
    }

    while (!mSocket)
    {
        if (mNetThreadExit == 2)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::init", "thread terminated prematurely\n"));
            release();
            return FMOD_ERR_NET_CONNECT;
        }

        FMOD_OS_Time_Sleep(1);
    }

    mNetEventSystem = new NetEventSystemI;
    if (!mNetEventSystem)
    {
        release();
        return FMOD_ERR_MEMORY;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventsystem;
        unsigned int flags;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length  = sizeof(cmd);
    cmd.header.flags   = 0;
    cmd.header.id      = CMD_GETREMOTEPOINTER;
    cmd.header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = 0;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::init", "CMD_GETREMOTEPOINTER failed\n"));
        release();
        return result;
    }
    
#ifdef PLATFORM_ENDIAN_BIG
    cmdret.flags = FMOD_SWAPENDIAN_DWORD(cmdret.flags);
#endif

    mNetEventSystem->mRemoteThis = cmdret.eventsystem;
    mNetEventSystem->setFlags(cmdret.flags);

    result = getRemoteVersion(&mRemoteVersion);
    if (result != FMOD_OK)
    {
        release();
        return result;
    }
    if (mRemoteVersion < FMOD_EVENT_NET_SUPPORTEDVERSION)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::init", "version mismatch (local = %x, remote = %x)\n", FMOD_EVENT_NET_VERSION, mRemoteVersion));
        release();
        return FMOD_ERR_VERSION;
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::init", "ok\n"));

    return FMOD_OK;
}


FMOD_RESULT EventNetHost::parseURL(char *url, char *addr, unsigned int *port)
{
    char *p = url, *portstart;

    while (*p && *p != ':')
    {
        if ((*p < '0' || *p > '9') && *p != '.')
        {
            return FMOD_ERR_INVALID_PARAM;
        }
        p++;
    }

    memcpy(addr, url, p - url);
    addr[p - url] = 0;

    if (*p == ':')
    {
        p++;
        portstart = p;
        while (*p)
        {
            if (*p < '0' || *p > '9')
            {
                return FMOD_ERR_INVALID_PARAM;
            }
            p++;
        }

        *port = atoi(portstart);
    }
    else
    {
        *port = FMOD_EVENT_NET_TARGETPORT;
    }

    return FMOD_OK;
}


FMOD_RESULT EventNetHost::getRemoteVersion(int *version)
{
    FMOD_RESULT result = FMOD_OK;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int version;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length  = sizeof(cmd);
    cmd.header.flags   = 0;
    cmd.header.id      = CMD_GETREMOTEVERSION;
    cmd.header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = 0;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        //AJS sending of cmd failed - panic
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.version = FMOD_SWAPENDIAN_DWORD(cmdret.version);
#endif    
    
    *version = cmdret.version;

    return FMOD_OK;
}


FMOD_RESULT EventNetHost::release()
{
    EventNetNode::release();

    if (mNetEventSystem)
    {
        delete mNetEventSystem;
        mNetEventSystem = 0;
    }

    return FMOD_OK;
}


FMOD_RESULT EventNetHost::update()
{
    FMOD_OS_CriticalSection_Enter(mCrit);

    EventNetNode::update();

    FMOD_OS_CriticalSection_Leave(mCrit);

    return FMOD_OK;
}


FMOD_RESULT EventNetHost::sendCommand(void *cmd, int length)
{
    if (!mSocket)
    {
        return FMOD_ERR_NET_CONNECT;
    }

    return EventNetNode::sendCommand(cmd, length);
}


FMOD_RESULT EventNetHost::netThread()
{
    int            ret;
    struct timeval tv;
    fd_set         readfd;
    fd_set         writefd;
    FMOD_RESULT    result;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::netThread", "\n"));

#if defined(PLATFORM_XENON) || defined(PLATFORM_WINDOWS) || defined(PLATFORM_DURANGO)
    {
        WSADATA wsadata;

        ret = WSAStartup(0x0002, &wsadata);
        if (ret)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::netThread", "WSAStartup returned %d\n", ret));
            goto ENDE;
        }
    }
#endif

    mNetThreadExit = 0;

    while (!mNetThreadExit)
    {
        FMOD_OS_CriticalSection_Enter(mCrit);

        if (!mSocket)
        {
            struct sockaddr_in servaddr;
            SOCKET sock;

            mReadQueue->freeBytes(mReadQueue->getLengthUsed());
            mWriteQueue->freeBytes(mWriteQueue->getLengthUsed());

            sock = socket(AF_INET, SOCK_STREAM, 0);
            if (sock == INVALID_SOCKET)
            {
                FMOD_OS_CriticalSection_Leave(mCrit);
                goto ENDE;
            }

            memset(&servaddr, 0, sizeof(servaddr));
            servaddr.sin_family = AF_INET;
#if defined(PLATFORM_ORBIS)
            sceNetInetPton(SCE_NET_AF_INET, mAddr, &servaddr.sin_addr);
#else
            *((unsigned long *)&servaddr.sin_addr) = inet_addr(mAddr);
#endif
            servaddr.sin_port = htons(mPort);

#if defined (PLATFORM_PS3) || defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_ORBIS)
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::netThread", "connecting\n"));
#else
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::netThread", "connecting to %d.%d.%d.%d\n",
                                                                        servaddr.sin_addr.S_un.S_un_b.s_b1,
                                                                        servaddr.sin_addr.S_un.S_un_b.s_b2,
                                                                        servaddr.sin_addr.S_un.S_un_b.s_b3,
                                                                        servaddr.sin_addr.S_un.S_un_b.s_b4));
#endif

            ret = connect(sock, (struct sockaddr *)&servaddr, sizeof(servaddr));
            if (ret == SOCKET_ERROR)
            {
                FMOD_OS_CriticalSection_Leave(mCrit);
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::netThread", "connection failed\n"));
                goto ENDE;
            }

            mSocket = sock;

            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::netThread", "connected\n"));
        }
        else
        {
            FD_ZERO(&readfd);
            FD_SET(mSocket, &readfd);
            FD_ZERO(&writefd);
            FD_SET(mSocket, &writefd);
            tv.tv_sec  = 0;
            tv.tv_usec = 0;

            ret = select((int)mSocket + 1, &readfd, &writefd, 0, &tv);
            if (ret == SOCKET_ERROR)
            {
                FMOD_OS_CriticalSection_Leave(mCrit);
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::netThread", "select failed\n"));
                goto ENDE;
            }

            if (ret)
            {
                result = FMOD_OK;

                if (FD_ISSET(mSocket, &readfd))
                {
                    /*
                        Read incoming data
                    */
                    result = readData();
                    if ((result != FMOD_OK) &&
                        (result != FMOD_ERR_NET_SOCKET_ERROR))
                    {
                        FMOD_OS_CriticalSection_Leave(mCrit);
                        goto ENDE;
                    }
                }

                if (!mWriteQueue->isEmpty() && (result == FMOD_OK))
                {
                    if (FD_ISSET(mSocket, &writefd))
                    {
                        /*
                            Write outgoing data
                        */
                        result = writeData();
                        if ((result != FMOD_OK) &&
                            (result != FMOD_ERR_NET_SOCKET_ERROR))
                        {
                            FMOD_OS_CriticalSection_Leave(mCrit);
                            goto ENDE;
                        }
                    }
                }

                if (result == FMOD_ERR_NET_SOCKET_ERROR)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetHost::netThread", "FMOD_ERR_NET_SOCKET_ERROR - closing socket\n"));

                    #if !(defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY))
                    closesocket(mSocket);
                    #endif

                    mSocket = 0;
                }
            }
        }

        FMOD_OS_CriticalSection_Leave(mCrit);

        {
            unsigned int thistime;

            result = FMOD_OS_Time_GetMs(&thistime);
            if (result != FMOD_OK)
            {
                goto ENDE;
            }

            mElapsedTime += (thistime - mLastTime);
            mLastTime = thistime;

            if (mElapsedTime >= 500)
            {
                mReadBPS  = (unsigned int)(mBytesRead    / (mElapsedTime / 1000.0f));
                mWriteBPS = (unsigned int)(mBytesWritten / (mElapsedTime / 1000.0f));
                mBytesRead = mBytesWritten = 0;
                mElapsedTime = 0;
            }
        }

        FMOD_OS_Time_Sleep(NODE_SLEEP_TIME);
    }

ENDE:
    if (mSocket)
    {
        #if !(defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY))
        closesocket(mSocket);
        #endif

        mSocket = 0;
    }

#if defined(PLATFORM_XENON) || defined(PLATFORM_WINDOWS) || defined(PLATFORM_DURANGO)
    WSACleanup();
#endif

    mNetThreadExit = 2;

    return FMOD_OK;
}


FMOD_RESULT EventNetHost::executeCmd(void *rawcmd)
{
    EventNetCmdHeader *thiscmd    = (EventNetCmdHeader *)rawcmd;
    EventNetCmdHeader *thiscmdret = (EventNetCmdHeader *)thiscmd->cmdret;

#ifdef PLATFORM_ENDIAN_BIG
    thiscmd->length = FMOD_SWAPENDIAN_DWORD(thiscmd->length);
    thiscmd->flags  = FMOD_SWAPENDIAN_WORD(thiscmd->flags);
    thiscmd->id     = FMOD_SWAPENDIAN_WORD(thiscmd->id);
#endif

    FLOG((FMOD_DEBUG_TYPE_NET, __FILE__, __LINE__, "EventNetHost::executeCmd", "cmd = %d  len = %d  flg = %x\n", thiscmd->id, thiscmd->length, thiscmd->flags));

    if (thiscmd->flags & FMOD_EVENT_NET_CMDRETURN)
    {
        if (thiscmdret)
        {
            memcpy(thiscmdret, thiscmd, thiscmd->length);
            thiscmdret->flags |= FMOD_EVENT_NET_CMDCOMPLETE;
        }
    }

    FLOG((FMOD_DEBUG_TYPE_NET, __FILE__, __LINE__, "EventNetHost::executeCmd", "ok\n"));

    return FMOD_OK;
}


}
