/*
    fmod_eventinstancepool.h - Event instance pool class
    Copyright (c), Firelight Technologies Pty, Ltd. 2008-2009.
*/

#ifndef __FMOD_EVENTINSTANCEPOOL_H__
#include "fmod_eventinstancepool.h"
#endif
#ifndef _FMOD_MEMORY_H
#include "fmod_memory.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif
#ifndef __FMOD_EVENTIMPL_SIMPLE_H__
#include "fmod_eventimpl_simple.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif

namespace FMOD
{

EventInstancePool::EventInstancePool()
{
    m_numinstances      = 0;
    m_lastinstanceindex = 0;
    m_instance          = 0;
    m_instance_mempool  = 0;
}


FMOD_RESULT EventInstancePool::init(unsigned int numinstances)
{
    m_numinstances      = numinstances;
    m_lastinstanceindex = m_numinstances;       // So it will wrap to 0 on first get

    int sizeof_instance = 0;
    sizeof_instance += SimpleMemPool_memsize(sizeof(EventI));
    sizeof_instance += SimpleMemPool_memsize(sizeof(EventData_Instance));
    sizeof_instance += SimpleMemPool_memsize(sizeof(EventImplSimple));
    sizeof_instance += SimpleMemPool_memsize(sizeof(EventSound));
    sizeof_instance += SimpleMemPool_memsize(sizeof(EventSound));   // For oneshot sound w/max spawns = 1. max spawns > 1 not really supported yet...

    m_instance_mempool = FMOD_Object_Alloc(SimpleMemPool);
    if (!m_instance_mempool)
    {
        return FMOD_ERR_MEMORY;
    }
    if (!m_instance_mempool->init(SimpleMemPool_memsize(sizeof_instance * m_numinstances)))
    {
        return FMOD_ERR_MEMORY;
    }

    m_instance = (EventI **)FMOD_Memory_Alloc(sizeof(EventI *) * m_numinstances);
    if (!m_instance)
    {
        return FMOD_ERR_MEMORY;
    }

    unsigned int i;
    for (i=0; i < m_numinstances; i++)
    {
        CHECK_RESULT(buildEventInstance(&m_instance[i], m_instance_mempool));
        CHECK_RESULT(m_instance[i]->createDSPNetwork());                           //AJS can't we pool this too!!
    }

    return FMOD_OK;
}


FMOD_RESULT EventInstancePool::release()
{
    if (m_instance)
    {
        unsigned int i;
        for (i=0; i < m_numinstances; i++)
        {
            if (m_instance[i])
            {
                CHECK_RESULT(m_instance[i]->releaseDSPNetwork());
                CHECK_RESULT(m_instance[i]->loggedRelease(0, true, false));
            }
        }

        FMOD_Memory_Free(m_instance);
    }

    if (m_instance_mempool)
    {
        m_instance_mempool->release();
    }

    FMOD_Memory_Free(this);

    return FMOD_OK;
}


FMOD_RESULT EventInstancePool::buildEventInstance(EventI **dst, SimpleMemPool *mempool)
{
    EventI          *dstevent;
    EventImplSimple *dstevent_impl;

    CHECK_RESULT(g_eventsystemi->buildEventI(EVENTDATA_ALL & ~EVENTDATA_PARENT, EVENT_EXFLAGS_TYPE_SIMPLE, mempool, &dstevent));

    dstevent_impl = (EventImplSimple *)dstevent->get_impl();
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    dstevent->set_mempool(mempool);     //AJS do we need to do this?
#endif

    EventSound *dstsound = EventMemPool_new(mempool, EventSound);
    dstsound->init(0);
    dstsound->m_eventi = dstevent;

//AJS    if (dstsound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT)     //AJS create one anyway?
    {
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        CHECK_RESULT(dstsound->createOneshotSounds(mempool));
#else
        CHECK_RESULT(dstsound->createOneshotSounds());
#endif
    }

    dstevent_impl->set_sound(dstsound);

    *dst = dstevent;

    return FMOD_OK;
}


FMOD_RESULT EventInstancePool::getEventInstance(EventI *srcevent, EventI **dstevent)
{
    EventI       *event = 0;
    unsigned int  index = m_lastinstanceindex, i;

    /*
        First try to find an instance that's not in use
    */
    for (i=0; i < m_numinstances; i++)
    {
        index++;
        if (index >= m_numinstances)
        {
            index = 0;
        }

        if ((m_instance[index]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE) == 0)
        {
            /*
                This instance is not in use so we can just take it
            */
            event = m_instance[index];
            break;
        }
    }

    if (!event)
    {
        CHECK_RESULT(srcevent->get_eventgroupi()->stealEventInstance(srcevent, &event, true));
    }

    m_lastinstanceindex = index;

    *dstevent = event;

    return FMOD_OK;
}


FMOD_RESULT EventInstancePool::releaseEventInstance(EventI *event, bool waituntilready)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (!m_instance)
    {
        return FMOD_ERR_UNINITIALIZED;
    }

