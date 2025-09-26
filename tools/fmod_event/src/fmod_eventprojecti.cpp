/*
    fmod_eventprojecti.cpp
    Copyright (c), Firelight Technologies Pty, Ltd. 2006.
*/

#include "fmod_autocleanup.h"
#include "fmod_eventprojecti.h"
#include "fmod_eventgroupi.h"
#include "fmod_eventsystemi.h"
#include "fmod_musicsystemi.h"
#include "fmod_compositionentities.h"
#include "fmod_eventi.h"
#include "fmod_eventsound.h"
#include "fmod_soundbank.h"
#include "fmod_simplemempool.h"
#include "fmod_eventinstancepool.h"

#include <string.h>

namespace FMOD
{

const int MAX_NUMSUBSOUNDS = 10000;

Bundle::Bundle()
{
    m_event           = 0;
    m_numevents       = 0;
    m_soundbank       = 0;
    m_numsoundbanks   = 0;
    m_bankentry_array = 0;
    m_eventgroup      = 0;
    m_numeventgroups  = 0;
}


FMOD_RESULT Bundle::init(EventI **eventarray, int numevents)
{
    int i, j;

    if (!eventarray || (numevents <= 0))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    m_event     = eventarray;
    m_numevents = numevents;

    /*
        Make an array of eventgroups that the specified events reside in
    */
    {
        const int MAX_EVENTGROUPS = 100;

        EventGroupI *group[MAX_EVENTGROUPS];
        int          numgroups = 0;

        FMOD_memset(group, 0, sizeof(EventGroupI *) * MAX_EVENTGROUPS);

        for (i=0; i < m_numevents; i++)
        {
            EventI *e = m_event[i];

            for (j=0; j < numgroups; j++)
            {
                if (group[j] == e->get_eventgroupi())
                {
                    break;
                }
            }
            if (j >= numgroups)
            {
                group[numgroups++] = e->get_eventgroupi();
            }
        }

        m_numeventgroups = numgroups;
        m_eventgroup     = (EventGroupI **)FMOD_Memory_Alloc(m_numeventgroups * sizeof(EventGroupI *));
        if (!m_eventgroup)
        {
            return FMOD_ERR_MEMORY;
        }

        FMOD_memcpy(m_eventgroup, group, sizeof(EventGroupI *) * m_numeventgroups);
    }

    EventProjectI *project = m_eventgroup[0]->m_project;

    /*
        Alloc an array for pointers to all used soundbanks. Don't know how many banks will be referenced by
        the specified events so alloc enough room for as many banks as there are in this project
    */
    m_numsoundbanks = 0;

    m_soundbank = (SoundBank **)FMOD_Memory_Calloc(project->m_soundbankhead.count() * sizeof(SoundBank *));
    if (!m_soundbank)
    {
        return FMOD_ERR_MEMORY;
    }
    m_bankentry_array = (int **)FMOD_Memory_Calloc(project->m_soundbankhead.count() * sizeof(int *));
    if (!m_bankentry_array)
    {
        return FMOD_ERR_MEMORY;
    }

    /*
        Make an unoptimised entry array for each bank. This array will be numsubsounds in size and each entry 
        in it will be non-zero if that subsound is referenced by the specified events
    */
    for (int event_index=0; event_index < m_numevents; event_index++)
    {
        EventI *e = m_event[event_index];

        for (int bank_index=0; bank_index < e->get_numsoundbanks(); bank_index++)
        {
            SoundBank *soundbank = e->get_soundbank()[bank_index];
            int existingbank_index;

            /*
                Sample banks only
            */
            if (soundbank->m_mode & FMOD_CREATESTREAM)
            {
                continue;
            }

            /*
                Have we already come across this bank before?
            */
            for (existingbank_index=0; existingbank_index < m_numsoundbanks; existingbank_index++)
            {
                if (m_soundbank[existingbank_index] == soundbank)
                {
                    break;
                }
            }
            if (existingbank_index >= m_numsoundbanks)
            {
                /*
                    No, create a reference to this bank
                */
                m_soundbank[m_numsoundbanks] = soundbank;

                /*
                    Don't know how many subsounds in this bank (soundbank->m_numsubsounds) because it may not be loaded yet
                */
                m_bankentry_array[m_numsoundbanks] = (int *)FMOD_Memory_Calloc(MAX_NUMSUBSOUNDS * sizeof(int));
                if (!m_bankentry_array[m_numsoundbanks])
                {
                    return FMOD_ERR_MEMORY;
                }

                m_numsoundbanks++;
            }

            /*
                Merge this event's entry array for this bank into the bundle's entry array for this bank
            */
            int *src_bankentry_array = e->get_bankentry_array()[bank_index];
            int *dst_bankentry_array = m_bankentry_array[existingbank_index];

            for (int entryindex=0; src_bankentry_array[entryindex] != -1; entryindex++)
            {
                dst_bankentry_array[src_bankentry_array[entryindex]]++;
            }
        }
    }

    /*
        Make an optimised entry array for each bank. This array will contain subsound indices for each subsound
        referenced by the specified events
    */
    for (i=0; i < m_numsoundbanks; i++)
    {
        /*
            Count how many entries in this bank
        */
        int  final_numentries = 0;
        int *bankentry_array = m_bankentry_array[i];

        //AJS should store the maximum subsound entry encountered so we do't have to iterate the whole 10000 every time
        for (j=0; j < MAX_NUMSUBSOUNDS; j++)
        {
            if (bankentry_array[j])
            {
                final_numentries++;
            }
        }

        /*
            Alloc an array of entries of just the right size
        */
        int *final_bankentry_array = (int *)FMOD_Memory_Calloc((final_numentries + 1) * sizeof(int));
        if (!final_bankentry_array)
        {
            return FMOD_ERR_MEMORY;
        }

        /*
            Fill the array with nice, sequential entries
        */
        int entry_index = 0;

        for (j=0; j < MAX_NUMSUBSOUNDS; j++)
        {
            if (bankentry_array[j])
            {
                final_bankentry_array[entry_index++] = j;
            }
        }

        /*
            Terminate the entry list
        */
        final_bankentry_array[entry_index] = -1;

        /*
            Free the temp entry array and replace it with the final, optimised entry array
        */
        FMOD_Memory_Free(bankentry_array);
        m_bankentry_array[i] = final_bankentry_array;
    }

    return FMOD_OK;
}


FMOD_RESULT Bundle::release()
{
    if (m_event)
    {
        FMOD_Memory_Free(m_event);
    }

    if (m_soundbank)
    {
        FMOD_Memory_Free(m_soundbank);
    }

    if (m_bankentry_array)
    {
        for (int i=0; i < m_numsoundbanks; i++)
        {
            if (m_bankentry_array[i])
            {
                FMOD_Memory_Free(m_bankentry_array[i]);
            }
        }

        FMOD_Memory_Free(m_bankentry_array);
    }

    if (m_eventgroup)
    {
        FMOD_Memory_Free(m_eventgroup);
    }

    FMOD_Memory_Free(this);

    return FMOD_OK;
}


FMOD_RESULT Bundle::duplicate(Bundle **bundle)
{
    FMOD_RESULT result = FMOD_OK;

    Bundle *that = FMOD_Object_Alloc(Bundle);
    if (!that)
    {
        return FMOD_ERR_MEMORY;
    }

    that->m_event           = 0;
    that->m_numevents       = m_numevents;
    that->m_soundbank       = 0;
    that->m_numsoundbanks   = m_numsoundbanks;
    that->m_bankentry_array = 0;
    that->m_eventgroup      = 0;
    that->m_numeventgroups  = m_numeventgroups;

    if (m_event)
    {
        that->m_event = (EventI **)FMOD_Memory_Calloc(m_numevents * sizeof(EventI *));
        if (!that->m_event)
        {
            result = FMOD_ERR_MEMORY;
            goto ERROR;
        }

        FMOD_memcpy(that->m_event, m_event, m_numevents * sizeof(EventI *));
    }

    if (m_soundbank)
    {
        that->m_soundbank = (SoundBank **)FMOD_Memory_Calloc(m_numsoundbanks * sizeof(SoundBank *));
        if (!that->m_soundbank)
        {
            result = FMOD_ERR_MEMORY;
            goto ERROR;
        }

        FMOD_memcpy(that->m_soundbank, m_soundbank, m_numsoundbanks * sizeof(SoundBank *));
    }

    if (m_bankentry_array)
    {
        that->m_bankentry_array = (int **)FMOD_Memory_Calloc(m_numsoundbanks * sizeof(int *));
        if (!that->m_bankentry_array)
        {
            result = FMOD_ERR_MEMORY;
            goto ERROR;
        }

        int i;
        for (i=0; i < m_numsoundbanks; i++)
        {
            if (m_bankentry_array[i])
            {
                /*
                    Count how many entries for this bank
                */
                int *bankentries = m_bankentry_array[i];
                int  numentries;
                for (numentries=0; bankentries[numentries] != -1; numentries++) ;
                numentries++;

                that->m_bankentry_array[i] = (int *)FMOD_Memory_Calloc(numentries * sizeof(int));
                if (!that->m_bankentry_array[i])
                {
                    result = FMOD_ERR_MEMORY;
                    goto ERROR;
                }

                FMOD_memcpy(that->m_bankentry_array[i], m_bankentry_array[i], numentries * sizeof(int));
            }
        }
    }

    if (m_eventgroup)
    {
        that->m_eventgroup = (EventGroupI **)FMOD_Memory_Calloc(m_numeventgroups * sizeof(EventGroupI *));
        if (!that->m_eventgroup)
        {
            result = FMOD_ERR_MEMORY;
            goto ERROR;
        }

        FMOD_memcpy(that->m_eventgroup, m_eventgroup, m_numeventgroups * sizeof(EventGroupI *));
    }

    *bundle = that;

    return FMOD_OK;

ERROR:
    that->release();
    return result;
}


//=========================================================================


EventProjectI::EventProjectI()
{
    init();
}


FMOD_RESULT EventProjectI::init()
{
    int count;
    
    m_name                     = 0;
    m_hasmusicdata             = false;
    m_flags                    = 0;
    m_numevents                = 0;
    m_numeventgroups           = 0;
    m_eventtable               = 0;
    m_instancepool             = 0;
    m_sounddef_pool            = 0;
    m_soundbankmemory          = 0;
    m_sizeof_soundbankmemory   = 0;
    m_eventgroupmemory         = 0;
    m_sizeof_eventgroupmemory  = 0;
    m_sounddefmemory           = 0;
    m_sizeof_sounddefmemory    = 0;
    m_sounddefdefmemory        = 0;
    m_sizeof_sounddefdefmemory = 0;
    m_userdata                 = 0;
    m_eventsystem              = 0;
    m_id                       = 0;
    m_mempool                  = 0;
    m_languagebuffer           = 0;
    m_currentlanguage          = 0;
    m_primarylanguage          = 0;
    for (count = 0; count < EVENTPROJECT_MAX_LANGUAGES; count++)
    {
        m_language[count] = 0;
    }

    m_updatetimeparameter_head.initNode();

    return FMOD_OK;
}


EventI *EventProjectI::getEventPtr(const char *name)
{
    if (!name)
    {
        return 0;
    }

    char *eventname = (char *)name;

    int i;
    for (i = FMOD_strlen(eventname) - 1; (i > 0) && (eventname[i] != '/'); i--) ;
    if (i)
    {
        eventname[i] = 0;
        eventname = eventname + i + 1;

        EventGroupI *group = getGroupPtr(name);
        if (group)
        {
            FMOD_RESULT result;
            EventI *e;
            
            result = group->getEventPtr(eventname, &e, 0);
            if (result != FMOD_OK)
            {
                return 0;
            }

            return e;
        }
    }

    return 0;
}


EventGroupI *EventProjectI::getGroupPtr(const char *name)
{
    if (!name)
    {
        return 0;
    }

    name = name + ((name[0] == '/') ? 1 : 0);
    char *p = (char *)name;
    for (; *p && (*p != '/'); p++) ;

    for (LinkedListNode *node = m_eventgrouphead.getNext(); node != &m_eventgrouphead; node = node->getNext())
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


EventGroupI *EventProjectI::getGroupPtrFromIDPath(char *path)
{
    if (!path)
    {
        return 0;
    }

    path = path + ((path[0] == '/') ? 1 : 0);

    EventGroupI *group = 0;

    do
    {
        char *next_group = path;

        for (; *next_group && (*next_group != '/'); ++next_group) ;
        if(*next_group)
        {
            *next_group = 0;
            ++next_group;
        }

        int group_index = FMOD_atoi(path);
        if(group_index < 0)
        {
            return 0;
        }

        if(group)
        {
            group = (EventGroupI *)group->m_eventgrouphead->getNodeByIndex(group_index);
        }
        else
        {
            group = (EventGroupI *)m_eventgrouphead.getNodeByIndex(group_index);
        }

        path = next_group;
    } while(group && *path);

    return group;
}


FMOD_RESULT EventProjectI::createEventTable(unsigned int numevents, EventGroupI *group)
{
    FMOD_RESULT result;

    if (!group)
    {
        m_numevents  = 0;
        m_eventtable = (EventI **)EventSystem_Memory_Calloc(sizeof(EventI *) * numevents);
        if (!m_eventtable)
        {
            return FMOD_ERR_MEMORY;
        }

        for (LinkedListNode *node = m_eventgrouphead.getNext(); node != &m_eventgrouphead; node = node->getNext())
        {
            result = createEventTable(0, (EventGroupI *)node);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }
    else
    {
        for (LinkedListNode *eventnode = group->m_eventhead.getNext(); eventnode != &group->m_eventhead; eventnode = eventnode->getNext())
        {
            m_eventtable[m_numevents] = (EventI *)eventnode;
            m_eventtable[m_numevents]->set_projectid(m_numevents);
            m_numevents++;
        }

        if (group->m_eventgrouphead)
        {
            for (LinkedListNode *node = group->m_eventgrouphead->getNext(); node != group->m_eventgrouphead; node = node->getNext())
            {
                result = createEventTable(0, (EventGroupI *)node);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventProjectI::createInstancePool(unsigned int numinstances)
{
    if (m_instancepool)
    {
        return FMOD_ERR_INITIALIZED;
    }

    if (numinstances > 50000)   // Assume a number greater than this is a mistake
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    m_instancepool = FMOD_Object_Alloc(EventInstancePool);
    if (!m_instancepool)
    {
        return FMOD_ERR_MEMORY;
    }

    CHECK_RESULT(m_instancepool->init(numinstances));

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
FMOD_RESULT EventProjectI::addLSDGroup(EventGroupI **eventgrouparray, int &num_added_groups, EventGroupI *eventgroup, EventI **eventarray, int sizeof_eventarray, int &num_added_events)
{
    /*
        Add child groups
    */
    if (eventgroup->m_eventgrouphead)
    {
        for (LinkedListNode *node = eventgroup->m_eventgrouphead->getNext(); node != eventgroup->m_eventgrouphead; node = node->getNext())
        {
            CHECK_RESULT(addLSDGroup(eventgrouparray, num_added_groups, (EventGroupI *)node, eventarray, sizeof_eventarray, num_added_events));
        }
    }

    /*
        Add this group if it hasn't already been added
    */
    int groupindex;
    for (groupindex=0; groupindex < num_added_groups; groupindex++)
    {
        if (eventgrouparray[groupindex] == eventgroup)
        {
            break;
        }
    }
    if (groupindex == num_added_groups)
    {
        eventgrouparray[num_added_groups++] = eventgroup;

        /*
            Add events in this group to event array
        */
        for (LinkedListNode *node = eventgroup->m_eventhead.getNext(); node != &eventgroup->m_eventhead; node = node->getNext())
        {
            eventarray[num_added_events++] = (EventI *)node;
            if (num_added_events >= sizeof_eventarray)
            {
                return FMOD_ERR_MEMORY;
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventProjectI::getSoundDef(const char *sounddefname, SoundDef **sounddef)
{
    if (!sounddefname || !sounddef)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *sounddef = 0;

    for (LinkedListNode *node = m_sounddefhead.getNext(); node != &m_sounddefhead; node = node->getNext())
    {
        if (!FMOD_stricmp(((SoundDef *)node)->m_name, sounddefname))
        {
            *sounddef = (SoundDef *)node;
            return FMOD_OK;
        }
    }

    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventProjectI::releaseSoundDefs()
{
    LinkedListNode *node, *next;

    for (node = m_sounddefhead.getNext(); node != &m_sounddefhead; node = next)
    {
        next = node->getNext();
        SoundDef *sounddef = (SoundDef *)node;
        sounddef->removeNode();
        CHECK_RESULT(sounddef->release(false));
    }

    return FMOD_OK;
}


FMOD_RESULT EventProjectI::dereferenceSoundname(int fileversion, EventSound *eventsound)
{
    bool found = false;

    if (fileversion >= 0x00270000)
    {
        /*
            Dereference by index. If we wrap around to the sounddef list head then the index was too large.
        */
        SoundDef *s = (SoundDef *)m_sounddefhead.getNext();

        for (int i=0; (s != &m_sounddefhead) && (i < (FMOD_SINT_NATIVE)eventsound->m_def->m_sounddef); s = (SoundDef *)s->getNext(), i++) ;

        if (s == &m_sounddefhead)
        {
            return FMOD_ERR_INVALID_PARAM;
        }

        eventsound->m_def->m_sounddef = s;
    }
    else
    {
        /*
            Dereference by name
        */
        for (LinkedListNode *sounddef_node = m_sounddefhead.getNext(); sounddef_node != &m_sounddefhead; sounddef_node = sounddef_node->getNext())
        {
            SoundDef *sounddef = (SoundDef *)sounddef_node;

            if (!FMOD_stricmp((char *)eventsound->m_def->m_sounddef, sounddef->m_name))
            {
                EventSystem_Memory_Free((char *)eventsound->m_def->m_sounddef);
                eventsound->m_def->m_sounddef = sounddef;
                found = true;
                break;
            }
        }

        if (!found)
        {
            return FMOD_ERR_INVALID_PARAM;
        }
    }

    /*
        Set sample accurate flag for events that need it
    */
    eventsound->m_eventi->setSampleAccurate(eventsound->needsSampleAccurate() || eventsound->m_eventi->isSampleAccurate());

    return FMOD_OK;
}


FMOD_RESULT EventProjectI::dereferenceSoundnames(int fileversion, EventGroupI *eventgroupi)
{
    LinkedListNode *eventgroup_node, *event_node;

    if (eventgroupi->m_eventgrouphead)
    {
        for (eventgroup_node = eventgroupi->m_eventgrouphead->getNext(); eventgroup_node != eventgroupi->m_eventgrouphead; eventgroup_node = eventgroup_node->getNext())
        {
            CHECK_RESULT(dereferenceSoundnames(fileversion, (EventGroupI *)eventgroup_node));
        }
    }

    for (event_node = eventgroupi->m_eventhead.getNext(); event_node != &eventgroupi->m_eventhead; event_node = event_node->getNext())
    {
        EventI *eventi = (EventI *)event_node;
        CHECK_RESULT(eventi->get_impl()->dereferenceSoundnames(fileversion));
    }

    return FMOD_OK;
}


FMOD_RESULT EventProjectI::getSoundbank(const char *soundbankname, SoundBank **soundbank)
{
    if (!soundbankname || !soundbank)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *soundbank = 0;

    for (LinkedListNode *node = m_soundbankhead.getNext(); node != &m_soundbankhead; node = node->getNext())
    {
        if (!FMOD_stricmp(((SoundBank *)node)->m_name, soundbankname))
        {
            *soundbank = (SoundBank *)node;
            return FMOD_OK;
        }
    }

    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventProjectI::getSoundbankByIndex(const unsigned int index, SoundBank **soundbank) const
{
    if (!soundbank)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *soundbank = (SoundBank *)m_soundbankhead.getNodeByIndex((int)index);

    return (*soundbank) ? FMOD_OK : FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventProjectI::releaseSoundBanks()
{
    LinkedListNode *node;

    for (node = m_soundbankhead.getNext(); node != &m_soundbankhead; )
    {
        SoundBank *soundbank = (SoundBank *)node;
        node = node->getNext();
        soundbank->removeNode();
        CHECK_RESULT(soundbank->release(m_mempool, false));
    }
    return FMOD_OK;
}


FMOD_RESULT EventProjectI::getLanguageIndex(const char *language, int *index)
{
    int count;
    
    if (!index)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    
    *index = m_primarylanguage; /* If language not found, revert to primary language. */
    
    for (count = 0; count < m_numlanguages; count++)
    {
        if (m_language[count] && !FMOD_strnicmp(m_language[count], language, FMOD_STRING_MAXNAMELEN))
        {
            *index = count;
            break;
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
FMOD_RESULT EventProjectI::release()
{
    FMOD_RESULT     result;
    LinkedListNode *next = 0, *node;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventProjectI::release", "[%s]\n", m_name));
    FLOG_INDENT(4);

    if (m_instancepool)
    {
        result = m_instancepool->release();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
        m_instancepool = 0;
    }

    for (node = m_eventgrouphead.getNext(); node != &m_eventgrouphead; node = next)
    {
        EventGroupI *g = (EventGroupI *)node;
        next = node->getNext();
        result = g->release(m_mempool, false);
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
    }

    if (m_name)
    {
        EventMemPool_free(m_mempool, m_name);
    }

    if (m_eventtable)
    {
        EventSystem_Memory_Free(m_eventtable);
    }

    result = releaseSoundDefs();
    if (result != FMOD_OK)
    {
        FLOG_INDENT(-4);
        return result;
    }

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    if(m_hasmusicdata)
    {
        // reset the music system so it doesn't try to use nonexistent data
        // this should be ok, as only one project can have music data at the moment
        result = g_eventsystemi->m_musicsystem->reset();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }

        // release music data
	    result = CoreLinkRepository::releaseRepository();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
        result = CoreCueRepository::releaseRepository();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
	    result = CoreParameterRepository::releaseRepository();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
	    result = CoreSceneRepository::releaseRepository();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
	    result = CoreThemeRepository::releaseRepository();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
		result = CoreTimelineRepository::releaseRepository();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }
	    result = CoreSegmentRepository::releaseRepository();
        if (result != FMOD_OK)
        {
            FLOG_INDENT(-4);
            return result;
        }

        if (Composition_GetCoreFactory())
        {
            EventSystem_Memory_Free(Composition_GetCoreFactory());
            Composition_SetCoreFactory(0);
        }

        g_eventsystemi->m_musicsystem->close();

        g_eventsystemi->m_hasmusicdata = false;
    }
    #endif

    result = releaseSoundBanks();
    if (result != FMOD_OK)
    {
        FLOG_INDENT(-4);
        return result;
    }

    if (m_soundbankmemory)
    {
        EventSystem_Memory_Free(m_soundbankmemory);
    }

    if (m_eventgroupmemory)
    {
        EventSystem_Memory_Free(m_eventgroupmemory);
    }

    if (m_sounddefmemory)
    {
        EventSystem_Memory_Free(m_sounddefmemory);
    }

    if (m_sounddefdefmemory)
    {
        EventSystem_Memory_Free(m_sounddefdefmemory);
    }
    
    if (m_languagebuffer)
    {
        EventSystem_Memory_Free(m_languagebuffer);
    }

    if (m_sounddef_pool)
    {
        m_sounddef_pool->release();
    }

    for (node = m_eventsystem->m_reverbdefhead.getNext(); node != &m_eventsystem->m_reverbdefhead; node = next)
    {
        ReverbDef *eventreverb = (ReverbDef *)node;

        next = node->getNext();

        if (eventreverb->m_eventproject == this)
        {
            eventreverb->release();
        }
    }

    CHECK_RESULT(m_envelopepoint_repository.close());
    CHECK_RESULT(m_string_repository.close());

    g_eventsystemi->m_num_loadedevents -= m_numevents;

    removeNode();

    EventMemPool* pool = m_mempool;
    EventMemPool_free(pool, this);

    pool->release();

    result = g_eventsystemi->rebuildEventTable(g_eventsystemi->m_num_eventtable_entries, g_eventsystemi->m_num_loadedevents);
    if (result != FMOD_OK)
    {
        FLOG_INDENT(-4);
        return result;
    }

    FLOG_INDENT(-4);
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventProjectI::release", "done\n"));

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
FMOD_RESULT EventProjectI::getInfo(FMOD_EVENT_PROJECTINFO *info)
{
    int count, count2;

    if (!info || info->maxwavebanks > 1000 || (info->maxwavebanks && !info->wavebankinfo) || (!info->maxwavebanks && info->wavebankinfo))
    {
        return FMOD_ERR_INVALID_PARAM;  /* Just in case they didnt FMOD_memset the struct. */
    }

    FMOD_strncpy(info->name, m_name, 256);
    info->index = g_eventsystemi->m_eventprojecthead.getNodeIndex(this);

    if (info->maxwavebanks && info->wavebankinfo)
    {
        LinkedListNode *node = m_soundbankhead.getNext();
        
        for (count = 0; node != &m_soundbankhead && count < info->maxwavebanks; node = node->getNext())
        {
            SoundBank *soundbank = (SoundBank *)node;
            CHECK_RESULT(soundbank->getInfo(&info->wavebankinfo[count]));
            count++;
        }
    }

    count = 0;
    {
        LinkedListNode *node;

        for (node = m_updatetimeparameter_head.getNext(); node != &m_updatetimeparameter_head; node = node->getNext())
        {
            EventI *eventi = (EventI *)node->getData();

            if (info->playingevents && count < info->numplayingevents)
            {
                info->playingevents[count] = (FMOD_EVENT *)eventi->get_usereventhandle();
            }
            count++;
        }
    }
    info->numplayingevents  = count;
    info->numevents         = m_numevents;    
    info->maxwavebanks      = m_soundbankhead.count();
    
    info->numinstances = 0;
    for (count2 = 0; count2 < (int)m_numevents; count2++)
    {
        info->numinstances += m_eventtable[count2]->get_numinstances();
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
FMOD_RESULT EventProjectI::getGroup(const char *name, bool cacheevents, EventGroup **group)
{
    FMOD_RESULT result;

    if (!name || !group)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *group = 0;

    char *groupname = (char *)name;
    if (*groupname == '/')
    {
        groupname++;
    }
    char *p = (char *)groupname;
    for (; *p && (*p != '/'); p++) ;

    for (LinkedListNode *node = m_eventgrouphead.getNext(); node != &m_eventgrouphead; node = node->getNext())
    {
        if (((EventGroupI *)node)->m_name && !FMOD_strnicmp(((EventGroupI *)node)->m_name, groupname, (int)(p - groupname)))
        {
            if (((EventGroupI *)node)->m_name[p - groupname] == 0)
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
FMOD_RESULT EventProjectI::getGroupByIndex(int index, bool cacheevents, EventGroup **group)
{
    FMOD_RESULT result;

    if (!group)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *group = 0;

    if (m_eventgrouphead.count())
    {
        *group = (EventGroupI *)m_eventgrouphead.getNodeByIndex(index);

        if (*group && cacheevents)
        {
            result = ((EventGroupI *)(*group))->createInstances(0);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    return *group ? FMOD_OK : FMOD_ERR_EVENT_NOTFOUND;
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
FMOD_RESULT EventProjectI::getNumGroups(int *numgroups)
{
    if (!numgroups)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numgroups = m_eventgrouphead.count();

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
FMOD_RESULT EventProjectI::getEvent(const char *name, FMOD_EVENT_MODE eventmode, Event **event)
{
    EventGroup *group;
    char        tmpname[1024];
    int         i;

    if (!name || !event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *event = 0;

    int namelen = FMOD_strlen(name);
    if (!name || namelen > 1023)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    FMOD_strcpy(tmpname, name);
    for (i=namelen - 1; i && (tmpname[i] != '/'); i--) ;
    if (!i)
    {
        return FMOD_ERR_EVENT_NOTFOUND;
    }

    tmpname[i] = 0;
    char *eventname = &tmpname[i + 1];

    FMOD_RESULT result = getGroup(tmpname, false, &group);
    if (result != FMOD_OK)
    {
        return result;
    }

    result = group->getEvent(eventname, eventmode, event);
    if (result != FMOD_OK)
    {
        return result;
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
FMOD_RESULT EventProjectI::getEventByProjectID(unsigned int projectid, FMOD_EVENT_MODE mode, Event **event)
{
    if (!event || (projectid >= m_numevents))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    EventI *e = m_eventtable[projectid];

    if (mode & FMOD_EVENT_INFOONLY)
    {
        return g_eventsystemi->createEventHandle(e, event, mode);
    }

    return e->get_eventgroupi()->getEventInstance(e, event, mode);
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
FMOD_RESULT EventProjectI::getNumEvents(int *numevents)
{
    if (!numevents)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numevents = m_numevents;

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
FMOD_RESULT EventProjectI::loadSampleData(int *eventid_array, int sizeof_eventid_array, char **groupname_array, int sizeof_groupname_array, FMOD_EVENT_MODE eventmode)
{
    int i, j, actualnumevents = 0;

    if ((sizeof_eventid_array && !eventid_array) || (sizeof_groupname_array && !groupname_array) || (!sizeof_eventid_array && !sizeof_groupname_array))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (sizeof_eventid_array)
    {
        for (i=0; i < sizeof_eventid_array; i++)
        {
            if (eventid_array[i] >= (int)m_numevents)
            {
                return FMOD_ERR_INVALID_PARAM;
            }
        }
    }

    if (sizeof_groupname_array)
    {
        for (i=0; i < sizeof_groupname_array; i++)
        {
            if (!groupname_array[i])
            {
                return FMOD_ERR_INVALID_PARAM;
            }
        }
    }

    /*
        Alloc space for the maximum number of groups
    */
    EventGroupI **eventgrouparray = (EventGroupI **)FMOD_Memory_Calloc(m_numeventgroups * sizeof(EventGroupI *));
    if (!eventgrouparray)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoFree af_eventgrouparray(eventgrouparray);

    int num_added_groups = 0;

    for (i=0; i < sizeof_groupname_array; i++)
    {
        EventGroupI *eg;
        CHECK_RESULT(getGroup(groupname_array[i], false, (EventGroup **)&eg));
        CHECK_RESULT(addLSDGroup(eventgrouparray, num_added_groups, eg, (EventI **)m_eventsystem->m_grouptempbuffer, m_eventsystem->m_grouptempbuffersize, actualnumevents));
    }

    /*
        Make an array of pointers to EventI's that aren't already loaded. Alloc enough space for all the events
        in specified groups (groupname_array) and also specified events (eventid_array).
    */
    EventI **eventarray = (EventI **)FMOD_Memory_Calloc((actualnumevents + sizeof_eventid_array) * sizeof(EventI *));
    if (!eventarray)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoFree af_eventarray(eventarray);

    FMOD_memcpy(eventarray, m_eventsystem->m_grouptempbuffer, actualnumevents * sizeof(EventI *));

    for (i=0; i < sizeof_eventid_array; i++)
    {
        EventI *event = m_eventtable[eventid_array[i]];

        if (!event->allBanksLoaded())
        {
            bool addtolist = false;

            for (int numbanks=0; numbanks < event->get_numsoundbanks(); numbanks++)
            {
                /*
                    Add this event to the list only if it's a sample bank and it's not already loaded
                */
                if (event->get_soundbank()[numbanks]->isSample() && !event->getBankLoaded(numbanks))
                {
                    addtolist = true;
                    break;
                }
            }

            if (addtolist)
            {
                /*
                    Check if this event's parent eventgroup has already been specified. If it has then
                    don't add this event again, it'll already be added.
                */
                for (j=0; j < num_added_groups; j++)
                {
                    if (eventgrouparray[j] == event->get_eventgroupi())
                    {
                        break;
                    }
                }
                if (j == num_added_groups)
                {
                    eventarray[actualnumevents++] = event;
                }
            }
        }
    }

    if (!actualnumevents)
    {
        /*
            Specified events are already loaded. Nothing to do.
        */
        return FMOD_OK;
    }


    /*
        Make a bundle
    */
    Bundle *bundle = FMOD_Object_Alloc(Bundle);
    if (!bundle)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<Bundle> autobundle(bundle);

    /*
        This gives ownership of eventarray to the bundle
    */
    CHECK_RESULT(bundle->init((EventI **)af_eventarray.releasePtr(), actualnumevents));


    /*
        Set loading flag on everything in the bundle
    */
    for (i=0; i < bundle->m_numevents; i++)
    {
        EventI *event = bundle->m_event[i];

        if (!event->allBanksLoaded())
        {
            for (int j=0; j < event->get_numsoundbanks(); j++)
            {
                if (!event->get_soundbank()[j]->isSample() || event->getBankLoaded(j))
                {
                    continue;
                }

                event->setBankLoading(j, true);
            }
        }
    }

    /*
        Clear async errors for all groups in the bundle
    */
    for (i=0; i < bundle->m_numeventgroups; i++)
    {
        bundle->m_eventgroup[i]->m_asyncresult = FMOD_OK;
    }

    /*
        Load all samples for the bundle
    */
    for (i=0; i < bundle->m_numsoundbanks; i++)
    {
        if (!bundle->m_soundbank[i]->isSample())
        {
            continue;
        }

        CHECK_RESULT(bundle->m_soundbank[i]->createSampleInstance(eventmode, 0, 0, bundle));
    }

    /*
        Create instances for all events
    */
    for (i=0; i < bundle->m_numevents; i++)
    {
        EventI *event = bundle->m_event[i];

        CHECK_RESULT(event->get_eventgroupi()->createInstances(event));
    }

    /*
        Set loaded flag on everything in the bundle
    */
    for (i=0; i < bundle->m_numevents; i++)
    {
        EventI *event = bundle->m_event[i];

        if (!event->allBanksLoaded())
        {
            for (int j=0; j < event->get_numsoundbanks(); j++)
            {
                if (!event->get_soundbank()[j]->isSample() || event->getBankLoaded(j))
                {
                    continue;
                }
         
                event->setBankLoaded(j, true);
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
FMOD_RESULT F_API EventProjectI::stopAllEvents(bool immediate)
{
    for(unsigned int i = 0; i < m_numevents; ++i)
    {
        EventI **events = m_eventtable[i]->get_instancearray();
        int numinstances = m_eventtable[i]->get_numinstances();

        for(int j = 0; j < numinstances; ++j)
        {
            if(events[j])
            {
                CHECK_RESULT(events[j]->stop(immediate));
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
FMOD_RESULT F_API EventProjectI::cancelAllLoads()
{
    return SoundBank::cancelLoadRequests(this);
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
FMOD_RESULT EventProjectI::setUserData(void *userdata)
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
FMOD_RESULT EventProjectI::getUserData(void **userdata)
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
FMOD_RESULT EventProjectI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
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

FMOD_RESULT EventProjectI::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTPROJECT, sizeof(*this));

    if (m_name)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_name) + 1);
    }

    LinkedListNode *node;

    for (node = m_eventgrouphead.getNext(); node != &m_eventgrouphead; node = node->getNext())
    {
        EventGroupI *eventgroupi = (EventGroupI *)node;
        CHECK_RESULT(eventgroupi->getMemoryUsed(tracker));
    }

    if (m_eventtable)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTPROJECT, sizeof(EventI *) * m_numevents);
    }

    if (m_instancepool)
    {
        CHECK_RESULT(m_instancepool->getMemoryUsed(tracker));
    }

    if (m_sounddef_pool)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDDEFPOOL, m_sounddef_pool->size());
        tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDDEFPOOL, sizeof(*m_sounddef_pool));
    }

    if (m_soundbankmemory)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDBANKCLASS, m_sizeof_soundbankmemory);
    }

    if (m_eventgroupmemory)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTGROUPI, m_sizeof_eventgroupmemory);
    }

    if (m_sounddefmemory)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDDEFCLASS, m_sizeof_sounddefmemory);
    }

    if (m_sounddefdefmemory)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDDEFDEFCLASS, m_sizeof_sounddefdefmemory);
    }

    for (node = m_soundbankhead.getNext(); node != &m_soundbankhead; node = node->getNext())
    {
        SoundBank *soundbank = (SoundBank *)node;
        CHECK_RESULT(soundbank->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif


}
