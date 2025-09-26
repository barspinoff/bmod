/*
    fmod_eventcategoryi.cpp - Implementation of data-driven event category classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2006.
*/

#ifndef _FMOD_AUTOCLEANUP_H
#include "fmod_autocleanup.h"
#endif
#ifndef __FMOD_EVENTCATEGORYI_H__
#include "fmod_eventcategoryi.h"
#endif
#ifndef __FMOD_EVENTLAYER_H__
#include "fmod_eventlayer.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef _FMOD_CHANNELGROUPI_H
#include "fmod_channelgroupi.h"
#endif
#ifndef _FMOD_DSPI_H
#include "fmod_dspi.h"
#endif
#ifndef __FMOD_EVENTINSTANCEPOOL_H__
#include "fmod_eventinstancepool.h"
#endif

namespace FMOD
{


EventCategoryI::EventCategoryI()
{
    init();
}


FMOD_RESULT EventCategoryI::init()
{
    m_name         = 0;
    m_index        = 0;
    m_volume       = 1.0f;
    m_duckvolume   = 1.0f;
    m_pitch        = 0.0f;
    m_maxplaybacks = 0;
    m_playcount    = 0;
    m_flags        = 0;
    m_channelgroup = 0;
    m_categoryhead = 0;
    m_parentcategory = 0;
    m_userdata     = 0;

    m_eventhead.initNode();

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::init(EventCategoryI *that)
{
    if (that->m_name)
    {
        m_name = FMOD_strdup(that->m_name);
        if (!m_name)
        {
            return FMOD_ERR_MEMORY;
        }
    }
    else
    {
        m_name = 0;
    }
    m_index        = 0;
    m_volume       = that->m_volume;
    m_duckvolume   = that->m_duckvolume;
    m_pitch        = that->m_pitch;
    m_maxplaybacks = that->m_maxplaybacks;
    m_playcount    = 0;
    m_flags        = that->m_flags;
    m_channelgroup = 0;
    m_categoryhead = 0;
    m_parentcategory = that->m_parentcategory;

    m_eventhead.initNode();

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::release()
{
    FMOD_RESULT result;

    result = releaseDSPNetwork();
    if (result != FMOD_OK)
    {
        return result;
    }

    if (m_categoryhead)
    {
        LinkedListNode *node, *nextnode;

        for (node = m_categoryhead->getNext(); node != m_categoryhead; node = nextnode)
        {
            nextnode = node->getNext();

            result = ((EventCategoryI *)node)->release();
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        result = m_categoryhead->release();
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    if (m_name)
    {
        EventSystem_Memory_Free(m_name);
    }

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}


EventCategoryI *EventCategoryI::getCategoryPtr(const char *name)
{
    if (!name)
    {
        return 0;
    }

    if (m_categoryhead)
    {
        for (LinkedListNode *node = m_categoryhead->getNext(); node != m_categoryhead; node = node->getNext())
        {
            if (((EventCategoryI *)node)->m_name && !FMOD_stricmp(((EventCategoryI *)node)->m_name, name))
            {
                return (EventCategoryI *)node;
            }
        }
    }

    return 0;
}


FMOD_RESULT EventCategoryI::load(File *file, unsigned int fileversion, FMOD_EVENT_LOADINFO *loadinfo, EventCategoryI *parentcategory, const char *categorypath)
{
    FMOD_RESULT  result;
    unsigned int name_len, num_categories, category_count;
    char         thispath[MAX_CATEGORY_NAME_LEN];

    bool override = false;

    if (FMOD_MEMBER_EXISTS(loadinfo, override_category_vals))
    {
        override = loadinfo->override_category_vals ? true : false;
    }

    thispath[0] = 0;

    CHECK_RESULT(result = file->read(&name_len, 4, 1));

    if (!parentcategory)
    {
        // this is the master category, so skip the name
        CHECK_RESULT(result = file->seek(name_len, SEEK_CUR));
    }
    else
    {
        if (m_name)
        {
            EventSystem_Memory_Free(m_name);
        }
        m_name = (char *)EventSystem_Memory_Calloc(name_len);
        if (!m_name)
        {
            return FMOD_ERR_MEMORY;
        }
        CHECK_RESULT(result = file->read(m_name, 1, name_len));
    }

    float tmp_volume, tmp_pitch;
    CHECK_RESULT(result = file->read(&tmp_volume, 4, 1));
    CHECK_RESULT(result = file->read(&tmp_pitch, 4, 1));

    if(parentcategory || override)
    {
        // either this is not the master category, or we were told to override,
        // so we can set the volume and pitch
        CHECK_RESULT(setVolume(tmp_volume));
        CHECK_RESULT(setPitch(tmp_pitch));
    }

    if (fileversion >= 0x00290000)
    {
        unsigned int maxplaybacks_behavior;

        CHECK_RESULT(result = file->read(&m_maxplaybacks, 4, 1));
        CHECK_RESULT(result = file->read(&maxplaybacks_behavior, 4, 1));

        switch (maxplaybacks_behavior)
        {
        case 0:
            {
                m_flags |= EVENTCATEGORY_FLAGS_STEALOLDEST;
                break;
            }
        case 1:
            {
                m_flags |= EVENTCATEGORY_FLAGS_STEALNEWEST;
                break;
            }
        case 2:
            {
                m_flags |= EVENTCATEGORY_FLAGS_STEALQUIETEST;
                break;
            }
        case 3:
            {
                m_flags |= EVENTCATEGORY_FLAGS_STEALFAIL;
                break;
            }
        case 4:
            {
                m_flags |= EVENTCATEGORY_FLAGS_STEALFAILIFQUIETEST;
                break;
            }
        default:
            {
                m_flags |= EVENTCATEGORY_FLAGS_STEALOLDEST;
                break;
            }
        };
    }

    CHECK_RESULT(result = file->read(&num_categories, 4, 1));

    /*
        If there's not a "music" category yet and this is a "music" category then sling it in
    */
    if (!g_eventsystemi->m_musiccategory && m_name && !FMOD_strcmp(m_name, CATEGORY_NAME_MUSIC))
    {
        g_eventsystemi->m_musiccategory = this;
    }

    if (num_categories)
    {
        if (categorypath)
        {
            if (FMOD_strcmp(CATEGORY_NAME_MASTER, categorypath))
            {
                FMOD_strcpy(thispath, categorypath);
                FMOD_strcat(thispath, "/");
                FMOD_strcat(thispath, m_name);
            }
        }
    }

    for (category_count = 0; category_count < num_categories; category_count++)
    {
        EventCategoryI *category = EventSystem_Object_Alloc(EventCategoryI);
        if (!category)
        {
            return FMOD_ERR_MEMORY;
        }
        category->init();

        AutoRelease<EventCategoryI> category_cleanup(category);

        CHECK_RESULT(result = category->load(file, fileversion, loadinfo, this, thispath));

        if (!parentcategory)
        {
            /*
                Merge the newly loaded category hierarchy with the existing hierarchy
            */
            CHECK_RESULT(result = mergeCategory(category, override));

            if (category->getNext() == category)
            {
                category_cleanup.releasePtr();
                CHECK_RESULT(result = category->release());
            }
        }
        else
        {
            CHECK_RESULT(result = addCategory(category));
        }

        category_cleanup.releasePtr();
    }

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::mergeCategory(EventCategoryI *category, bool override)
{
    FMOD_RESULT result;
    EventCategoryI *existingcategory = 0;

    if (m_categoryhead)
    {
        for (LinkedListNode *oldnode = m_categoryhead->getNext(); oldnode != m_categoryhead; oldnode = oldnode->getNext())
        {
            if (!FMOD_stricmp(((EventCategoryI *)oldnode)->m_name, category->m_name))
            {
                existingcategory = (EventCategoryI *)oldnode;
                break;
            }
        }
    }

    if (existingcategory)
    {
        /*
            There's an existing category with this name
        */
        if (override)
        {
            CHECK_RESULT(existingcategory->setVolume(category->m_volume));
            CHECK_RESULT(existingcategory->setPitch(category->m_pitch));
        }

        /*
            Keep merging down the hierarchy
        */
        if (category->m_categoryhead)
        {
            LinkedListNode *node, *nextnode;

            for (node = category->m_categoryhead->getNext(); node != category->m_categoryhead; node = nextnode)
            {
                EventCategoryI *newcategory = (EventCategoryI *)node;

                nextnode = node->getNext();

                CHECK_RESULT(result = existingcategory->mergeCategory(newcategory, override));
            }
        }
    }
    else
    {
        /*
            No existing category with this name so this is a whole new branch of the hierarchy - link it in
        */
        category->removeNode();

        CHECK_RESULT(result = addCategory(category));

        category->createDSPNetwork(this);
    }

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::createDSPNetwork(EventCategoryI *parentcategory)
{
    FMOD_RESULT result = FMOD_OK;

    if (m_channelgroup)
    {
        return FMOD_OK;
    }

    if (m_name && !FMOD_strcmp(m_name, CATEGORY_NAME_MUSIC))
    {
        if (!g_eventsystemi->m_musicchannelgroup)
        {
            result = g_eventsystemi->m_system->createChannelGroup(CATEGORY_NAME_MUSIC, &m_channelgroup);
            g_eventsystemi->m_musicchannelgroup = m_channelgroup;
        }
    }
    else
    {
        result = g_eventsystemi->m_system->createChannelGroup(m_name, &m_channelgroup);
    }
    if (result != FMOD_OK)
    {
        return result;
    }

    /*
        If this is the second load of a "music" category then it won't create a new channelgroup
        here. This'll get thrown away anyway so skip all the following stuff
    */
    if (m_channelgroup)
    {
        if (parentcategory)
        {
            FMOD::ChannelGroup *parentgroup;

            if (parentcategory->m_name &&
                !FMOD_strcmp(parentcategory->m_name, CATEGORY_NAME_MUSIC))
            {
                parentgroup = g_eventsystemi->m_musicchannelgroup;
            }
            else
            {
                parentgroup = parentcategory->m_channelgroup;
            }

            result = parentgroup->addGroup(m_channelgroup);
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        /*
            Set volume so changes take effect in channelgroup
        */
        CHECK_RESULT(setVolume(m_volume));

        CHECK_RESULT(m_channelgroup->setPitch(OCTAVES_TO_LINEAR(m_pitch)));
    }

    if (m_categoryhead)
    {
        for (LinkedListNode *node = m_categoryhead->getNext(); node != m_categoryhead; node = node->getNext())
        {
            result = ((EventCategoryI *)node)->createDSPNetwork(this);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::releaseDSPNetwork()
{
    FMOD_RESULT result;

    if (m_categoryhead)
    {
        for (LinkedListNode *node = m_categoryhead->getNext(); node != m_categoryhead; node = node->getNext())
        {
            result = ((EventCategoryI *)node)->releaseDSPNetwork();
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    if (g_eventsystemi->m_musicchannelgroup == m_channelgroup)
    {
        g_eventsystemi->m_musicchannelgroup = 0;
    }

    if (m_channelgroup)
    {
        result = m_channelgroup->release();
        if (result != FMOD_OK)
        {
            return result;
        }

        m_channelgroup = 0;
    }

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::addCategory(EventCategoryI *category)
{
    FMOD_RESULT result;

    if (!category)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (m_categoryhead)
    {
        if (getCategoryPtr(category->m_name))
        {
            return FMOD_ERR_EVENT_NAMECONFLICT;
        }
    }
    else
    {
        /*
            No existing sub-categories, make a head node
        */
        m_categoryhead = EventSystem_Object_Alloc(EventCategoryI);
        if (!m_categoryhead)
        {
            return FMOD_ERR_MEMORY;
        }
        m_categoryhead->init();
    }

    /*
        And add this category to the list
    */
    category->addBefore(m_categoryhead);
    category->m_parentcategory = this;
    category->m_index = category->count() - 1;

	result = category->setMute(m_flags & EVENTCATEGORY_FLAGS_MUTED ? true : false);
    CHECK_RESULT(result);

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
FMOD_RESULT EventCategoryI::stealEvent(EventI *event)
{
    FMOD_RESULT result;

    if(m_maxplaybacks == 0)
    {
        /* special case - unlimited playbacks */
        return FMOD_OK;
    }

    if(m_playcount >= m_maxplaybacks)
    {
        unsigned int behaviour;
        behaviour = m_flags & EVENTCATEGORY_FLAGS_MAXPLAYBACKSBEHAVIOUR_MASK;

        if(behaviour == EVENTCATEGORY_FLAGS_STEALFAIL)
        {
            return FMOD_ERR_EVENT_FAILED;
        }

        unsigned int min_clock = 0xFFFFFFFF; /* 4gig should be high enough. */
        unsigned int max_clock = 0;
        float min_volume = 9999999.0f;
        EventI *steal_event = 0;
        LinkedListNode *projectnode;

        if (behaviour == EVENTCATEGORY_FLAGS_STEALFAILIFQUIETEST)
        {
            /* if no playing events are quieter than the supplied event,
             * we should fail
             */
            result = event->estimateAudibility(&min_volume);
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        /* scan all playing events in the system for ones in this category */
        for (projectnode = g_eventsystemi->m_eventprojecthead.getNext();
             projectnode != &g_eventsystemi->m_eventprojecthead;
             projectnode = projectnode->getNext())
        {
            EventProjectI *project = (EventProjectI *)projectnode;
            LinkedListNode *node;

            for (node = project->m_updatetimeparameter_head.getNext();
                 node != &project->m_updatetimeparameter_head;
                 node = node->getNext())
            {
                EventI *current = (EventI *)node->getData();

                if (current->get_categoryi() == this)
                {
                    switch (behaviour)
                    {
                        case EVENTCATEGORY_FLAGS_STEALNEWEST:
                        {
                            if (current->get_initialdspclock().mHi > max_clock)
                            {
                                steal_event = current;
                                max_clock = current->get_initialdspclock().mHi;
                            }
                            break;
                        }
                        case EVENTCATEGORY_FLAGS_STEALQUIETEST:
                        case EVENTCATEGORY_FLAGS_STEALFAILIFQUIETEST:
                        {
                            float volume;

                            /* EVENTCATEGORY_FLAGS_STEALFAILIFQUIETEST is
                            * differentiated by the initial value of min_volume
                            */
                            result = current->estimateAudibility(&volume); //getAudibility(&volume);    /* Estimate is used in EventGroup so use it here too. */
                            if (result != FMOD_OK)
                            {
                                return result;
                            }

                            if (volume < min_volume)
                            {
                                min_volume = volume;
                                steal_event = current;
                            }
                            break;
                        }
                        case EVENTCATEGORY_FLAGS_STEALOLDEST:
                        default:
                        {
                            if (current->get_initialdspclock().mHi < min_clock)
                            {
                                steal_event = current;
                                min_clock = current->get_initialdspclock().mHi;
                            }
                            break;
                        }
                    }
                }
            }
        }

        if (steal_event)
        {
            if (steal_event->get_eventcallback())
            {
                /*
                    Note: The user can return !FMOD_OK from this stolen callback to cancel the stealing of this
                          instance - in this case we just fail and bomb out immediately
                */
                CHECK_RESULT(steal_event->callEventCallback(FMOD_EVENT_CALLBACKTYPE_STOLEN, 0, 0));
            }

            result = steal_event->stop(true);
            if(result != FMOD_OK)
            {
                return result;
            }
        }
        else
        {
            /* couldn't find an event to steal */
            return FMOD_ERR_EVENT_FAILED;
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
FMOD_RESULT EventCategoryI::getInfo(int *index, char **name)
{
    if (index)
    {
        *index = m_index;
    }

    if (name)
    {
        *name = m_name;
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
FMOD_RESULT EventCategoryI::getCategory(const char *name, EventCategory **category)
{
    if (!name || !category || !m_categoryhead)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *category = 0;

    char *p = (char *)name;
    for (; *p && (*p != '/'); p++) ;

    for (LinkedListNode *node = m_categoryhead->getNext(); node != m_categoryhead; node = node->getNext())
    {
        if (((EventCategoryI *)node)->m_name && !FMOD_strnicmp(((EventCategoryI *)node)->m_name, name, (int)(p - name)))
        {
            if (((EventCategoryI *)node)->m_name[p - name] == 0)
            {
                if (*p)
                {
                    return ((EventCategoryI *)node)->getCategory(p + 1, category);
                }
                else
                {
                    *category = (EventCategoryI *)node;
                    return FMOD_OK;
                }
            }
        }
    }

    return FMOD_ERR_EVENT_NOTFOUND;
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
FMOD_RESULT EventCategoryI::getCategoryByIndex(int index, EventCategory **category)
{
    if (!category || !m_categoryhead)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *category = (EventCategoryI *)(m_categoryhead->getNodeByIndex(index));

    return *category ? FMOD_OK : FMOD_ERR_EVENT_NOTFOUND;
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
FMOD_RESULT EventCategoryI::getNumCategories(int *numcategories)
{
    if (!numcategories)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numcategories = m_categoryhead ? m_categoryhead->count() : 0;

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
FMOD_RESULT EventCategoryI::getParentCategory(EventCategory **category)
{
    if (!category)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *category = m_parentcategory;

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
FMOD_RESULT EventCategoryI::getEventByIndex(int index, FMOD_EVENT_MODE eventmode, Event **event)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    FMOD::LinkedListNode *node = m_eventhead.getNodeByIndex(index);
    if (!node)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    EventI *e = (EventI *) node->getData();
    if (e)
    {
        if (eventmode & FMOD_EVENT_INFOONLY)
        {
            CHECK_RESULT(g_eventsystemi->createEventHandle(e, event, eventmode));
            return FMOD_OK;
        }
        else
        {
            return e->get_eventgroupi()->getEventInstance(e, event, eventmode);
        }
    }

    return FMOD_ERR_EVENT_NOTFOUND;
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
FMOD_RESULT EventCategoryI::getNumEvents(int *numevents)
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
FMOD_RESULT EventCategoryI::stopAllEvents()
{
    LinkedListNode *current;

    if (m_categoryhead)
    {
        LinkedListNode *node, *nextnode;

        for (node = m_categoryhead->getNext(); node != m_categoryhead; node = nextnode)
        {
            nextnode = node->getNext();

            CHECK_RESULT(((EventCategoryI *)node)->stopAllEvents());
        }
    }

    for (current = m_eventhead.getNext(); current != &m_eventhead; current = current->getNext())
    {
        EventI *event = (EventI *)current->getData();
        int count;

        if (event->useInstancePool())
        {
            EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
            int                 numinstances  = pool->get_numinstances();
            EventI            **instancearray = pool->get_instancearray();

            for (int i=0; i < numinstances; i++)
            {
                if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    CHECK_RESULT(instancearray[i]->stop());
                }
            }
        }
        else
        {
            for (count = 0; count < event->get_numinstances(); count++)
            {
                if (event->get_instancearray()[count])
                {
                    event->get_instancearray()[count]->stop();
                }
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
FMOD_RESULT EventCategoryI::setVolume(float volume)
{
    FMOD_RESULT result;

    if (volume > 1.0f)
    {
        volume = 1.0f;
    }
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }

    m_volume = volume;

    if (m_channelgroup)
    {
        result = m_channelgroup->setVolume(m_volume * m_duckvolume);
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

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventCategoryI::getVolume(float *volume)
{
    if (!volume)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *volume = m_volume;

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::setDuckVolume(float duckvolume)
{
    if (duckvolume > 1.0f)
    {
        duckvolume = 1.0f;
    }
    if (duckvolume < 0.0f)
    {
        duckvolume = 0.0f;
    }

    m_duckvolume = duckvolume;

    /*
        Set volume so changes take effect in channelgroup
    */
    CHECK_RESULT(setVolume(m_volume));

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::getDuckVolume(float *duckvolume)
{
    if (!duckvolume)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *duckvolume = m_duckvolume;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]
    Sets the relative pitch of an event category in octaves.

	[PARAMETERS]
    'pitch'        Pitch level of the category.  0.0 = normal pitch (default).  -1 = one octave lower, 1 = one octave higher.
 
	[RETURN_VALUE]

	[REMARKS]
    An event can have several hardware/software voices playing under it at once so this function scales all relevant voice pitches for this event.<br>
    This function is not to be used unless needed for runtime reasons, as the sound designer will have set the appropriate event pitch level in the FMOD Designer tool.<br>    

	[SEE_ALSO]
]
*/
FMOD_RESULT EventCategoryI::setPitch(float pitch, FMOD_EVENT_PITCHUNITS units)
{
    FMOD_RESULT result;

    // Convert from specified units
    switch(units)
    {
    case FMOD_EVENT_PITCHUNITS_RAW:
        break;
    case FMOD_EVENT_PITCHUNITS_OCTAVES:
        pitch = pitch / PITCH_ENVELOPE_OCTAVE_RANGE;
        break;
    case FMOD_EVENT_PITCHUNITS_SEMITONES:
        pitch = pitch / (12 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    case FMOD_EVENT_PITCHUNITS_TONES:
        pitch = pitch / (6 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    default:
        break;
    }

    m_pitch = pitch;

    if (m_channelgroup)
    {
        result = m_channelgroup->setPitch(OCTAVES_TO_LINEAR(m_pitch));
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

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventCategoryI::getPitch(float *pitch, FMOD_EVENT_PITCHUNITS units)
{
    if (!pitch)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *pitch = m_pitch;

    // Convert to specified units
    switch(units)
    {
    case FMOD_EVENT_PITCHUNITS_RAW:
        break;
    case FMOD_EVENT_PITCHUNITS_OCTAVES:
        *pitch = *pitch * PITCH_ENVELOPE_OCTAVE_RANGE;
        break;
    case FMOD_EVENT_PITCHUNITS_SEMITONES:
        *pitch = *pitch * (12 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    case FMOD_EVENT_PITCHUNITS_TONES:
        *pitch = *pitch * (6 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    default:
        break;
    }

    return FMOD_OK;
}


FMOD_RESULT EventCategoryI::updateEventPauseState(bool paused, bool setflag)
{
    LinkedListNode *current;
    bool oldpaused = m_flags & EVENTCATEGORY_FLAGS_PAUSED ? true : false;

    if (setflag)
    {
        if (paused)
        {    
            m_flags |= EVENTCATEGORY_FLAGS_PAUSED;
        }
        else
        {
            m_flags &= ~EVENTCATEGORY_FLAGS_PAUSED;
        }
    }

    if (m_categoryhead)
    {
        LinkedListNode *node, *nextnode;

        for (node = m_categoryhead->getNext(); node != m_categoryhead; node = nextnode)
        {
            nextnode = node->getNext();

            CHECK_RESULT(((EventCategoryI *)node)->updateEventPauseState(paused, false));
        }
    }

    if (oldpaused == paused)
    {
        return FMOD_OK;
    }

    for (current = m_eventhead.getNext(); current != &m_eventhead; current = current->getNext())
    {
        EventI *event = (EventI *)current->getData();
        int count;

        if (event->useInstancePool())
        {
            EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
            int                 numinstances  = pool->get_numinstances();
            EventI            **instancearray = pool->get_instancearray();

            for (int i=0; i < numinstances; i++)
            {
                EventI *e = instancearray[i];

                if (e && (e->get_original() == event) && (e->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    if (!oldpaused && paused)
                    {
                        /*
                            If we're transitioning from paused to unpaused, bring m_lastdspclock up to date
                        */
                        FMOD_UINT64P dspclockMs;
                        CHECK_RESULT(e->getDSPClockMs(&dspclockMs));
                        e->set_lastdspclock(dspclockMs);
                    }
                    else 
                    {
                        /*
                            If we're transitioning from unpaused to paused, update elapsed time now so we don't miss any of the dspclocks
                            that have passed since the last EventSystem::update
                        */
                        CHECK_RESULT(e->updateElapsedTime());
                    }                
                }
            }
        }
        else
        {
            for (count = 0; count < event->get_numinstances(); count++)
            {
                EventI *e = event->get_instancearray()[count];

                if (e)
                {
                    if (!oldpaused && paused)
                    {
                        /*
                            If we're transitioning from paused to unpaused, bring m_lastdspclock up to date
                        */
                        FMOD_UINT64P dspclockMs;
                        CHECK_RESULT(e->getDSPClockMs(&dspclockMs));
                        e->set_lastdspclock(dspclockMs);
                    }
                    else 
                    {
                        /*
                            If we're transitioning from unpaused to paused, update elapsed time now so we don't miss any of the dspclocks
                            that have passed since the last EventSystem::update
                        */
                        CHECK_RESULT(e->updateElapsedTime());
                    }                
                }
            }
        }
    }

    return FMOD_OK;
}

bool EventCategoryI::isReallyPaused() const
{
    if (m_flags & EVENTCATEGORY_FLAGS_PAUSED)
    {
        return true;
    }

    // check all categories that contain this event
    EventCategoryI *category = m_parentcategory;
    while (category)
    {
        if (category->m_flags & EVENTCATEGORY_FLAGS_PAUSED)
        {
            return true;
        }

        category = category->m_parentcategory;
    }

    return false;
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
FMOD_RESULT EventCategoryI::setPaused(bool paused)
{
    FMOD_RESULT result = FMOD_OK;
    EventCategoryI *parent = m_parentcategory;

    if (m_channelgroup)
    {
        result = m_channelgroup->setPaused(paused);
    }

    if (paused)
    {
        m_flags |= EVENTCATEGORY_FLAGS_PAUSED;
    }
    else
    {
        m_flags &= ~EVENTCATEGORY_FLAGS_PAUSED;
    }

    return updateEventPauseState(paused);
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
FMOD_RESULT EventCategoryI::getPaused(bool *paused)
{
    if (!paused)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *paused = m_flags & EVENTCATEGORY_FLAGS_PAUSED ? true : false;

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
FMOD_RESULT EventCategoryI::setMute(bool mute)
{
    FMOD_RESULT result = FMOD_OK;

    if (m_channelgroup)
    {
        result = m_channelgroup->setMute(mute);
    }

    if (mute)
    {
        m_flags |= EVENTCATEGORY_FLAGS_MUTED;
    }
    else
    {
        m_flags &= ~EVENTCATEGORY_FLAGS_MUTED;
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
FMOD_RESULT EventCategoryI::getMute(bool *mute)
{
    if (!mute)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *mute = m_flags & EVENTCATEGORY_FLAGS_MUTED ? true : false;
    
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
FMOD_RESULT EventCategoryI::getChannelGroup(ChannelGroup **channelgroup)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *channelgroup = m_channelgroup;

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
FMOD_RESULT EventCategoryI::setUserData(void *userdata)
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
FMOD_RESULT EventCategoryI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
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
FMOD_RESULT EventCategoryI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *userdata = m_userdata;
    
    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventCategoryI::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTCATEGORY, sizeof(*this));

    if (m_name)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_name) + 1);
    }

    if (m_channelgroup)
    {
        ChannelGroupI *channelgroupi = (ChannelGroupI *)m_channelgroup;
        CHECK_RESULT(channelgroupi->getMemoryUsed(tracker));
    }

    if (m_categoryhead)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTCATEGORY, sizeof(*m_categoryhead));

        for (LinkedListNode *node = m_categoryhead->getNext(); node != m_categoryhead; node = node->getNext())
        {
            EventCategoryI *eventcategoryi = (EventCategoryI *)node;
            CHECK_RESULT(eventcategoryi->getMemoryUsed(tracker));
        }
    }

    return FMOD_OK;
}

#endif


}
