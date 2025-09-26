/*
    fmod_eventqueue.h - Event queue class
    Copyright (c), Firelight Technologies Pty, Ltd. 2010-2011.
*/

#ifndef __FMOD_EVENTQUEUE_H__
#include "fmod_eventqueue.h"
#endif
#ifndef _FMOD_MEMORY_H
#include "fmod_memory.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef __FMOD_EVENTCATEGORYI_H__
#include "fmod_eventcategoryi.h"
#endif
#ifndef _FMOD_AUTOCLEANUP_H
#include "fmod_autocleanup.h"
#endif

namespace FMOD
{

DuckingCategory::DuckingCategory()
{
    m_category        = 0;
    m_ducked_volume   = 0.0f;
    m_unducked_volume = 1.0f;
    m_duck_time       = 0;
    m_unduck_time     = 0;
    m_timer           = 0;
    m_flags           = 0;

    setState(Unducked);
}

FMOD_RESULT DuckingCategory::init(EventCategoryI *category, float ducked_volume, float unducked_volume, unsigned int duck_time, unsigned int unduck_time)
{
    m_category        = category;
    m_ducked_volume   = ducked_volume;
    m_unducked_volume = unducked_volume;
    m_duck_time       = duck_time;
    m_unduck_time     = unduck_time;
    m_timer           = 0;
    m_flags           = 0;

    setState(Unducked);

    if (m_ducked_volume >= m_unducked_volume)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return FMOD_OK;
}

FMOD_RESULT DuckingCategory::release()
{
    removeNode();

    FMOD_Memory_Free(this);

    return FMOD_OK;
}

DuckingCategory::State DuckingCategory::state() const
{
    return (State)(m_flags & MASK_STATE);
}

void DuckingCategory::setState(DuckingCategory::State state)
{
    m_flags &= ~MASK_STATE;
    m_flags |= (state & MASK_STATE);
}

FMOD_RESULT DuckingCategory::update(unsigned int elapsed)
{
    if (m_timer)
    {
        if (m_timer <= elapsed)
        {
            /*
                Timer elapsed - set to the target volume
            */
            float v = (state() == Ducking) ? m_ducked_volume : m_unducked_volume;
            CHECK_RESULT(m_category->setVolume(v));

            m_timer  = 0;
            setState((state() == Ducking) ? Ducked : Unducked);
        }
        else
        {
            /*
                Calc and set new intermediate volume
            */
            m_timer -= elapsed;

            float t, v;

            if (state() == Ducking)
            {
                t = 1.0f - ((float)m_timer / (float)m_duck_time);
                v = (float)m_ducked_volume + ((1.0f - t) * (m_unducked_volume - m_ducked_volume));
                CHECK_RESULT(m_category->setVolume(v));
            }
            else if (state() == Unducking)
            {
                t = 1.0f - ((float)m_timer / (float)m_unduck_time);
                v = (float)m_ducked_volume + (t * (m_unducked_volume - m_ducked_volume));
                CHECK_RESULT(m_category->setVolume(v));
            }
        }
    }

    return FMOD_OK;
}

FMOD_RESULT DuckingCategory::startDucking()
{
    if (state() == Ducking || state() == Ducked)
    {
        return FMOD_OK;
    }

    /*
        Set duck timer - handle the case where we were halfway through unducking then decided to duck again
    */
    if (m_duck_time)
    {
        float t = (state() == Unducking) ? (1.0f - ((float)m_timer / (float)m_unduck_time)) : 1.0f;
        m_timer = (unsigned int)((float)m_duck_time * t);
    }
    else
    {
        /*
            Duck time = 0. Set timer to 1 to force update
        */
        m_timer = 1;
    }

    setState(Ducking);

    return FMOD_OK;
}

FMOD_RESULT DuckingCategory::stopDucking()
{
    if (state() == Unducking || state() == Unducked)
    {
        return FMOD_OK;
    }

    /*
        Set duck timer - handle the case where we were halfway through ducking then decided to unduck again
    */
    if (m_unduck_time)
    {
        float t = (state() == Ducking) ? (1.0f - ((float)m_timer / (float)m_duck_time)) : 1.0f;
        m_timer = (unsigned int)((float)m_unduck_time * t);
    }
    else
    {
        /*
            Duck time = 0. Set timer to 1 to force update
        */
        m_timer = 1;
    }

    setState(Unducking);

    return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT DuckingCategory::getMemoryUsedImpl(MemoryTracker *tracker)
{
//    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, sizeof(*this));

    //AJS incomplete...

    return FMOD_OK;
}

#endif


EventQueueEntryI::EventQueueEntryI()
{
    m_userdata      = 0;
    m_infoonlyevent = 0;
    m_realevent     = 0;
    m_flags         = 0;
    m_priority      = EVENTQUEUEENTRY_PRIORITY_DEFAULT;
    m_expirytime    = 0xffffffff;
    m_delaytime     = 0;
}

FMOD_RESULT EventQueueEntryI::init(Event *infoonlyevent)
{
    if (!infoonlyevent)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    m_infoonlyevent = infoonlyevent;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::release()
{
    removeNode();

    FMOD_Memory_Free(this);

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getInfoOnlyEvent(Event **infoonlyevent)
{
    if (!infoonlyevent)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *infoonlyevent = m_infoonlyevent;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getRealEvent(Event **realevent)
{
    if (!realevent)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *realevent = m_realevent;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::setRealEvent(Event *realevent)
{
    if (!realevent)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    m_realevent = realevent;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::setPriority(unsigned char priority)
{
    m_priority = priority;
    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getPriority(unsigned char *priority)
{
    if (!priority)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *priority = m_priority;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::setExpiryTime(unsigned int expirytime)
{
    m_expirytime = expirytime;
    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getExpiryTime(unsigned int *expirytime)
{
    if (!expirytime)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *expirytime = m_expirytime;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::setDelayTime(unsigned int delay)
{
    m_delaytime = delay;
    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getDelayTime(unsigned int *delay)
{
    if (!delay)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *delay = m_delaytime;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::setInterrupt(bool interrupt)
{
    if (interrupt)
    {
        m_flags |= EVENTQUEUEENTRY_FLAGS_INTERRUPT;
    }
    else
    {
        m_flags &= ~EVENTQUEUEENTRY_FLAGS_INTERRUPT;
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getInterrupt(bool *interrupt)
{
    if (!interrupt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *interrupt = (m_flags & EVENTQUEUEENTRY_FLAGS_INTERRUPT) ? true : false;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::setCrossfadeTime(int crossfade)
{
    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getCrossfadeTime(int *crossfade)
{
    if (!crossfade)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *crossfade = 0;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::setUserData(void *userdata)
{
    m_userdata = userdata;
    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *userdata = m_userdata;

    return FMOD_OK;
}

FMOD_RESULT EventQueueEntryI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
#endif
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventQueueEntryI::getMemoryUsedImpl(MemoryTracker *tracker)
{
//    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, sizeof(*this));

    //AJS incomplete...

    return FMOD_OK;
}

#endif


//==========================================================================


EventQueueI::EventQueueI()
{
    m_userdata         = 0;
    m_callback         = 0;
    m_callbackuserdata = 0;
    m_flags            = 0;
}

FMOD_RESULT EventQueueI::init()
{
    return FMOD_OK;
}

FMOD_RESULT EventQueueI::release()
{
    LinkedListNode *node, *next;

    CHECK_RESULT(clear(true));

    for (node = m_duckingcategory_include.getNext(); node != &m_duckingcategory_include; node = next)
    {
        next = node->getNext();
        CHECK_RESULT(((DuckingCategory *)node)->release());
    }

    removeNode();

    FMOD_Memory_Free(this);

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::update(unsigned int elapsed)
{
    FMOD_RESULT       result;
    FMOD_EVENT_STATE  state;
    EventQueueEntryI *entryi;
    LinkedListNode   *node, *next;

    /*
        Update ducking categories
    */
    for (node = m_duckingcategory_include.getNext(); node != &m_duckingcategory_include; node = node->getNext())
    {
        DuckingCategory *dc = (DuckingCategory *)node;
        CHECK_RESULT(dc->update(elapsed));
    }

    /*
        If queue is paused, return immediately.
    */
    if (m_flags & EVENTQUEUE_FLAGS_PAUSED)
    {
        return FMOD_OK;
    }

    /*
        If entry list is empty, return immediately.
    */
    if (m_entryhead.isEmpty())
    {
        return FMOD_OK;
    }

    /*
        Update the expiry time on entries wih expiry time. Remove entries that have expired.
    */
    for (node = m_entryhead.getNext(); node != &m_entryhead; node = next)
    {
        next   = node->getNext();
        entryi = (EventQueueEntryI *)node;

        if ((!(entryi->getFlags() & EVENTQUEUEENTRY_FLAGS_STARTED)) && (entryi->getExpiryTime() != 0xffffffff))
        {
            if (entryi->getExpiryTime() <= elapsed)
            {
                /*
                    Entry has expired. Remove it from the queue
                */
                result = callCallback(FMOD_EVENTQUEUE_CALLBACKTYPE_EXPIRED, entryi);
                if (result != FMOD_OK)
                {
                    // Do we care? What could this mean? Allow them to cancel the expiry?
                }

                CHECK_RESULT(remove(entryi));
                /*
                    Note: entryi has now been released and is therefore invalid
                */
            }
            else
            {
                /*
                    Update the expiry time for this entry
                */
                CHECK_RESULT(entryi->setExpiryTime(entryi->getExpiryTime() - elapsed));
            }
        }
    }


    /*
        Get the first entry in the list.
    */
    CHECK_RESULT(getFirstEntry(&entryi));
    if (!entryi)
    {
        return FMOD_OK;
    }

    /*
        If it hasn't been started and it hasn't been flagged to stop, try to start it
    */
    if (!(entryi->getFlags() & EVENTQUEUEENTRY_FLAGS_STARTED) && !(entryi->getFlags() & EVENTQUEUEENTRY_FLAGS_STOP_PENDING))
    {
        /*
            Dec delay time here (if it's non-zero) and return if we're still delaying
        */
        if (entryi->getDelayTime())
        {
            if (entryi->getDelayTime() <= elapsed)
            {
                /*
                    Delay has run out, drop through to actually start this event
                */
                CHECK_RESULT(entryi->setDelayTime(0));
            }
            else
            {
                /*
                    Update delay time and return
                */
                CHECK_RESULT(entryi->setDelayTime(entryi->getDelayTime() - elapsed));
                return FMOD_OK;
            }
        }

        /*
            If it hasn't been started yet, start it.
        */
        result = callCallback(FMOD_EVENTQUEUE_CALLBACKTYPE_PREPARE, entryi);
        if (result != FMOD_OK)
        {
            // Did they cancel it or something?
            return result;
        }

        /*
            Get a real event instance
        */
        Event      *infoonlyevent;
        EventI     *infoonlyeventi;
        Event      *realevent;
        EventGroup *group;
        int         index;

        CHECK_RESULT(entryi->getInfoOnlyEvent(&infoonlyevent));
        CHECK_RESULT(infoonlyevent->getParentGroup(&group));
        CHECK_RESULT(infoonlyevent->getInfo(&index, 0, 0));
        CHECK_RESULT(group->getEventByIndex(index, FMOD_EVENT_DEFAULT, &realevent));
        // So this could fail in many ways...
        CHECK_RESULT(EventI::validate(infoonlyevent, &infoonlyeventi));
        CHECK_RESULT(realevent->setCallback(infoonlyeventi->get_eventcallback(), infoonlyeventi->get_eventcallbackdata()));
        CHECK_RESULT(entryi->setRealEvent(realevent));

        result = callCallback(FMOD_EVENTQUEUE_CALLBACKTYPE_ABOUTTOPLAY, entryi);
        if (result != FMOD_OK)
        {
            // Did they cancel it or something?
            return result;
        }

        /*
            Set expiry time to maximum when entry is started
        */
        entryi->setExpiryTime(0xffffffff);
        entryi->setFlags(entryi->getFlags() | EVENTQUEUEENTRY_FLAGS_STARTED);

        CHECK_RESULT(startDucking());
        CHECK_RESULT(realevent->start());
    }
    else
    {
        /*
            If it has been started already, see if it's still playing.
        */
        Event *realevent;
        CHECK_RESULT(entryi->getRealEvent(&realevent));

        if (entryi->getFlags() & EVENTQUEUEENTRY_FLAGS_STOP_PENDING)
        {
            result = realevent->stop();
            // Intentionally ignore result
        }
        else
        {
            result = realevent->getState(&state);
            if (result == FMOD_OK)
            {
                /*
                    If this entry's event is still playing, return immediately.
                */
                if (state & FMOD_EVENT_STATE_PLAYING)
                {
                    return FMOD_OK;
                }
                // else it's not playing any more which means the event is finished so drop through...
            }
        }

        /*
            The event is either finished, the handle has gone invalid or it's broken in some other way.
            Whatever the case, finish and remove this entry.
        */
        result = callCallback(FMOD_EVENTQUEUE_CALLBACKTYPE_FINISHED, entryi);
        if (result != FMOD_OK)
        {
            // dunno what this means...
            return result;
        }

        CHECK_RESULT(remove(entryi));

        // We could start the next one immediately...?

        CHECK_RESULT(stopDucking());
    }

    /*
        Update volume on ducking categories (without advancing timer)
    */
    for (node = m_duckingcategory_include.getNext(); node != &m_duckingcategory_include; node = node->getNext())
    {
        DuckingCategory *dc = (DuckingCategory *)node;
        CHECK_RESULT(dc->update(0));    // Pass 0 elapsed here - just want to force a volume update
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::callCallback(FMOD_EVENTQUEUE_CALLBACKTYPE type, EventQueueEntryI *entryi)
{
    FMOD_RESULT result = FMOD_OK;

    if (m_callback)
    {
        result = m_callback(type, (FMOD_EVENTQUEUE *)this, (FMOD_EVENTQUEUEENTRY *)entryi, (void *)m_callbackuserdata);
    }

    return result;
}

FMOD_RESULT EventQueueI::getFirstEntry(EventQueueEntryI **entryi)
{
    if (!entryi)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *entryi = 0;

    if (!m_entryhead.isEmpty())
    {
        *entryi = (EventQueueEntryI *)m_entryhead.getNext();
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::startDucking()
{
    for (LinkedListNode *node = m_duckingcategory_include.getNext(); node != &m_duckingcategory_include; node = node->getNext())
    {
        DuckingCategory *dc = (DuckingCategory *)node;
        CHECK_RESULT(dc->startDucking());
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::stopDucking()
{
    for (LinkedListNode *node = m_duckingcategory_include.getNext(); node != &m_duckingcategory_include; node = node->getNext())
    {
        DuckingCategory *dc = (DuckingCategory *)node;
        CHECK_RESULT(dc->stopDucking());
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::add(EventQueueEntry *entry, bool allow_duplicates)
{
    EventQueueEntryI *entryi = (EventQueueEntryI *)entry;

    if (!allow_duplicates)
    {
        /*
            See if this INFOONLY event is already on the list in an entry. Don't add it if it is
        */
        for (LinkedListNode *node = m_entryhead.getNext(); node != &m_entryhead; node = node->getNext())
        {
            FMOD::Event *infoonlyevent_to_add, *infoonlyevent_on_list;

            CHECK_RESULT(entryi->getInfoOnlyEvent(&infoonlyevent_to_add));
            CHECK_RESULT(((EventQueueEntryI *)node)->getInfoOnlyEvent(&infoonlyevent_on_list));

            if (infoonlyevent_to_add == infoonlyevent_on_list)
            {
                return FMOD_OK;
            }
        }
    }

    if (entryi->getFlags() & EVENTQUEUEENTRY_FLAGS_INTERRUPT)
    {
        /*
            If this is an interrupt, override the user-set priority so it's highest priority.
            We do this so the queue remains sorted by priority correctly.
        */
        CHECK_RESULT(entryi->setPriority(EVENTQUEUEENTRY_PRIORITY_MAX));

        if (m_entryhead.isEmpty())
        {
            /*
                Queue is empty, just add to end of queue as normal. Nothing to interrupt.
            */
            entryi->addBefore(&m_entryhead);
        }
        else
        {
            /*
                Add this entry just after the first entry, and then signal the first entry to stop.
            */
            EventQueueEntryI *firstentry;
            CHECK_RESULT(getFirstEntry(&firstentry));
            entryi->addAfter(firstentry);
            firstentry->setFlags(firstentry->getFlags() | EVENTQUEUEENTRY_FLAGS_STOP_PENDING);
        }
    }
    else
    {
        bool inserted = false;

        for (LinkedListNode *node = m_entryhead.getNext(); node != &m_entryhead; node = node->getNext())
        {
            EventQueueEntryI *e = (EventQueueEntryI *)node;

            if ((e->getPriority() < entryi->getPriority()) && (!(e->getFlags() & EVENTQUEUEENTRY_FLAGS_STARTED)))
            {
                entryi->addBefore(node);
                inserted = true;
                break;
            }
        }

        if (!inserted)
        {
            entryi->addBefore(&m_entryhead);
        }
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::remove(EventQueueEntry *entry)
{
    EventQueueEntryI *entryi = (EventQueueEntryI *)entry;

    if (!entryi)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    CHECK_RESULT(entryi->release());

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::removeHead()
{
    if (!m_entryhead.isEmpty())
    {
        CHECK_RESULT(remove((EventQueueEntryI *)m_entryhead.getNext()));
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::clear(bool stopallevents)
{
    LinkedListNode *node, *next;

    for (node = m_entryhead.getNext(); node != &m_entryhead; node = next)
    {
        next = node->getNext();

        if (stopallevents)
        {
            EventQueueEntryI *entryi = (EventQueueEntryI *)node;
            FMOD::Event *realevent;

            FMOD_RESULT result = entryi->getRealEvent(&realevent);
            if (result == FMOD_OK)
            {
                result = realevent->stop(true);
                // Intentionally ignore result
            }
        }

        CHECK_RESULT(remove((EventQueueEntryI *)node));
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::findFirstEntry(EventQueueEntry **entry)
{
    if (!entry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    EventQueueEntryI *entryi;
    CHECK_RESULT(getFirstEntry(&entryi));

    *entry = entryi;

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::findNextEntry(EventQueueEntry **entry)
{
    if (!entry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    if (!(*entry))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    EventQueueEntryI *entryi = (EventQueueEntryI *)(*entry);
    entryi = (EventQueueEntryI *)entryi->getNext();
    if (entryi == &m_entryhead)
    {
        *entry = 0;
    }
    else
    {
        *entry = entryi;
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::setPaused(bool paused)
{
    /*
        If there's no change of state then return immediately.
    */
    bool current_pause_state = ((m_flags & EVENTQUEUE_FLAGS_PAUSED) != 0);
    if (current_pause_state == paused)
    {
        return FMOD_OK;
    }

    if (paused)
    {
        m_flags |= EVENTQUEUE_FLAGS_PAUSED;
    }
    else
    {
        m_flags &= ~EVENTQUEUE_FLAGS_PAUSED;
    }

    /*
        Get the first entry in the list.
    */
    EventQueueEntryI *entryi;
    CHECK_RESULT(getFirstEntry(&entryi));
    if (!entryi)
    {
        return FMOD_OK;
    }

    /*
        If the event has been started.
    */
    if (entryi->getFlags() & EVENTQUEUEENTRY_FLAGS_STARTED)
    {
        Event *realevent;

        CHECK_RESULT(entryi->getRealEvent(&realevent));

        /*
            Set the correct paused state.
        */
        FMOD_RESULT result = realevent->setPaused(paused);
        if (result == FMOD_ERR_INVALID_HANDLE)
        {
            CHECK_RESULT(removeHead());
            return FMOD_OK;
        }
    }

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::getPaused(bool *paused)
{
    if (!paused)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *paused = ((m_flags & EVENTQUEUE_FLAGS_PAUSED) != 0);

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::includeDuckingCategory(EventCategory *category, float ducked_volume, float unducked_volume, unsigned int duck_time, unsigned int unduck_time)
{
    DuckingCategory *duckingcategory = FMOD_Object_Alloc(DuckingCategory);
    if (!duckingcategory)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<DuckingCategory> duckingcategory_cleanup(duckingcategory);

    CHECK_RESULT(duckingcategory->init((EventCategoryI *)category, ducked_volume, unducked_volume, duck_time, unduck_time));
    duckingcategory->addBefore(m_duckingcategory_include.getNext());

    duckingcategory_cleanup.releasePtr();

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::excludeDuckingCategory(EventCategory *category)
{
    return FMOD_OK;
}

FMOD_RESULT EventQueueI::setCallback(FMOD_EVENTQUEUE_CALLBACK callback, void *userdata)
{
    m_callback         = callback;
    m_callbackuserdata = userdata;

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::setUserData(void *userdata)
{
    m_userdata = userdata;
    return FMOD_OK;
}

FMOD_RESULT EventQueueI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *userdata = m_userdata;

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::dump()
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventQueueI::dump", "queue %p\n", this));

    for (LinkedListNode *node = m_entryhead.getNext(); node != &m_entryhead; node = node->getNext())
    {
        EventQueueEntryI *entryi = (EventQueueEntryI *)node;
        void *userdata;

        CHECK_RESULT(entryi->getUserData(&userdata));
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventQueueI::dump", "entry %p  ud=%p pri=%d\n", entryi, userdata, entryi->getPriority()));
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventQueueI::dump", ".\n"));

    return FMOD_OK;
}

FMOD_RESULT EventQueueI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
#endif
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventQueueI::getMemoryUsedImpl(MemoryTracker *tracker)
{
//    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, sizeof(*this));

    //AJS incomplete...

    return FMOD_OK;
}

#endif

}