    if (event->isParent())
    {
        /*
            Release all instances that have this event as the parent
        */
        for (unsigned int i=0; i < m_numinstances; i++)
        {
            EventI *e = m_instance[i];

            if (e->get_original() == event)
            {
                CHECK_RESULT(releaseEventInstance(e, waituntilready));
            }
        }
    }
    else
    {
        /*
            Release just this instance
        */
        if (event->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE)
        {
            /*
                Stop this instance, flag it as not "in use" and bump its refcnt so users of it will get invalid handle
            */
            CHECK_RESULT(event->stop(true));
            CHECK_RESULT(event->releaseStreams(waituntilready));
            event->incRefcnt(true);

            //AJS null the mSound ptr?

            event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_INSTANCEINUSE);
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventInstancePool::copyEventInstance(EventI *srcevent, EventI *dstevent)
{
    /*
        Copy all the properties from source (infoonly) instance to the dest instance. This is what makes
        this arbitrary instance from the pool an instance of THIS specific infoonly event
    */
    CHECK_RESULT(srcevent->copyProperties(dstevent));

    /*
        Flag this instance as pooled and "in use"
    */
    dstevent->set_exflags(dstevent->get_exflags() | EVENT_EXFLAGS_POOLEDINSTANCE);
    dstevent->set_exflags(dstevent->get_exflags() | EVENT_EXFLAGS_INSTANCEINUSE);

    return FMOD_OK;
}


FMOD_RESULT EventInstancePool::getEventInstanceIndex(EventI *event, int *instance)
{
    if (!instance || !event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (!m_instance)
    {
        return FMOD_ERR_UNINITIALIZED;
    }

    *instance = 0;

    int i;
    for (i=0; i < (int)m_numinstances; i++)
    {
        if (m_instance[i] == event)
        {
            *instance = i;
            return FMOD_OK;
        }
    }

    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventInstancePool::getEventInstancePtr(unsigned int index, EventI **event)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (!m_instance)
    {
        return FMOD_ERR_UNINITIALIZED;
    }

    *event = m_instance[index];

    return FMOD_OK;
}


FMOD_RESULT EventInstancePool::getNumInstancesInUse(EventI *event, int *numinstancesinuse)
{
    if (!event || !numinstancesinuse)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (!m_instance)
    {
        return FMOD_ERR_UNINITIALIZED;
    }

    EventI *parentevent = event->get_original() ? event->get_original() : event;
    int i, n = 0;

    for (i=0; i < (int)m_numinstances; i++)
    {
        if ((m_instance[i]->get_original() == parentevent) && (m_instance[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
        {
            n++;
        }
    }

    *numinstancesinuse = n;

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventInstancePool::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, sizeof(*this));

    //AJS incomplete...

    return FMOD_OK;
}

#endif

}
