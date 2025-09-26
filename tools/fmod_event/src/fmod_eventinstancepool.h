/*
    fmod_eventinstancepool.h - Event instance pool class
    Copyright (c), Firelight Technologies Pty, Ltd. 2008-2009.
*/

#ifndef __FMOD_EVENTINSTANCEPOOL_H__
#define __FMOD_EVENTINSTANCEPOOL_H__

#ifndef _FMOD_H
#include "fmod.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{
    class EventI;
    class SimpleMemPool;

    class EventInstancePool
    {
        DECLARE_MEMORYTRACKER

        private :

        unsigned int   m_numinstances;
        unsigned int   m_lastinstanceindex;
        EventI       **m_instance;
        SimpleMemPool *m_instance_mempool;

        public :

        EventInstancePool();

        FMOD_RESULT init                 (unsigned int numinstances);
        FMOD_RESULT release              ();
        FMOD_RESULT buildEventInstance   (EventI **dst, SimpleMemPool *mempool);
        FMOD_RESULT getEventInstance     (EventI *srcevent, EventI **dstevent);
        FMOD_RESULT releaseEventInstance (EventI *event, bool waituntilready);
        FMOD_RESULT copyEventInstance    (EventI *srcevent, EventI *dstevent);
        FMOD_RESULT getEventInstanceIndex(EventI *event, int *instance);
        FMOD_RESULT getEventInstancePtr  (unsigned int index, EventI **event);
        FMOD_RESULT getNumInstancesInUse (EventI *event, int *numinstancesinuse);

        unsigned int get_numinstances()      { return m_numinstances; }
        unsigned int get_lastinstanceindex() { return m_lastinstanceindex; }
        EventI     **get_instancearray()     { return m_instance; }
    };
}

#endif
