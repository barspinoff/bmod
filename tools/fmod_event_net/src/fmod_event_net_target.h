/*
    fmod_event_net_target.h - Network target class
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#ifndef __FMOD_EVENT_NET_TARGET_H__
#define __FMOD_EVENT_NET_TARGET_H__

#ifndef __FMOD_EVENT_NETI_H__
#include "fmod_event_neti.h"
#endif
#ifndef __FMOD_EVENT_NET_NODE_H__
#include "fmod_event_net_node.h"
#endif

namespace FMOD
{
    class EventSystemI;

    class EventNetTarget : public EventNetNode
    {
        public :

        EventSystemI *mEventSystem;

        EventNetTarget();

        FMOD_RESULT   init(unsigned int port);
        FMOD_RESULT   release();
        FMOD_RESULT   update();
        FMOD_RESULT   netThread();
        FMOD_RESULT   executeCmd(void *rawcmd);

        FMOD_RESULT   returnRemoteVersion(void *rawcmd);
    };
}

#endif
