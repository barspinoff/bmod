/*
    fmod_eventgroupi.cpp - Implementation of data-driven event group classe
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2006.
*/

#ifndef _FMOD_AUTOCLEANUP_H
#include "fmod_autocleanup.h"
#endif
#ifndef _FMOD_EVENTGROUPI_H
#include "fmod_eventgroupi.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTCATEGORYI_H__
#include "fmod_eventcategoryi.h"
#endif
#ifndef __FMOD_SOUNDBANK_H__
#include "fmod_soundbank.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef __FMOD_EVENTUSERPROPERTY_H__
#include "fmod_eventuserproperty.h"
#endif
#ifndef __FMOD_EVENTLAYER_H__
#include "fmod_eventlayer.h"
#endif
#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
#endif
#ifndef __FMOD_EVENTENVELOPE_H__
#include "fmod_eventenvelope.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif
#ifndef __FMOD_EVENTINSTANCEPOOL_H__
#include "fmod_eventinstancepool.h"
#endif

#include <string.h>

namespace FMOD
{

const int FMOD_EVENTGROUP_MAXBANKREFS = 256;

EventGroupI::EventGroupI()
{
    init();
}


FMOD_RESULT EventGroupI::init()
{
    m_name             = 0;
    m_index            = 0;
    m_flags            = 0;
    m_playcount        = 0;
    m_loading          = 0;
    m_asyncresult      = FMOD_OK;
    m_eventgrouphead   = 0;
    m_parentgroup      = 0;
    m_project          = 0;
    m_eventgroupmemory = 0;
    m_numeventgroups   = 0;
    m_userdata         = 0;
    m_numsoundbanks    = 0;
    m_soundbank        = 0;
    m_bankentry_array  = 0;

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::init(EventGroupI *that)
{
    if (that->m_name)
    {
        m_name = EventSystem_strdup(that->m_name);
        if (!m_name)
        {
            return FMOD_ERR_MEMORY;
        }
    }
    else
    {
        m_name = 0;
    }       
    m_index            = 0;
    m_flags            = that->m_flags;
    m_playcount        = 0;
    m_loading          = 0;
    m_asyncresult      = FMOD_OK;
    m_eventgrouphead   = 0;
    m_parentgroup      = that->m_parentgroup;
    m_project          = 0;
    m_eventgroupmemory = 0;
    m_numeventgroups   = 0;
    m_userdata         = 0;
    m_numsoundbanks    = 0;
    m_soundbank        = 0;
    m_bankentry_array  = 0;

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::getEventPtr(const char *name, EventI **e, EventGroupI **g)
{
    EventGroupI *group     = this;
    char        *p         = (char *)name;
    char        *groupname = p;

    if (e)
    {
        *e = 0;
    }
    if (g)
    {
        *g = 0;
    }

    do
    {
        for (; *p && (*p != '/'); p++) ;

        if ((*p == '/') && group->m_eventgrouphead)
        {
            bool found = false;

            for (LinkedListNode *node = group->m_eventgrouphead->getNext(); node != group->m_eventgrouphead; node = node->getNext())
            {
                if (((EventGroupI *)node)->m_name && !FMOD_strnicmp(((EventGroupI *)node)->m_name, groupname, (int)(p - groupname)))
                {
                    if (((EventGroupI *)node)->m_name[p - groupname] == 0)
                    {
                        group = (EventGroupI *)node;
                        found = true;
                        break;
                    }
                }
            }

            if (!found)
            {
                return FMOD_ERR_EVENT_NOTFOUND;
            }

            groupname = p + 1;
        }

    } while (*p++ == '/') ;

    for (LinkedListNode *node = group->m_eventhead.getNext(); node != &group->m_eventhead; node = node->getNext())
    {
        if (((EventI *)node)->get_name() && !FMOD_stricmp(((EventI *)node)->get_name(), groupname))
        {
            if (e)
            {
                *e = (EventI *)node;
            }
            if (g)
            {
                *g = group;
            }

            return FMOD_OK;
        }
    }

    return FMOD_ERR_EVENT_NOTFOUND;
}


EventGroupI *EventGroupI::getGroupPtr(const char *name)
{
    if (!name || !m_eventgrouphead)
    {
        return 0;
    }

    char *p = (char *)name;
    for (; *p && (*p != '/'); p++) ;

    for (LinkedListNode *node = m_eventgrouphead->getNext(); node != m_eventgrouphead; node = node->getNext())
    {
        if (((EventGroupI *)node)->m_name && !FMOD_strnicmp(((EventGroupI *)node)->m_name, name, (int)(p - name)))
        {
            if (((EventGroupI *)node)->m_name[p - name] == 0)
            {
                if (*p)
                {
                    return ((EventGroupI *)node)->getGroupPtr(p + 1);
                }
                else
                {
                    return (EventGroupI *)node;
                }
            }
        }
    }

    return 0;
}


FMOD_RESULT EventGroupI::addEvent(EventI *event)
{
    event->addBefore(&m_eventhead);

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::addGroup(EventGroupI *group)
{
    if (!m_eventgrouphead)
    {
        m_eventgrouphead = EventSystem_Object_Calloc(EventGroupI);
        if (!m_eventgrouphead)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::addGroup", "m_eventgrouphead\n"));
            return FMOD_ERR_MEMORY;
        }
    }

    group->addBefore(m_eventgrouphead);
    group->m_index = m_eventgrouphead->count() - 1;

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::buildSoundBankList()
{
    FMOD_RESULT  result;
    SoundBank   *banklist[FMOD_EVENTGROUP_MAXBANKREFS];
    int          i, j, numbanks = 0;
    LinkedListNode *event_node;

    if (m_soundbank)
    {
        EventSystem_Memory_Free(m_soundbank);
        m_soundbank = 0;
    }

    FMOD_memset(banklist, 0, FMOD_EVENTGROUP_MAXBANKREFS * sizeof(SoundBank *));

    for (event_node = m_eventhead.getNext(); event_node != &m_eventhead; event_node = event_node->getNext())
    {
        EventI *event = (EventI *)event_node;

        result = event->buildSoundBankList();
        if (result != FMOD_OK)
        {
            return result;
        }

        for (i=0; i < event->get_numsoundbanks(); i++)
        {
            bool found = false;

            for (j=0; j < FMOD_EVENTGROUP_MAXBANKREFS; j++)
            {
                if (banklist[j] == event->get_soundbank()[i])
                {
                    /*
                        Already in the list
                    */
                    found = true;
                    break;
                }
                else if (banklist[j] == 0)
                {
                    /*
                        Add it to the list
                    */
                    banklist[j] = event->get_soundbank()[i];
                    numbanks++;
                    found = true;
                    break;
                }
            }

            if (!found)
            {
                return FMOD_ERR_MEMORY;
            }
        }
    }

    m_numsoundbanks = numbanks;
    m_soundbank = 0;
    m_bankentry_array = 0;
    
    if (numbanks)
    {
        m_soundbank = (SoundBank **)EventSystem_Memory_Calloc(numbanks * sizeof(SoundBank *));
        if (!m_soundbank)
        {
            return FMOD_ERR_MEMORY;
        }
        FMOD_memcpy(m_soundbank, banklist, numbanks * sizeof(SoundBank *));

        /*
            Build eventgroup bank entry array
        */
        m_bankentry_array = (int **)EventSystem_Memory_Calloc(m_numsoundbanks * sizeof(int *));
        if (!m_bankentry_array)
        {
            return FMOD_ERR_MEMORY;
        }

        int groupbankindex, eventbankindex;
        for (groupbankindex=0; groupbankindex < m_numsoundbanks; groupbankindex++)
        {
            int numgroupbankentry = 0;

            FMOD_memset(g_eventsystemi->m_grouptempbuffer, -1, g_eventsystemi->m_grouptempbuffersize * sizeof(int));

            for (event_node = m_eventhead.getNext(); event_node != &m_eventhead; event_node = event_node->getNext())
            {
                EventI *event = (EventI *)event_node;

                for (eventbankindex=0; eventbankindex < event->get_numsoundbanks(); eventbankindex++)
                {
                    if (event->get_soundbank()[eventbankindex] == m_soundbank[groupbankindex])
                    {
                        /*
                            Find the event bankentry array
                        */
                        int *eventbankentryarray = event->get_bankentry_array()[eventbankindex];
                        int *groupbankentryarray = g_eventsystemi->m_grouptempbuffer;

                        /*
                            And now we merge it into the group bankentry array
                        */
                        for (i=0; eventbankentryarray[i] != -1; i++)
                        {
                            int indextomerge = eventbankentryarray[i];

                            for (j=0; (groupbankentryarray[j] != indextomerge) && (groupbankentryarray[j] != -1) && (j < g_eventsystemi->m_grouptempbuffersize); j++) ;
                            if (j >= g_eventsystemi->m_grouptempbuffersize)
                            {
                                return FMOD_ERR_EVENT_INTERNAL;
                            }
                            else if (groupbankentryarray[j] == -1)
                            {
                                groupbankentryarray[j] = indextomerge;
                                numgroupbankentry++;
                            }
                            // else groupbankentryarray[j] == indextomerge which means it's already been referenced before
                        }

                        break;
                    }
                }
            }

            m_bankentry_array[groupbankindex] = (int *)EventSystem_Memory_Alloc((numgroupbankentry + 1) * sizeof(int));
            if(!m_bankentry_array[groupbankindex])
            {
                return FMOD_ERR_MEMORY;
            }

            FMOD_memcpy(m_bankentry_array[groupbankindex], g_eventsystemi->m_grouptempbuffer, (numgroupbankentry + 1) * sizeof(int));
        }
    }

    /*
        Recurse through the hierarchy
    */
    if (m_eventgrouphead)
    {
        for (LinkedListNode *node = m_eventgrouphead->getNext(); node != m_eventgrouphead; node = node->getNext())
        {
            EventGroupI *eventgroup = (EventGroupI *)node;

            result = eventgroup->buildSoundBankList();
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::loadEventData(FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE eventmode)
{
    return loadEventDataInternal(resource, eventmode, 0);
}

class EventGroupLoadEventDataCleanup
{
public:
    EventGroupLoadEventDataCleanup() :
        mEventGroup(0), mEvent(0)
    { }

    void setEventGroup(EventGroupI* eventGroup) 
    { 
        mEventGroup = eventGroup;
    }

    void setEvent(EventI* event) 
    { 
        mEvent = event;
    }
    
    void cleanup(bool)
    {
        if(mEventGroup)
        {
            /*
                This is broken: If the EventGroup was already partially 
                  loaded we will be freeing more objects than we should!
            */
#if 0 
            mEventGroup->freeEventDataInternal(mEvent);
#endif
        }
    }    

private:
    EventGroupI* mEventGroup;
    EventI* mEvent;
};

FMOD_RESULT EventGroupI::loadEventDataInternal(FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE eventmode, EventI *event)
{
    LinkedListNode *node;
    bool samplesRequested, streamsRequested;
    AutoCleanup<bool, EventGroupLoadEventDataCleanup> initCleanup(true);
    initCleanup.setEventGroup(this);

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEventDataInternal", "m_flags: %08x\n", m_flags));

    samplesRequested = (resource == FMOD_EVENT_RESOURCE_STREAMS_AND_SAMPLES) || (resource == FMOD_EVENT_RESOURCE_SAMPLES);
    streamsRequested = (resource == FMOD_EVENT_RESOURCE_STREAMS_AND_SAMPLES) || (resource == FMOD_EVENT_RESOURCE_STREAMS);
    m_asyncresult    = FMOD_OK;

    if (event)
    {
        initCleanup.setEvent(event);

        EventI *parentevent = event->get_original() ? event->get_original() : event;

        CHECK_RESULT(createInstances(parentevent));

        if (streamsRequested)
        {
            CHECK_RESULT(event->createStreams(eventmode));
        }

        if (!parentevent->allBanksLoaded())
        {
            if (samplesRequested)
            {
                for (int i=0; i < parentevent->get_numsoundbanks(); i++)
                {
                    if (!parentevent->get_soundbank()[i]->isSample() || parentevent->getBankLoaded(i))
                    {
                        continue;
                    }

                    /*
                        Load this soundbank - always call this because we might need to load more subsounds into the bank
                    */
                    parentevent->setBankLoading(i, true);

                    CHECK_RESULT(parentevent->get_soundbank()[i]->createSampleInstance(eventmode, parentevent, parentevent->get_eventgroupi(), 0));

                    parentevent->setBankLoaded(i, true);
                }
            }
        }
    }
    else
    {
        EventGroupI *eventgroup = this;

        /*
            Set bank loading flags on events that are about to be loaded
        */
        for (node = m_eventhead.getNext(); node != &m_eventhead; node = node->getNext())
        {
            EventI *event = (EventI *)node;

            if (!event->allBanksLoaded())
            {
                if (samplesRequested)
                {
                    for (int i=0; i < event->get_numsoundbanks(); i++)
                    {
                        if (!event->get_soundbank()[i]->isSample() || event->getBankLoaded(i))
                        {
                            continue;
                        }

                        event->setBankLoading(i, true);
                    }
                }
            }
        }

        if (samplesRequested)
        {
            for (int i=0; i < eventgroup->m_numsoundbanks; i++)
            {
                if (!eventgroup->m_soundbank[i]->isSample())
                {
                    continue;
                }

                CHECK_RESULT(eventgroup->m_soundbank[i]->createSampleInstance(eventmode, 0, eventgroup, 0));
            }
        }

        for (node = m_eventhead.getNext(); node != &m_eventhead; node = node->getNext())
        {
            EventI *event = (EventI *)node;

            /*
                OR in USESDSP flags here so the instances get created with it
            */
            event->set_flags(event->get_flags() | ((eventmode & FMOD_EVENT_USERDSP) ? EVENT_FLAGS_USESDSP : 0));

            CHECK_RESULT(createInstances(event));

            if (streamsRequested && !event->useInstancePool())
            {
                CHECK_RESULT(event->createStreams(eventmode));
            }

            if (!event->allBanksLoaded())
            {
                if (samplesRequested)
                {
                    for (int i=0; i < event->get_numsoundbanks(); i++)
                    {
                        if (!event->get_soundbank()[i]->isSample() || event->getBankLoaded(i))
                        {
                            continue;
                        }
                     
                        event->setBankLoaded(i, true);
                    }                  
                }
            }
        }

        /*
            Load all child groups
        */
        if (m_eventgrouphead)
        {
            for (node = m_eventgrouphead->getNext(); node != m_eventgrouphead; node = node->getNext())
            {
                CHECK_RESULT(((EventGroupI *)node)->loadEventData(resource, eventmode));
            }
        }
    }

    initCleanup.releasePtr();
    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::adjustLoadCount(int diff)
{
    EventGroupI *eventgroupparent = m_parentgroup;

    m_loading += diff;
    while (eventgroupparent)
    {
        eventgroupparent->m_loading += diff;
        eventgroupparent = eventgroupparent->m_parentgroup;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::freeEventData(Event *event, bool waituntilready)
{
    EventI *eventi = 0;

    if (event)
    {
        CHECK_RESULT(EventI::validate(event, &eventi));
    }

    if (eventi && (eventi->get_flags() & EVENT_FLAGS_INCALLBACK))
    {
        return FMOD_ERR_EVENT_INTERNAL;
    }

    return freeEventDataInternal(eventi, waituntilready, false);
}


FMOD_RESULT EventGroupI::freeEventDataInternal(EventI *eventi, bool waituntilready, bool singleinstance)
{
    /*
        If there are any async loads on the queue and the user doesn't want to wait for them then bail out now
    */
    if (m_soundbank && m_numsoundbanks)
    {
        if (waituntilready)
        {
            SoundBank::flushLoadQueue(m_soundbank, m_numsoundbanks);
        }
        else
        {
            if (SoundBank::isAnythingQueued(m_soundbank, m_numsoundbanks))
            {
                return FMOD_ERR_NOTREADY;
            }
        }
    }
    
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::freeEventDataInternal", "eventgroup [%s] %p\n", (m_name == NULL) ? "(null)" : m_name.pointer(), eventi ? eventi->get_usereventhandle() : 0));

    if (eventi)
    {
        /*
            Release just the specified event - but only if it's actually in this eventgroup
        */
        EventI *parenteventi = eventi->get_original() ? eventi->get_original() : eventi;

        parenteventi->set_asyncresult(FMOD_OK);

        if (m_eventhead.exists(parenteventi))
        {
            CHECK_RESULT(freeInstanceData(singleinstance ? eventi : parenteventi, waituntilready));
            CHECK_RESULT(freeSampleData(parenteventi));
        }
    }
    else
    {
        /*
            Release all events in this group
        */
        for (LinkedListNode *node = m_eventhead.getNext(); node != &m_eventhead; node = node->getNext())
        {
            EventI *parenteventi = (EventI *)node;

            parenteventi->set_asyncresult(FMOD_OK);

            CHECK_RESULT(freeInstanceData(parenteventi, waituntilready));
            CHECK_RESULT(freeSampleData(parenteventi));
        }

        m_loading = 0;

        /*
            Release all child groups as well
        */
        if (m_eventgrouphead)
        {
            for (LinkedListNode *node = m_eventgrouphead->getNext(); node != m_eventgrouphead; node = node->getNext())
            {
                CHECK_RESULT(((EventGroupI *)node)->freeEventDataInternal(0));
            }
        }
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::freeEventDataInternal", "done\n"));

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::freeInstanceData(EventI *event, bool waituntilready)
{
    if (event->useInstancePool())
    {
        if (m_project->m_instancepool)
        {
            CHECK_RESULT(m_project->m_instancepool->releaseEventInstance(event, waituntilready));
        }
    }
    else
    {
        /*
            Release all instances of this event
        */

        EventI *parentevent = event->get_original() ? event->get_original() : event;

        for (int i=0; i < parentevent->get_numinstances(); i++)
        {
            if (parentevent->get_instancearray()[i])
            {
                CHECK_RESULT(parentevent->get_instancearray()[i]->loggedRelease(0, waituntilready));  // This releases stream instances too
                parentevent->get_instancearray()[i] = 0;
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::freeSampleData(EventI *event)
{
    if (event->anyBanksLoaded())
    {
        for (int i=0; i < event->get_numsoundbanks(); i++)
        {
            if (event->get_soundbank()[i]->isSample() && event->getBankLoaded(i) && !event->getNumInstancesInUse())
            {
                CHECK_RESULT(event->get_soundbank()[i]->decRefcnt(event));
                CHECK_RESULT(event->get_soundbank()[i]->releaseSampleInstance(event));
                event->setBankLoaded(i, false);
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::release(EventMemPool* pool, bool freethis)
{
    LinkedListNode *next = 0, *node;
    FMOD_RESULT result;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::release", "[%s]\n", (m_name == NULL) ? "(null)" : m_name.pointer()));
    FLOG_INDENT(4);

    result = freeEventDataInternal(0);
    if (result != FMOD_OK)
    {
        FLOG_INDENT(-4);
        return result;
    }

    for (node = m_eventhead.getNext(); node != &m_eventhead; node = next)
    {
        EventI *eventi = (EventI *)node;

        next = node->getNext();

        if (!eventi->useInstancePool())
        {
            for (int i=0; i < eventi->get_numinstances(); i++)
            {
                if (eventi->get_instancearray()[i])
                {
                    result = eventi->get_instancearray()[i]->loggedRelease(pool);  // This releases stream instances to
                    if (result != FMOD_OK)
                    {
                        FLOG_INDENT(-4);
                        return result;
                    }
                    eventi->get_instancearray()[i] = 0;
                }
            }
        }

        result = eventi->loggedRelease(pool);
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
    }

    if (m_eventgrouphead)
    {
        for (node = m_eventgrouphead->getNext(); node != m_eventgrouphead; node = next)
        {
            EventGroupI *g = (EventGroupI *)node;
            next = node->getNext();
            result = g->release(pool, freethis);
            if (result != FMOD_OK)
            {
                FLOG_INDENT(-4);
                return result;
            }
        }
    }

    if (m_eventgrouphead)
    {
        // m_eventgrouphead wasn't allocated from pool
        m_eventgrouphead->release(0, true);
        m_eventgrouphead = 0;
    }

    for (node = m_userpropertyhead.getNext(); node != &m_userpropertyhead; node = next)
    {
        UserProperty *property;

        next = node->getNext();
    
        property = (UserProperty *)node;
        property->removeNode();
        property->release(pool);
    }

    if (m_name)
    {
        if (m_project)
        {
            m_project->stringRepository().free(pool, m_name);
        }
        else
        {
            EventMemPool_free(pool, m_name);
        }
    }

    if (m_soundbank)
    {
        EventSystem_Memory_Free(m_soundbank);
    }

    if (m_bankentry_array)
    {
        for (int i=0; i < m_numsoundbanks; i++)
        {
            if (m_bankentry_array[i])
            {
                EventSystem_Memory_Free(m_bankentry_array[i]);
            }
        }

        EventSystem_Memory_Free(m_bankentry_array);
    }

    removeNode();

    if (m_eventgroupmemory)
    {
        EventSystem_Memory_Free(m_eventgroupmemory);
    }

    if (freethis)
    {
        EventSystem_Memory_Free(this);
    }

    FLOG_INDENT(-4);
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::release", "done\n"));

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getInfo(int *index, char **name)
{
    if (name)
    {
        *name = m_name;
    }

    if (index)
    {
        *index = m_index;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getGroup(const char *name, bool cacheevents, EventGroup **group)
{
    FMOD_RESULT result;

    if (!name || !group || !m_eventgrouphead)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *group = 0;

    char *p = (char *)name;
    for (; *p && (*p != '/'); p++) ;

    for (LinkedListNode *node = m_eventgrouphead->getNext(); node != m_eventgrouphead; node = node->getNext())
    {
        if (((EventGroupI *)node)->m_name && !FMOD_strnicmp(((EventGroupI *)node)->m_name, name, (int)(p - name)))
        {
            if (((EventGroupI *)node)->m_name[p - name] == 0)
            {
                if (*p)
                {
                    return ((EventGroupI *)node)->getGroup(p + 1, cacheevents, group);
                }
                else
                {
                    *group = (EventGroupI *)node;

                    if (cacheevents)
                    {
                        result = ((EventGroupI *)node)->createInstances(0);
                        if (result != FMOD_OK)
                        {
                            return result;
                        }
                    }

                    return FMOD_OK;
                }
            }
        }
    }

    return FMOD_ERR_INVALID_PARAM;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getGroupByIndex(int index, bool cacheevents, EventGroup **group)
{
    FMOD_RESULT result;

    if (!group)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *group = 0;

    if (m_eventgrouphead)
    {
        if (m_eventgrouphead->count())
        {
            *group = (EventGroupI *)m_eventgrouphead->getNodeByIndex(index);

            if (*group && cacheevents)
            {
                result = ((EventGroupI *)(*group))->createInstances(0);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }
    }

    return *group ? FMOD_OK : FMOD_ERR_INVALID_PARAM;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getParentGroup(EventGroup **group)
{
    if (!group)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *group = m_parentgroup;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getParentProject(EventProject **project)
{
    if (!project)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *project = m_project;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getNumGroups(int *numgroups)
{
    if (!numgroups)
    {
        return FMOD_ERR_INVALID_PARAM;
    }


    *numgroups = m_eventgrouphead ? m_eventgrouphead->count() : 0;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getEvent(const char *name, FMOD_EVENT_MODE eventmode, Event **event)
{
    if (!name || !event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *event = 0;

    EventI      *e;
    EventGroupI *group;
    FMOD_RESULT  result;

    result = getEventPtr(name, &e, &group);
    CHECK_RESULT(result);

    if (eventmode & FMOD_EVENT_INFOONLY)
    {
        result = g_eventsystemi->createEventHandle(e, event, eventmode);
        CHECK_RESULT(result);

        e->set_flags(e->get_flags() | EVENT_FLAGS_UPDATE_DISTANCEPARAM);

        return FMOD_OK;
    }
    else
    {
        return group->getEventInstance(e, event, eventmode);
    }
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getEventByIndex(int index, FMOD_EVENT_MODE eventmode, Event **event)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *event = 0;

    EventI *e = (EventI *)m_eventhead.getNodeByIndex(index);
    if (e)
    {
        if (eventmode & FMOD_EVENT_INFOONLY)
        {
            CHECK_RESULT(g_eventsystemi->createEventHandle(e, event, eventmode));
            return FMOD_OK;
        }
        else
        {
            return getEventInstance(e, event, eventmode);
        }
    }
    else
    {
        return FMOD_ERR_INVALID_PARAM;
    }
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getNumEvents(int *numevents)
{
    if (!numevents)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numevents = m_eventhead.count();

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getProperty(const char *propertyname, void *value)
{
    LinkedListNode *node;
    UserProperty   *property;

    if (!value)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    for (node = m_userpropertyhead.getNext(); node != &m_userpropertyhead; node = node->getNext())
    {
        property = (UserProperty *)node;

        if (!FMOD_stricmp(property->m_name, propertyname))
        {
            switch (property->m_type)
            {
                case FMOD_EVENTPROPERTY_TYPE_INT :
                    *((int *)value) = (int)((FMOD_SINT_NATIVE)property->m_value);
                    break;

                case FMOD_EVENTPROPERTY_TYPE_FLOAT :
                    *((float *)value) = *((float *)&property->m_value);
                    break;

                case FMOD_EVENTPROPERTY_TYPE_STRING :
                    *((char **)value) = (char *)property->m_value;
                    break;
            }

            return FMOD_OK;
        }
    }

    return FMOD_ERR_INVALID_PARAM;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getPropertyByIndex(int propertyindex, void *value)
{
    if ((propertyindex < 0) || !value)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    UserProperty *property = (UserProperty *)m_userpropertyhead.getNodeByIndex(propertyindex);
    if (property)
    {
        switch (property->m_type)
        {
            case FMOD_EVENTPROPERTY_TYPE_INT :
                *((int *)value) = (int)((FMOD_SINT_NATIVE)property->m_value);
                break;

            case FMOD_EVENTPROPERTY_TYPE_FLOAT :
                *((float *)value) = *((float *)&property->m_value);
                break;

            case FMOD_EVENTPROPERTY_TYPE_STRING :
                *((char **)value) = (char *)property->m_value;
                break;
        }
    }
    else
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getNumProperties(int *numproperties)
{
    if (!numproperties)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numproperties = m_userpropertyhead.count();

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::duplicateEvent(EventI *srcevent, EventI **dst)
{
    FMOD_RESULT result;

    if (!dst)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    SimpleMemPool *mempool = 0;

    if (srcevent->get_mempoolsize())
    {
        mempool = FMOD_Object_Alloc(SimpleMemPool);
        if (!mempool)
        {
            return FMOD_ERR_MEMORY;
        }
        if (!mempool->init(srcevent->get_mempoolsize()))
        {
            FMOD_Memory_Free(mempool);
            return FMOD_ERR_MEMORY;
        }
    }
#endif

    EventI *dstevent;

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    result = g_eventsystemi->buildEventI(EVENTDATA_ALL & ~EVENTDATA_PARENT, srcevent->get_exflags() & EVENT_EXFLAGS_TYPE_MASK, mempool, &dstevent);
#else
  #ifdef __FMOD_EVENT_TOOL
    result = g_eventsystemi->buildEventI(EVENTDATA_ALL, srcevent->get_exflags() & EVENT_EXFLAGS_TYPE_MASK, 0, &dstevent);
  #else
    result = g_eventsystemi->buildEventI(EVENTDATA_ALL & ~EVENTDATA_PARENT, srcevent->get_exflags() & EVENT_EXFLAGS_TYPE_MASK, 0, &dstevent);
  #endif
#endif
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    dstevent->set_mempool(mempool);
#endif

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    result = srcevent->get_impl()->duplicateEvent(dstevent, mempool);
#else
    result = srcevent->get_impl()->duplicateEvent(dstevent, 0);
#endif
    if (result != FMOD_OK)
    {
        return result;
    }

    CHECK_RESULT(srcevent->copyProperties(dstevent));

    *dst = dstevent;

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::createInstances(EventI *eventi)
{
    FMOD_RESULT result;

    if (!eventi)
    {
        for (LinkedListNode *node = m_eventhead.getNext(); node != &m_eventhead; node = node->getNext())
        {
            result = createInstances((EventI *)node);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }
    else
    {
        if (eventi->useInstancePool())
        {
            return FMOD_OK;
        }

        for (int i=0; i < eventi->get_numinstances(); i++)
        {
            if (!eventi->get_instancearray()[i])
            {
                result = duplicateEvent(eventi, &eventi->get_instancearray()[i]);
                if (result != FMOD_OK)
                {
                    return result;
                }

                result = eventi->get_instancearray()[i]->createDSPNetwork();
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::stealEventInstance(EventI *srcevent, EventI **event, bool pooled)
{
    int                count, index = -1;
    EventI            *instance     = 0;
    EventInstancePool *pool         = pooled ? m_project->m_instancepool : 0;
    int                numinstances = pooled ? pool->get_numinstances()  : srcevent->get_numinstances();

    /*
        It's implicit that all instances are in use if we enter this function
    */

    if (!pooled)
    {
        if (srcevent->get_numinstances() == 1 &&
           !(srcevent->get_flags() & EVENT_FLAGS_STEALFAIL) &&
           !(srcevent->get_flags() & EVENT_FLAGS_STEALFAILIFQUIETEST))
        {
            index = 0;
        }
    }

    if (index == -1)
    {
        if (srcevent->get_flags() & EVENT_FLAGS_STEALFAIL)
        {
            *event = 0;
            return FMOD_ERR_EVENT_FAILED;
        }
        else if (srcevent->get_flags() & EVENT_FLAGS_STEALNEWEST)
        {
            unsigned int newest = 0;

            for (count = 0; count < numinstances; count++)
            {
                instance = pooled ? pool->get_instancearray()[count] : srcevent->get_instancearray()[count];

                if (instance->get_initialdspclock().mHi > newest)
                {
#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
                    if (!pooled || (pooled && (srcevent->get_stealpriority() >= instance->get_stealpriority())))
#else
                    // Always steal in this case...
#endif
                    {
                        index  = count;
                        newest = instance->get_initialdspclock().mHi;
                    }
                }
            }
        }
        else if (srcevent->get_flags() & EVENT_FLAGS_STEALQUIETEST)
        {
            float   quietest     = 9999999.0f;
            bool    allthesame   = true;
            float   firstvolume  = 0;

            for (count = 0; count < numinstances; count++)
            {
                float volume;

                instance = pooled ? pool->get_instancearray()[count] : srcevent->get_instancearray()[count];

                CHECK_RESULT(instance->estimateAudibility(&volume)); 

                if (volume < quietest)
                {
#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
                    if (!pooled || (pooled && (srcevent->get_stealpriority() >= instance->get_stealpriority())))
#else
                    // Always steal in this case...
#endif
                    {
                        quietest = volume;
                        index = count;
                    }
                }

                if (!count)
                {
                    firstvolume = volume;
                }
                else if (volume != firstvolume)
                {
                    allthesame = false;
                }
            }

            /*
                If they're all the same volume, then steal oldest instead
            */
            if (allthesame)
            {
                unsigned int oldest = 0xFFFFFFFF;   /* 4gig should be high enough. */

                for (count = 0; count < numinstances; count++)
                {
                    instance = pooled ? pool->get_instancearray()[count] : srcevent->get_instancearray()[count];

                    if (instance->get_initialdspclock().mHi < oldest)
                    {
#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
                        if (!pooled || (pooled && (srcevent->get_stealpriority() >= instance->get_stealpriority())))
#else
                        // Always steal in this case...
#endif
                        {
                            index  = count;
                            oldest = instance->get_initialdspclock().mHi;
                        }
                    }
                }
            }
        }
		else if (srcevent->get_flags() & EVENT_FLAGS_STEALFAILIFQUIETEST)
		{
			float volume;
            float quietest = 9999999.0f;

            for (count = 0; count < numinstances; count++)
            {
                instance = pooled ? pool->get_instancearray()[count] : srcevent->get_instancearray()[count];

				CHECK_RESULT(instance->estimateAudibility(&volume));

                if (volume < quietest)
                {
#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
                    if (!pooled || (pooled && (srcevent->get_stealpriority() >= instance->get_stealpriority())))
#else
                    // Always steal in this case...
#endif
                    {
                        quietest = volume;
                        index = count;
                    }
                }
            }

			/* make sure we have the original event to estimate volume */
			EventI *origEvent = srcevent->get_original() ? srcevent->get_original() : srcevent;

			CHECK_RESULT(origEvent->estimateAudibility(&volume));

			/* if the estimated volume of the new event is the
			 * quietest, fail
			 */
			if (volume <= quietest)
			{
				*event = 0;
				return FMOD_ERR_EVENT_FAILED;
			}
		}
        else /* if (srcevent->m_flags & EVENT_FLAGS_STEALOLDEST) */
        {
            unsigned int oldest = 0xFFFFFFFF;   /* 4gig should be high enough. */

            for (count = 0; count < numinstances; count++)
            {
                instance = pooled ? pool->get_instancearray()[count] : srcevent->get_instancearray()[count];

                if (instance->get_initialdspclock().mHi < oldest)
                {
#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
                    if (!pooled || (pooled && (srcevent->get_stealpriority() >= instance->get_stealpriority())))
#else
                    // Always steal in this case...
#endif
                    {
                        index  = count;
                        oldest = instance->get_initialdspclock().mHi;
                    }
                }
            }
        }
    }

    /*
        We tried to steal an instance but we couldn't, probably because this event is too low priority to steal anything
    */
    if (index == -1)
    {
		*event = 0;
		return FMOD_ERR_EVENT_FAILED;
    }

    if (pooled)
    {
        *event = pool->get_instancearray()[index];
    }
    else
    {
        *event = srcevent->get_instancearray()[index];
    }

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::getEventInstance(EventI *srcevent, Event **dstevent, FMOD_EVENT_MODE eventmode)
{
    FMOD_RESULT  result;
    EventI      *event  = 0;
    int          index  = 0, count;
    bool         pooled = false;

    if (!srcevent || !dstevent)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    /*
        OR in USESDSP flags here so the instances get created with it
    */
    srcevent->set_flags(srcevent->get_flags() | ((eventmode & FMOD_EVENT_USERDSP) ? EVENT_FLAGS_USESDSP : 0));

    /*
        If this project has an instance pool and this is a simple event, let's grab an instance from the pool for it
    */
    if (srcevent->useInstancePool())
    {
        CHECK_RESULT(m_project->m_instancepool->getEventInstance(srcevent, &event));
        pooled = true;
    }
    else
    {
        /*
            Create all instances of this event if they're not created already
        */
        result = createInstances(srcevent);
        if (result != FMOD_OK)
        {
            return result;
        }

        /*
            Find an event instance that's not currently playing
        */
        index = srcevent->get_lastinstanceindex();

        for (count = 0; count < srcevent->get_numinstances(); count++)
        {
            FMOD_EVENT_STATE openstate;

            index++;
            if (index >= srcevent->get_numinstances())
            {
                index = 0;
            }

            result = srcevent->get_instancearray()[index]->getState(&openstate);
            if (result != FMOD_OK && result != FMOD_ERR_FILE_UNWANTED)
            {
                return result;
            }

            if ((openstate & FMOD_EVENT_STATE_PLAYING) == 0)
            {
                event = srcevent->get_instancearray()[index];
                break;
            }
        }

        /*
            All event instances are playing
        */
        if (!event)
        {
            CHECK_RESULT(stealEventInstance(srcevent, &event, false));
        }
    }

    /*
        Always call the stolen callback whether the event was playing or not, unless this event has never
        been "got" before or is not in use
    */
    bool stolen = false;
    if (pooled)
    {
        stolen = ((event->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE) != 0);
    }
    else
    {
        stolen = (event->get_usereventhandle() != 0);
    }

    if (stolen && event->get_eventcallback())
    {
        /*
            Note: The user can return !FMOD_OK from this stolen callback to cancel the stealing of this
                  instance - in this case we just fail and bomb out immediately
        */
        CHECK_RESULT(event->callEventCallback(FMOD_EVENT_CALLBACKTYPE_STOLEN, 0, 0));
    }

    /*
        Ok, so now we've actually found an instance and successfully stolen it if necessary. Now we can
        set it up ready to give back to the user as a shiny new instance
    */
    srcevent->set_lastinstanceindex(index);

    /*
        Stop the old event if necessary
    */
    if (!pooled || (pooled && stolen))
    {
        CHECK_RESULT(event->stop(true));
    }

    /*
        For pooled instances we need to do a bit more work to get it ready
    */
    if (pooled)
    {
        CHECK_RESULT(m_project->m_instancepool->copyEventInstance(srcevent, event));
    }

    /*
        User requested an event with a user DSP node and the event slot doesn't have one. (createInstances was called without any FMOD_EVENT_USERDSP initially).
        Note: The opposite case where the instance does have a DSP node and the user didn't specifically request it, it does not release and recreate the channel 
        group to avoid the additional free + alloc
    */   
    if ((srcevent->get_flags() & EVENT_FLAGS_USESDSP) && !(event->get_flags() & EVENT_FLAGS_USESDSP))
    {
        CHECK_RESULT(event->releaseDSPNetwork());
        event->set_flags( event->get_flags() | EVENT_FLAGS_USESDSP);
        CHECK_RESULT(event->createDSPNetwork());
    }

    /*
        Load all samplebanks/streams for this event
    */
    CHECK_RESULT(loadEventDataInternal(FMOD_EVENT_RESOURCE_STREAMS_AND_SAMPLES, eventmode, event));

    CHECK_RESULT(event->setupInstance());

    CHECK_RESULT(g_eventsystemi->createEventHandle(event, dstevent, eventmode, pooled));

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::load(File *file, unsigned int fileversion, FMOD_EVENT_LOADINFO *loadinfo, unsigned int *new_num_eventtable_entries)
{
    FMOD_RESULT  result;
    float        tmpfloat;
    unsigned int name_len, tmpuint;

    unsigned int  num_eventgroups, num_events;
    EventMemPool* projectpool = m_project->m_mempool;


    if(fileversion >= 0x00410000)
    {
        // read name index; it will be looked up in the repository later
        CHECK_RESULT(file->read(&m_name.index(), 4, 1));
    }
    else
    {
        CHECK_RESULT(file->read(&name_len, 4, 1));

        if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DONTUSENAMES)
        {
            CHECK_RESULT(file->seek(name_len, SEEK_CUR));
            m_name = 0;
        }
        else
        {
            m_name = EventMemPool_newArray(projectpool, char, name_len);
            if (!m_name)
            {
                return FMOD_ERR_MEMORY;
            }
            CHECK_RESULT(file->read(m_name, 1, name_len));
        }
    }

    if (fileversion >= 0x00170000)
    {
        unsigned int num_properties, property_count;

        CHECK_RESULT(file->read(&num_properties, 4, 1));

        for (property_count=0; property_count < num_properties; property_count++)
        {
            UserProperty *property = EventSystem_Object_Alloc(UserProperty);
            if (!property)
            {
                return FMOD_ERR_MEMORY;
            }

            CHECK_RESULT(property->load(file, fileversion, projectpool));

            property->addBefore(&m_userpropertyhead);
        }
    }

    CHECK_RESULT(file->read(&num_eventgroups, 4, 1));
    CHECK_RESULT(file->read(&num_events, 4, 1));

    if (num_eventgroups)
    {
        m_numeventgroups   = num_eventgroups;
        m_eventgroupmemory = (EventGroupI *)EventSystem_Memory_Alloc(num_eventgroups * sizeof(EventGroupI));
        if (!m_eventgroupmemory)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    EventGroupI  *eventgroupmemory_ptr = m_eventgroupmemory;
    unsigned int eventgroup_count;
    for (eventgroup_count=0; eventgroup_count < num_eventgroups; eventgroup_count++)
    {
        EventGroupI *eventgroupi;
        
        eventgroupi = eventgroupmemory_ptr;
        new (eventgroupi) EventGroupI;
        eventgroupmemory_ptr++;
        eventgroupi->init();

        eventgroupi->m_project = m_project;
        eventgroupi->m_project->m_numeventgroups++;
        eventgroupi->m_parentgroup = this;
        CHECK_RESULT(addGroup(eventgroupi));

        CHECK_RESULT(eventgroupi->load(file, fileversion, loadinfo, new_num_eventtable_entries));
    }

    unsigned int event_count;
    for (event_count=0; event_count < num_events; event_count++)
    {
        unsigned int  category_count;
        int           numinstances;
        EventI       *eventi;
        unsigned int  exflags = EVENT_EXFLAGS_TYPE_COMPLEX;

        if (fileversion >= 0x00340000)
        {
            CHECK_RESULT(file->read(&exflags, 4, 1));
        }

        result = g_eventsystemi->buildEventI(EVENTDATA_ALL & ~EVENTDATA_INSTANCE, exflags, projectpool, &eventi);
        if (result != FMOD_OK)
        {
            return result;
        }

        /*
            If there's an instance pool specified and this is a simple event, mark it as pooled
        */
        if (FMOD_MEMBER_EXISTS(loadinfo, sizeof_instancepool_simple))
        {
            if (loadinfo->sizeof_instancepool_simple && (exflags & EVENT_EXFLAGS_TYPE_SIMPLE))
            {
                exflags |= EVENT_EXFLAGS_USEINSTANCEPOOL;
            }
        }

        eventi->set_exflags(exflags);
        eventi->set_systemid(g_eventsystemi->getEventID(new_num_eventtable_entries));
        eventi->set_eventgroupi(this);
        g_eventsystemi->m_project_numevents++;

        AutoReleasePooled<EventI> eventi_cleanup(projectpool, eventi);

        if(fileversion >= 0x00410000)
        {
            // read name index; it will be looked up in the repository later
            IndexPointer<char> name;
            CHECK_RESULT(file->read(&name.index(), 4, 1));
            eventi->set_name(name.pointer());
        }
        else
        {
            CHECK_RESULT(file->read(&name_len, 4, 1));
            if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DONTUSENAMES)
            {
                CHECK_RESULT(file->seek(name_len, SEEK_CUR));
                eventi->set_name(0);
            }
            else
            {
                eventi->set_name(EventMemPool_newArray(projectpool, char, name_len));
                if (!eventi->get_name())
                {
                    return FMOD_ERR_MEMORY;
                }
                CHECK_RESULT(file->read(eventi->get_name(), 1, name_len));
            }
        }

        if (fileversion >= 0x003a0000)
        {
            FMOD_GUID *guid = eventi->get_guid();
            if (guid)
            {
                CHECK_RESULT(file->read(&guid->Data1, 4, 1));
                CHECK_RESULT(file->read(&guid->Data2, 2, 1));
                CHECK_RESULT(file->read(&guid->Data3, 2, 1));
                CHECK_RESULT(file->read(guid->Data4, 1, 8));
            }
            else
            {
                // skip the GUID
                CHECK_RESULT(file->seek(16, SEEK_CUR));
            }
        }

        CHECK_RESULT(file->read(&tmpfloat, 4, 1));
        eventi->set_volume(tmpfloat);
        CHECK_RESULT(file->read(&tmpfloat, 4, 1));
        eventi->set_pitch(tmpfloat);

        if (fileversion >= 0x001b0000)
        {
            CHECK_RESULT(file->read(&tmpfloat, 4, 1));
            #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
            eventi->set_pitch_randomization(tmpfloat);
            #endif
        }
        if (fileversion >= 0x00200000)
        {
            CHECK_RESULT(file->read(&tmpfloat, 4, 1));
            #ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
            eventi->set_volume_randomization(tmpfloat);
            /*
                version 0x00200000 had m_volume_randomization flipped so 0 = full randomisation, 1 = no randomisation
                here we fix it so 0 = no randomisation, 1 = full randomisation
            */
            if (fileversion < 0x00210000)
            {
                eventi->set_volume_randomization(1.0f - eventi->get_volume_randomization());
            }
            #endif
        }
        if (fileversion >= 0x000a0000)
        {
            CHECK_RESULT(file->read(&tmpuint, 4, 1));
            eventi->set_priority(tmpuint);
        }
        else
        {
            eventi->set_priority(128);
        }

        CHECK_RESULT(file->read(&numinstances, 4, 1));
        if (numinstances < 1)
        {
            numinstances = 1;
        }
        CHECK_RESULT(eventi->setNumInstances(numinstances));

        if (fileversion >= 0x00380000)
        {
            CHECK_RESULT(file->read(&tmpuint, 4, 1));
            #ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
            eventi->set_stealpriority(tmpuint);
            #endif
        }
        else
        {
            #ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
            eventi->set_stealpriority(DEFAULT_STEAL_PRIORITY);
            #endif
        }

        CHECK_RESULT(file->read(&tmpuint, 4, 1));
        eventi->set_mode(tmpuint);
        CHECK_RESULT(file->read(&tmpfloat, 4, 1));
        eventi->set_mindistance(tmpfloat);
        CHECK_RESULT(file->read(&tmpfloat, 4, 1));
        eventi->set_maxdistance(tmpfloat);

        if (fileversion >= 0x00450000)
        {
            unsigned int b;
            CHECK_RESULT(file->read(&b, 4, 1));
            eventi->set_auto_distance_filtering(b > 0);
            CHECK_RESULT(file->read(&tmpfloat, 4, 1));
            eventi->set_distance_filter_center_freq(tmpfloat);
        }

        if (fileversion >= 0x000f0000)
        {
            unsigned int flags;
            CHECK_RESULT(file->read(&flags, 4, 1));
            eventi->set_flags(eventi->get_flags() | flags);
        }
        else
        {
            unsigned int music;
            CHECK_RESULT(file->read(&music, 4, 1));
            if (music)
            {
                /*
                    Add to music category
                */
                eventi->set_categoryi(g_eventsystemi->m_musiccategory);
                eventi->get_category_node()->initNode();
                eventi->get_category_node()->addBefore(&eventi->get_categoryi()->m_eventhead);
                eventi->get_category_node()->setData(eventi);
            }
        }

        if (fileversion >= 0x00090000)
        {
            for (int speaker=0; speaker < FMOD_SPEAKER_MAX; speaker++)
            {
                CHECK_RESULT(file->read(&(eventi->get_speakerlevels()[speaker]), 4, 1));
            }

            if (eventi->get_mode() & FMOD_2D)
            {
                if (FMOD_memcmp(eventi->get_speakerlevels(), DEFAULT_SPEAKERLEVELS, sizeof(float) * FMOD_SPEAKER_MAX))
                {
                    eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_PANMODE_SPEAKERMIX);
                }
                else
                {
                    eventi->set_flags(eventi->get_flags() & ~EVENT_FLAGS_PANMODE_SPEAKERMIX);
                }
            }

            CHECK_RESULT(file->read(&tmpfloat, 4, 1));
            #ifdef FMOD_EVENT_SUPPORT_CONES
            eventi->set_cone_inside_angle(tmpfloat);
            #endif

            CHECK_RESULT(file->read(&tmpfloat, 4, 1));
            #ifdef FMOD_EVENT_SUPPORT_CONES
            eventi->set_cone_outside_angle(tmpfloat);
            #endif

            CHECK_RESULT(file->read(&tmpfloat, 4, 1));
            #ifdef FMOD_EVENT_SUPPORT_CONES
            eventi->set_cone_outside_volume(tmpfloat);
            #endif

            if (fileversion >= 0x000b0000)
            {
                int maxplaybacksbehavior;

                CHECK_RESULT(file->read(&maxplaybacksbehavior, 4, 1));

				/* make sure old file versions don't confuse us */
				if (fileversion < 0x00230000 && maxplaybacksbehavior > 4)
				{
					maxplaybacksbehavior = 0;
				}

                switch (maxplaybacksbehavior)
                {
                    case 0:
                    {
                        eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_STEALOLDEST);     /* Used to be EVENT_FLAGS_STEALNEXT */
                        break;
                    }
                    case 1:
                    {
                        eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_STEALOLDEST);
                        break;
                    }
                    case 2:
                    {
                        eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_STEALNEWEST);
                        break;
                    }
                    case 3:
                    {
                        eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_STEALQUIETEST);
                        break;
                    }
                    case 4:
                    {
                        eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_STEALFAIL);
                        break;
                    }
                    case 5:
                    {
                        eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_STEALFAILIFQUIETEST);
                        break;
                    }
					default:
                    {
                        eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_STEALOLDEST);
                        break;
                    }
                };

                CHECK_RESULT(file->read(&tmpfloat, 4, 1));
                #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
                tmpfloat = FMOD_MAX(0.0f, FMOD_MIN(tmpfloat, 5.0f)); // clamp to valid range
                eventi->set_doppler_factor(tmpfloat);
                #endif
               
                if (fileversion >= 0x001c0000)
                {
                    CHECK_RESULT(file->read(&tmpfloat, 4, 1));
                    #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
                    eventi->set_reverbdrylevel_db(tmpfloat);
                    #endif
                }
                else
                {
                    #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
                    eventi->set_reverbdrylevel_db(0.0f);
                    #endif
                }

                CHECK_RESULT(file->read(&tmpfloat, 4, 1));
                #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
                eventi->set_reverbwetlevel_db(tmpfloat);
                #endif

                if (fileversion >= 0x00120000)
                {
                    CHECK_RESULT(file->read(&tmpfloat, 4, 1));
                    #ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
                    eventi->set_speakerspread(tmpfloat);
                    #endif

                    if (fileversion >= 0x00130000)
                    {
                        CHECK_RESULT(file->read(&tmpuint, 4, 1));
                        #ifdef FMOD_EVENT_SUPPORT_FADE
                        eventi->set_fadein((short int)tmpuint);
                        #endif

                        CHECK_RESULT(file->read(&tmpuint, 4, 1));
                        #ifdef FMOD_EVENT_SUPPORT_FADE
                        eventi->set_fadeout((short int)tmpuint);
                        #endif

                        if (fileversion >= 0x00160000)
                        {
                            if (fileversion >= 0x002B0000)
                            {
                                CHECK_RESULT(file->read(&tmpfloat, 4, 1));
                                #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
                                eventi->set_spawn_intensity(tmpfloat);
                                #endif
                            }

                            if (fileversion >= 0x002D0000)
                            {
                                CHECK_RESULT(file->read(&tmpfloat, 4, 1));
                                #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
                                eventi->set_spawn_intensity_randomization(tmpfloat);
                                #endif
                            }

                            CHECK_RESULT(file->read(&tmpfloat, 4, 1));
                            #ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
                            eventi->set_3dpanlevel(tmpfloat);
                            #endif

							if (fileversion >= 0x00440000)
							{
								CHECK_RESULT(file->read(&tmpuint, 4, 1));
                                #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
								eventi->set_rndpos_radius_min(tmpuint);
                                #endif
							}

							if (fileversion >= 0x00280000)
							{
								CHECK_RESULT(file->read(&tmpuint, 4, 1));
                                #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
								eventi->set_rndpos_radius_max(tmpuint);
                                #endif
							}
                        }
                    }
                }
            }
            else
            {
                eventi->set_flags(eventi->get_flags() | EVENT_FLAGS_STEALOLDEST);
                #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
                eventi->set_doppler_factor(1.0f);
                #endif
            }
        }
        else
        {
            FMOD_memcpy(eventi->get_speakerlevels(), DEFAULT_SPEAKERLEVELS, sizeof(float) * FMOD_SPEAKER_MAX);

            #ifdef FMOD_EVENT_SUPPORT_CONES
            eventi->set_cone_inside_angle(360.0f);
            eventi->set_cone_outside_angle(360.0f);
            eventi->set_cone_outside_volume(1.0f);
            #endif

            #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
            eventi->set_doppler_factor(1.0f);
            #endif
        }

        CHECK_RESULT(eventi->get_impl()->load(file, fileversion));

        unsigned int numcategories;
        CHECK_RESULT(file->read(&numcategories, 4, 1));

        if (numcategories)
        {
            char categoryname[MAX_CATEGORY_NAME_LEN];

            for (category_count=0; category_count < numcategories; category_count++)
            {
                CHECK_RESULT(file->read(&name_len, 4, 1));

                if (name_len >= (unsigned int)MAX_CATEGORY_NAME_LEN)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "name_len = %d\n", name_len));
                    return FMOD_ERR_FILE_BAD;
                }
                CHECK_RESULT(file->read(categoryname, 1, name_len));

                if (!eventi->get_categoryi())
                {
                    EventCategoryI *t;
                    eventi->set_categoryi(0);
                    CHECK_RESULT(g_eventsystemi->getCategory(categoryname, (EventCategory **)&t));
                    eventi->set_categoryi(t);

                    eventi->get_category_node()->initNode();
                    eventi->get_category_node()->addBefore(&eventi->get_categoryi()->m_eventhead);
                    eventi->get_category_node()->setData(eventi);
                }
                else
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "Warning: Event belongs to multiple categories. This is no longer allowed. Event will only belong to '%s' category\n", eventi->get_categoryi()->m_name ? eventi->get_categoryi()->m_name : "???"));
                }
            }
        }
        else
        {
            EventCategoryI *master = g_eventsystemi->m_mastercategory;

            eventi->set_categoryi(master);

            eventi->get_category_node()->initNode();
            eventi->get_category_node()->addBefore(&eventi->get_categoryi()->m_eventhead);
            eventi->get_category_node()->setData(eventi);

            if(fileversion >= 0x00410000)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load",
                      "Warning: An Event has no category and has been placed in the master category.\n"));
            }
            else
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load",
                      "Warning: Event .../%s/%s has no category and has been placed in the master category.\n",
                      m_name.pointer(), eventi->get_name()));
            }
        }

        CHECK_RESULT(addEvent(eventi));

        eventi_cleanup.releasePtr();
    }

    return FMOD_OK;
}


FMOD_RESULT EventGroupI::updateTimeParameters(unsigned int elapsed)
{
    FMOD_RESULT     result;
    LinkedListNode *node;

    if (m_eventgrouphead)
    {
        for (node = m_eventgrouphead->getNext(); node != m_eventgrouphead; node = node->getNext())
        {
            EventGroupI *eventgroupi = (EventGroupI *)node;

            result = eventgroupi->updateTimeParameters(elapsed);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    for (node = m_eventhead.getNext(); node != &m_eventhead; node = node->getNext())
    {
        EventI *eventi = (EventI *)node;

        result = eventi->updateTimeParameters(elapsed);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]
    Retrieves the current loading and playing state of an event group.

	[PARAMETERS]
    'state'     Address of a variable that receives the event group's current state.
 
	[RETURN_VALUE]

	[REMARKS]
    When FMOD_EVENT_STATE_PLAYING is set, at least one event in the group is playing.<br>
    When FMOD_EVENT_STATE_LOADING is set, at least one event in this eventgroup is loading, else no events in this eventgroup are loading.<br>
    FMOD_EVENT_STATE_LOADING, FMOD_EVENT_STATE_ERROR or FMOD_EVENT_STATE_READY will be the state after using EventGroup::loadEventData.<br>
    <br>
    Note: The absence of FMOD_EVENT_STATE_LOADING does not imply that <b>all</b> event data is loaded, just that nothing is in the process of loading at this point in time.<br

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_EVENT_STATE
    EventGroup::loadEventData
]
*/
FMOD_RESULT EventGroupI::getState(FMOD_EVENT_STATE *state)
{
    if (!state)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *state = 0;

    if (m_asyncresult != FMOD_OK)
    {
        *state = FMOD_EVENT_STATE_ERROR;

        return m_asyncresult;
    }

    if(m_eventgrouphead)
    {
        // check child groups for errors
        for(LinkedListNode *child = m_eventgrouphead->getNext();
            child != m_eventgrouphead; child = child->getNext())
        {
            EventGroupI *childgroup = (EventGroupI *)child;

            FMOD_EVENT_STATE childstate;
            FMOD_RESULT      childresult;

            childresult = childgroup->getState(&childstate);
            if(childresult != FMOD_OK)
            {
                *state = FMOD_EVENT_STATE_ERROR;
                return childresult;
            }
        }
    }

    if (m_playcount > 0)
    {
        *state |= FMOD_EVENT_STATE_PLAYING;
    }

    if (m_loading > 0)
    {
        *state |= FMOD_EVENT_STATE_LOADING;
    }
    else
    {
        *state |= FMOD_EVENT_STATE_READY;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::setUserData(void *userdata)
{
    m_userdata = userdata;
    
    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *userdata = m_userdata;
    
    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventGroupI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
#endif
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventGroupI::getMemoryUsedImpl(MemoryTracker *tracker)
{
    LinkedListNode *node;

//    tracker->add(MEMTYPE_EVENTGROUPI, sizeof(*this));     // This is always pooled in EventProject and EventGroup (for child groups)

    if (m_name)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_name) + 1);
    }

    if (m_eventgroupmemory)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTGROUPI, m_numeventgroups * sizeof(EventGroupI));    // m_eventgroupmemory
    }

    if (m_eventgrouphead)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTGROUPI, sizeof(EventGroupI));    // m_eventgrouphead - This is alloced seperately on addGroup. It's never pooled

        for (node = m_eventgrouphead->getNext(); node != m_eventgrouphead; node = node->getNext())
        {
            EventGroupI *eventgroupi = (EventGroupI *)node;
            CHECK_RESULT(eventgroupi->getMemoryUsed(tracker));
        }
    }

    for (node = m_eventhead.getNext(); node != &m_eventhead; node = node->getNext())
    {
        EventI *eventi = (EventI *)node;
        CHECK_RESULT(eventi->getMemoryUsed(tracker));
    }

    for (node = m_userpropertyhead.getNext(); node != &m_userpropertyhead; node = node->getNext())
    {
        UserProperty *userproperty = (UserProperty *)node;
        CHECK_RESULT(userproperty->getMemoryUsed(tracker));
    }

    if (m_soundbank)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDBANKLIST, m_numsoundbanks * sizeof(SoundBank *));
    }

    if (m_bankentry_array)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDBANKLIST, m_numsoundbanks * sizeof(int *));

        for (int i=0; i < m_numsoundbanks; i++)
        {
            int *entries = m_bankentry_array[i];

            if (entries)
            {
                int numentries;
                for (numentries=0; entries[numentries] != -1; numentries++) ;
                numentries++;

                tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDBANKLIST, numentries * sizeof(int));
            }
        }
    }

    return FMOD_OK;
}

#endif


}
