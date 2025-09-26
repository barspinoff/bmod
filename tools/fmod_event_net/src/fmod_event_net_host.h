/*
    fmod_event_net_host.h - Network host class
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#ifndef __FMOD_EVENT_NET_HOST_H__
#define __FMOD_EVENT_NET_HOST_H__

#ifndef __FMOD_EVENT_NETI_H__
#include "fmod_event_neti.h"
#endif
#ifndef __FMOD_EVENT_NET_NODE_H__
#include "fmod_event_net_node.h"
#endif

namespace FMOD
{
    class EventNetHost : public EventNetNode
    {
        public :

        NetEventSystemI *mNetEventSystem;
        char             mAddr[64];
        int              mRemoteVersion;

        EventNetHost();

        FMOD_RESULT init(const char *url);
        FMOD_RESULT release();
        FMOD_RESULT update();
        FMOD_RESULT sendCommand(void *cmd, int length);
        FMOD_RESULT netThread();
        FMOD_RESULT executeCmd(void *rawcmd);

        FMOD_RESULT parseURL(char *url, char *addr, unsigned int *port);
        FMOD_RESULT getRemoteVersion(int *version);
    };
}

#endif
