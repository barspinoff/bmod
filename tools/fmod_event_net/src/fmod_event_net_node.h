/*
    fmod_event_net_node.h - Network node base class
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#ifndef __FMOD_EVENT_NET_NODE_H__
#define __FMOD_EVENT_NET_NODE_H__

#ifndef __FMOD_EVENT_NET_HOST_H__
#include "fmod_event_net.h"
#endif
#ifndef __FMOD_EVENT_NET_CMD_H__
#include "fmod_event_net_cmd.h"
#endif

#ifdef _XENON
  #include <xtl.h>
#elif defined(PLATFORM_DURANGO)
  #include <winsock2.h>
#elif defined(PLATFORM_ORBIS)
  #include <net.h>
#elif defined(WIN32)
  #ifndef _WINDOWS_
    #include <windows.h>
  #endif
#endif

#include "fmod_os_misc.h"

#ifdef SN_TARGET_PS3
  #include <stdlib.h>
  #include <string.h>
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <netex/net.h>
  #include <netex/errno.h>
  #include <sys/select.h>
  #include <sys/socket.h>
  #include <sys/time.h>

  typedef unsigned int      DWORD;
  typedef int               SOCKET;

  #define                   WINAPI
  #define                   INVALID_SOCKET -1
  #define                   SOCKET_ERROR   -1

  #define                   closesocket(_ARG1)                            socketclose(_ARG1)
  #define                   select(_ARG1 , _ARG2 , _ARG3 , _ARG4 , _ARG5) socketselect(_ARG1 , _ARG2 , _ARG3 , _ARG4 , _ARG5)
  #define                   WSAGetLastError()                             sys_net_errno

#endif

#if defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_ORBIS)
  #include <arpa/inet.h>
  #include <sys/select.h>
  #include <sys/socket.h>
  #include <stdlib.h>
  #include <string.h>

  typedef unsigned int       DWORD;
  typedef int                SOCKET;

  #define                   WINAPI
  #define                   INVALID_SOCKET -1
  #define                   SOCKET_ERROR   -1

  #define                   WSAGetLastError()                            0 

  #if defined(PLATFORM_ORBIS)
    #define                 closesocket(_ARG1)                            sceNetSocketClose(_ARG1)
    #define                 sockaddr_in                                   SceNetSockaddrIn
  #endif
#endif

const int NODE_SLEEP_TIME = 10;


namespace FMOD
{
    class NetCmdQueue;

    class EventNetNode
    {
        public :

        NetCmdQueue              *mReadQueue;
        NetCmdQueue              *mWriteQueue;
        FMOD_OS_CRITICALSECTION  *mCrit;
        void                     *mNetThreadHandle;
        int                       mNetThreadExit;
        SOCKET                    mSocket;
        short                     mPort;
        unsigned int              mLastTime;
        unsigned int              mElapsedTime;
        unsigned int              mBytesRead;
        unsigned int              mBytesWritten;
        unsigned int              mReadBPS;
        unsigned int              mWriteBPS;


        EventNetNode();

        FMOD_RESULT       init(unsigned int port);
        FMOD_RESULT       release();
        FMOD_RESULT       update();
        FMOD_RESULT       readData();
        FMOD_RESULT       writeData();
        FMOD_RESULT       sendCommand(void *cmd, int length);

        virtual FMOD_RESULT netThread() = 0;
        virtual FMOD_RESULT executeCmd(void *rawcmd) = 0;

        unsigned int getReadBPS()  { return mReadBPS; }
        unsigned int getWriteBPS() { return mWriteBPS; }
    };
}


THREAD_RETURNTYPE EventNetThreadWrapper(void *param);


#endif
