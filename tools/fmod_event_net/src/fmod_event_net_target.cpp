/*
    fmod_event_net_target.cpp - Network target class
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#include "fmod_settings.h"
#include "fmod_event_net_target.h"
#include "../../fmod_event/src/fmod_eventsystemi.h"
#include "fmod_event_net_cmd.h"
#include "fmod_event_net_cmdqueue.h"
#include <stdio.h>

namespace FMOD
{


EventNetTarget::EventNetTarget()
{
    mEventSystem = 0;
}


FMOD_RESULT EventNetTarget::init(unsigned int port)
{
    return EventNetNode::init(port);
}


FMOD_RESULT EventNetTarget::release()
{
    return EventNetNode::release();
}


FMOD_RESULT EventNetTarget::update()
{
    FMOD_OS_CriticalSection_Enter(mCrit);

    FMOD_RESULT result = EventNetNode::update();
    if (result != FMOD_OK)
    {
        FMOD_OS_CriticalSection_Leave(mCrit);
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::update", "EventNetNode::update failed (%d)\n", result));
        return result;
    }

    FMOD_OS_CriticalSection_Leave(mCrit);

    return FMOD_OK;
}


FMOD_RESULT EventNetTarget::netThread()
{
    FMOD_RESULT        result;
    int                ret;
    struct timeval     tv;
    struct sockaddr_in servaddr;
    fd_set             readfd;
    fd_set             writefd;
    SOCKET             listen_socket = 0;
    unsigned int       start_time, end_time;

#ifdef PLATFORM_XENON
    XNetStartupParams xnsp;

    memset( &xnsp, 0, sizeof( xnsp ) );
    xnsp.cfgSizeOfStruct = sizeof( XNetStartupParams );
    xnsp.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;

    if (XNetStartup( &xnsp ) != 0)
    {
        goto ENDE;
    }
#endif

#if defined(PLATFORM_XENON) || defined(PLATFORM_WINDOWS) || defined(PLATFORM_DURANGO)
    {
        WSADATA            wsadata;
        
        ret = WSAStartup(0x0002, &wsadata);
        if (ret)
        {
            goto ENDE;
        }
    }
#endif

    mNetThreadExit = 0;

    /*
        Setup a socket to listen on
    */
    listen_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_socket == INVALID_SOCKET)
    {
        goto ENDE;
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;

#if defined(PLATFORM_XENON) || defined(PLATFORM_WINDOWS) || defined(PLATFORM_DURANGO)
    servaddr.sin_addr.S_un.S_addr = htonl(INADDR_ANY);
#endif
    servaddr.sin_port = htons(mPort);

    ret = bind(listen_socket, (struct sockaddr *)&servaddr, sizeof(servaddr));
    if (ret == SOCKET_ERROR)
    {
        goto ENDE;
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "listening on port %d\n", mPort));

    ret = listen(listen_socket, 3);
    if (ret == SOCKET_ERROR)
    {
        goto ENDE;
    }

    while (!mNetThreadExit)
    {
        FMOD_OS_CriticalSection_Enter(mCrit);

        if (!mSocket)
        {
            FD_ZERO(&readfd);
            FD_SET(listen_socket, &readfd);
            tv.tv_sec  = 0;
            tv.tv_usec = 0;

            FMOD_OS_Time_GetMs(&start_time);
            #ifdef PLATFORM_PS3
            ret = socketselect(FD_SETSIZE, &readfd, 0, 0, &tv);
            #else
            ret = select((int)listen_socket + 1, &readfd, 0, 0, &tv);
            #endif
            FMOD_OS_Time_GetMs(&end_time);
            if (ret == SOCKET_ERROR)
            {
                FMOD_OS_CriticalSection_Leave(mCrit);
                goto ENDE;
            }

            if (ret == 1)
            {
                if (FD_ISSET(listen_socket, &readfd))
                {
                    struct sockaddr_in hostaddr;
                    #if defined(PLATFORM_PS3) || defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_ORBIS)
                    socklen_t sockaddrlen = sizeof(sockaddr_in);
                    #else
                    int       sockaddrlen = sizeof(sockaddr_in);
                    #endif
                    SOCKET sock;

                    mReadQueue->freeBytes(mReadQueue->getLengthUsed());
                    mWriteQueue->freeBytes(mWriteQueue->getLengthUsed());

                    FMOD_OS_Time_GetMs(&start_time);
                    sock = accept(listen_socket, (struct sockaddr *)&hostaddr, &sockaddrlen);
                    FMOD_OS_Time_GetMs(&end_time);
                    if (sock == INVALID_SOCKET)
                    {
                        FMOD_OS_CriticalSection_Leave(mCrit);
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "accept failed\n"));
                        goto ENDE;
                    }

#if defined(PLATFORM_PS3) || defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_ORBIS)
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "accepting connection\n"));
#else
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "accepting connection from %d.%d.%d.%d (%d ms)\n",
                                                                    hostaddr.sin_addr.S_un.S_un_b.s_b1,
                                                                    hostaddr.sin_addr.S_un.S_un_b.s_b2,
                                                                    hostaddr.sin_addr.S_un.S_un_b.s_b3,
                                                                    hostaddr.sin_addr.S_un.S_un_b.s_b4,
                                                                    end_time - start_time));
#endif
                    if (!mEventSystem)
                    {
                        EventSystem *event_system = NULL;
                        
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "audition mode\n"));

                        result = FMOD::EventSystem_Create(&event_system);
                        if (result != FMOD_OK)
                        {
                            FMOD_OS_CriticalSection_Leave(mCrit);
                            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "FMOD::EventSystem_Create returned %d\n", result));
                            goto ENDE;
                        }

                        mEventSystem = (FMOD::EventSystemI *)event_system;
                        mEventSystem->setFlags(EVENTSYSTEM_FLAGS_AUDITION);

#ifdef PLATFORM_XENON   // No hardware channels so we can always see the spectrum :rolleyes:
                        FMOD::System *sys;
                        result = mEventSystem->getSystemObject(&sys);
                        result = sys->setHardwareChannels(0);
#endif
                    }
                    else
                    {
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "attach mode\n"));

                        mEventSystem->setFlags(EVENTSYSTEM_FLAGS_ATTACH);
                    }

                    mSocket = sock;
                }
            }
        }

        if (mSocket)
        {
            FD_ZERO(&readfd);
            FD_SET(mSocket, &readfd);
            FD_ZERO(&writefd);
            FD_SET(mSocket, &writefd);
            tv.tv_sec  = 0;
            tv.tv_usec = 0;

            FMOD_OS_Time_GetMs(&start_time);
            #ifdef PLATFORM_PS3
            ret = socketselect(mSocket + 1, &readfd, &writefd, 0, &tv);
            #else
            ret = select((int)mSocket + 1, &readfd, &writefd, 0, &tv);
            #endif
            FMOD_OS_Time_GetMs(&end_time);
            if (ret == SOCKET_ERROR)
            {
                FMOD_OS_CriticalSection_Leave(mCrit);
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "select failed\n"));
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
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "FMOD_ERR_NET_SOCKET_ERROR - closing socket\n"));
                    
                    #if !(defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY))
                    closesocket(mSocket);
                    #endif

                    mSocket = 0;

                    mReadQueue->freeBytes(mReadQueue->getLengthUsed());
                    mWriteQueue->freeBytes(mWriteQueue->getLengthUsed());

                    if (mEventSystem->getFlags() & EVENTSYSTEM_FLAGS_AUDITION)
                    {
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "audition mode - releasing eventsystem\n"));

                        result = mEventSystem->unload();
                        if (result != FMOD_OK)
                        {
                            FMOD_OS_CriticalSection_Leave(mCrit);
                            goto ENDE;
                        }

                        result = mEventSystem->release();
                        if (result != FMOD_OK)
                        {
                            FMOD_OS_CriticalSection_Leave(mCrit);
                            goto ENDE;
                        }

                        mEventSystem = 0;
                    }
                }
                else if (result != FMOD_OK)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "result == %d\n", result));
                }
            }
        }

        FMOD_OS_CriticalSection_Leave(mCrit);

        FMOD_OS_Time_Sleep(NODE_SLEEP_TIME);
    }

ENDE:
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNetTarget::netThread", "ENDE\n"));

    if (listen_socket)
    {
        #if !(defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY))
        closesocket(listen_socket);
        #endif
    }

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

#ifdef PLATFORM_XENON
    XNetCleanup();
#endif

    mNetThreadExit = 2;

    return FMOD_OK;
}


FMOD_RESULT EventNetTarget::executeCmd(void *rawcmd)
{
    int count;
    FMOD_RESULT result = FMOD_OK;
    EventNetCmdHeader *thiscmd = (EventNetCmdHeader *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    thiscmd->length = FMOD_SWAPENDIAN_DWORD(thiscmd->length);
    thiscmd->flags  = FMOD_SWAPENDIAN_WORD(thiscmd->flags);
    thiscmd->id     = FMOD_SWAPENDIAN_WORD(thiscmd->id);
#endif

    FLOG((FMOD_DEBUG_TYPE_NET, __FILE__, __LINE__, "EventNetTarget::executeCmd", "cmd = %d  len = %d  flg = %x\n", thiscmd->id, thiscmd->length, thiscmd->flags));

    switch (thiscmd->id)
    {
        case CMD_GETREMOTEPOINTER :
            FLOG((FMOD_DEBUG_TYPE_NET, __FILE__, __LINE__, "EventNetTarget::executeCmd", "ok\n"));
            return NetEventSystemI_getRemotePointer(rawcmd);

        case CMD_GETREMOTEVERSION :
            returnRemoteVersion(rawcmd);
            FLOG((FMOD_DEBUG_TYPE_NET, __FILE__, __LINE__, "EventNetTarget::executeCmd", "ok\n"));
            return FMOD_OK;
    }

    for (count = 0; EventNetCmdFunctionTable[count].value != -1; count++)
    {
        if (EventNetCmdFunctionTable[count].value == thiscmd->id)
        {
            result = EventNetCmdFunctionTable[count].function(rawcmd);

            FLOG((FMOD_DEBUG_TYPE_NET, __FILE__, __LINE__, "EventNetTarget::executeCmd", "ok\n"));

            return FMOD_OK;
        }
    }

    FLOG((FMOD_DEBUG_TYPE_NET, __FILE__, __LINE__, "EventNetTarget::executeCmd", "unknown cmd %d\n", thiscmd->id));

    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventNetTarget::returnRemoteVersion(void *rawcmd)
{
    FMOD_RESULT result = FMOD_OK;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int version;
    } cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length  = sizeof(cmdret);
    cmdret.header.flags   = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id      = cmd->header.id;
    cmdret.header.cmdret  = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result         = FMOD_OK;

    cmdret.version = FMOD_EVENT_NET_VERSION;

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.version       = FMOD_SWAPENDIAN_DWORD(FMOD_EVENT_NET_VERSION);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    result = gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
    if (result != FMOD_OK)
    {
        //AJS panic...
    }

    return FMOD_OK;
}


}
