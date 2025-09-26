/*
    fmod_eventsystemi.cpp - Implementation of data-driven event system classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2006.
*/

#ifndef __FMOD_EVENTCATEGORYI_H__
#include "fmod_eventcategoryi.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef _FMOD_MUSICSYSTEMI_H
#include "fmod_musicsystemi.h"
#endif
#ifndef _FMOD_COMPOSITIONENTITIES_H
#include "fmod_compositionentities.h"
#endif
#ifndef _FMOD_SYSTEMI_H
#include "fmod_systemi.h"
#endif
#ifndef _FMOD_FILE_USER_H
#include "fmod_file_user.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif
#ifndef __FMOD_EVENT_NET_CMD_H__
#include "../../fmod_event_net/src/fmod_event_net_cmd.h"
#endif
#ifndef __FMOD_EVENTLAYER_H__
#include "fmod_eventlayer.h"
#endif
#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
#endif
#ifndef __FMOD_EVENTIMPL_COMPLEX_H__
#include "fmod_eventimpl_complex.h"
#endif
#ifndef __FMOD_EVENTIMPL_SIMPLE_H__
#include "fmod_eventimpl_simple.h"
#endif
#ifndef __FMOD_EVENTINSTANCEPOOL_H__
#include "fmod_eventinstancepool.h"
#endif
#ifndef _FMOD_BUCKETHASH_H
#include "fmod_buckethash.h"
#endif
#ifndef _FMOD_AUTOCLEANUP_H
#include "fmod_autocleanup.h"
#endif
#ifndef __FMOD_EVENTQUEUE_H__
#include "fmod_eventqueue.h"
#endif
#ifndef FMOD_RIFFREADER_H
#include "fmod_riffreader.h"
#endif

#if defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWS64)
  #ifndef __MINGW32__
  #include "crtdbg.h"
  #endif
  #include "float.h"
  #include <direct.h>
  #include <io.h>
  #include <malloc.h>
  #include <windows.h>
#endif

#if defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE)
  #include <assert.h>
  #include <dirent.h>
  #include <stdlib.h>
  #include <string.h>
  #include <sys/stat.h>
  #define _alloca(x) alloca(x)
  #define _ASSERT(x) assert(x)
#endif

#if defined(PLATFORM_LINUX)
  #include <assert.h>
  #include <dirent.h>
  #include <malloc.h>
  #include <stdlib.h>
  #include <string.h>
  #include <sys/stat.h>
  #define _alloca(x) alloca(x)
  #define _ASSERT(x) assert(x)
#endif

#if defined(PLATFORM_BLACKBERRY)
  #include <assert.h>
  #include <dirent.h>
  #include <malloc.h>
  #include <stdlib.h>
  #include <string.h>
  #include <sys/stat.h>
  #define _ASSERT(x) assert(x)
#endif

#ifdef PLATFORM_XENON
  #include "crtdbg.h"
  #include "float.h"
  #include <direct.h>
  #include <io.h>
  #include <malloc.h>
  #include <xtl.h>
#endif

#if defined(PLATFORM_WII)
  #include <assert.h>
  #include <dolphin.h>
  #include <stdlib.h>
  #define _ASSERT(x) assert(x)
  #define _alloca(x) alloca(x)
  #ifdef __MWERKS__
    #include <alloca.h>
  #else
    #include <malloc.h>
  #endif
#endif

#if defined PLATFORM_PS3
  #include <cell/cell_fs.h>
  #include <alloca.h>
  #include <stdlib.h>
  #include "fmod_output_ps3.h"
  #define _alloca(x) alloca(x)
#endif

#if defined PLATFORM_PSP
#ifdef __psp_gcc__
  #include <alloca.h>
  #include <stdlib.h>
  #define _alloca(x) alloca(x)
#else
  #include <malloc.h>
  #include <stdlib.h>
  #define _alloca(x) alloca(x)
#endif
#endif

#define GOTO_EVENTSYSTEMI_LOAD_ERROR if (result != FMOD_OK) { goto EVENTSYSTEMI_LOAD_ERROR; }

namespace FMOD
{

EventSystemI *g_eventsystemi = 0;


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventSystemI::validate(EventSystem *eventsystem, EventSystemI **eventsystemi)
{
    FMOD::EventSystemI *eventsys = (FMOD::EventSystemI *)eventsystem;

    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if (!eventsystemi)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *eventsystemi = eventsys;

    return FMOD_OK;
}



#if defined(PLATFORM_WINDOWS) && defined(DEBUG)
void dump_categories(EventCategoryI *category, int indent)
{
	static const int MaxLineLength = 1024;
    wchar_t s[MaxLineLength];
    wchar_t sp[32];

	for (int i = 0; i < indent; i++)
	{
		sp[i] = L' ';
	}
    sp[indent] = 0;

    _snwprintf_s(s, MaxLineLength, L"%S%S\n", sp, category->m_name);
    OutputDebugStringW(s);

    if (category->m_categoryhead)
    {
        for (LinkedListNode *node = category->m_categoryhead->getNext(); node != category->m_categoryhead; node = node->getNext())
        {
            dump_categories((EventCategoryI *)node, indent + 2);
        }
    }
}

void dump_hierarchy(void *p, int indent)
{
	static const int MaxLineLength = 2048;
    wchar_t s[MaxLineLength];
    wchar_t sp[32];

	for (int i = 0; i < indent; i++)
	{
		sp[i] = L' ';
	}
    sp[indent] = 0;

    if (!p)
    {
        for (LinkedListNode *projectnode = g_eventsystemi->m_eventprojecthead.getNext(); projectnode != &g_eventsystemi->m_eventprojecthead; projectnode = projectnode->getNext())
        {
            EventProjectI *project = (EventProjectI *)projectnode;

            for (LinkedListNode *node = project->m_eventgrouphead.getNext(); node != &project->m_eventgrouphead; node = node->getNext())
            {
                dump_hierarchy((EventGroupI *)node, indent);
            }
        }
    }
    else
    {
        EventGroupI *fmodeventgroupi = (EventGroupI *)p;

        _snwprintf_s(s, MaxLineLength, L"%S%S  (index=%d)\n", sp, fmodeventgroupi->m_name, fmodeventgroupi->m_index);
        OutputDebugStringW(s);

        LinkedListNode *node;

        if (fmodeventgroupi->m_eventgrouphead)
        {
            for (node = fmodeventgroupi->m_eventgrouphead->getNext(); node && (node != fmodeventgroupi->m_eventgrouphead); node = node->getNext())
            {
                dump_hierarchy((EventGroupI *)node, indent + 2);
            }
        }
		
		for (int i = 0; i < indent+2; i++)
		{
			sp[i] = L' ';
		}
        sp[indent + 2] = 0;
        for (node = fmodeventgroupi->m_eventhead.getNext(); node && (node != &fmodeventgroupi->m_eventhead); node = node->getNext())
        {
            EventI *event = (EventI *)node;
            _snwprintf_s(s, MaxLineLength, L"%S%S\n", sp, event->get_name());
            OutputDebugStringW(s);
        }
    }
}
#endif


/*
    Create a new directory structure - handles nested directories - must be an absolute path though
*/
FMOD_RESULT createDirectory(char *dirname)
{
    int i;

    for (i=0; dirname[i] && (dirname[i] != '\\') && (dirname[i] != '/'); i++) ;

    for (; dirname[i]; )
    {
        i++;

        for (; dirname[i] && (dirname[i] != '\\') && (dirname[i] != '/'); i++) ;

        char c = dirname[i];
        dirname[i] = 0;

#if defined(PLATFORM_XENON)
        CreateDirectory(dirname, 0);
#elif defined(PLATFORM_WINDOWS)
        _mkdir(dirname);
#elif defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE)
        mkdir(dirname, S_IRWXU);
#elif defined(PLATFORM_PS3)
        cellFsMkdir(dirname, 0);
#elif defined(PLATFORM_NGP)
        sceIoMkdir(dirname, SCE_STM_RWU);
#endif

        dirname[i] = c;
    }

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT MemoryFSB::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MEMORYFSB, sizeof(*this));

    if (m_sound)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MEMORYFSB, ((FMOD::SoundI *)m_sound)->getMemoryUsed(tracker));
    }

//        #ifdef PLATFORM_PS3
//        void *m_data_memory;

    return FMOD_OK;
}

#endif


EventSystemI::EventSystemI()
{
    m_system               = 0;
    m_musicsystem          = 0;
    m_musicproject         = 0;
    m_hasmusicdata         = 0;
    m_mediapath            = 0;
    m_pluginpath           = 0;
    m_time                 = 0;
    m_numplugins           = 0;
    m_numpluginnames       = 0;
    m_plugin_name          = 0;
#ifdef FMOD_SUPPORT_AUDITIONCLIENT
    m_synchfile            = 0;
    m_exportpath           = 0;
#endif
    m_num_eventtable_entries = 0;
    m_num_loadedevents       = 0;
    m_eventguidhash        = 0;
    m_mastercategory       = 0;
    m_musiccategory        = 0;
    m_musicchannelgroup    = 0;
    m_flags                = 0;
    m_initflags            = 0;
    m_system_initflags     = 0;
    m_maxstreamsperbank    = DEFAULT_MAX_STREAMS;
    m_userdata             = 0;
    m_grouptempbuffer      = 0;
    m_grouptempbuffersize  = 10000;
    m_lastprojectid        = 0;
    
    FMOD_memset(m_currentlanguage, 0, FMOD_STRING_MAXNAMELEN);

    m_memoryfsbhead.initNode();
}


FMOD_RESULT EventSystemI::createDSPByName(const char *dspname, DSP **unit)
{
    for (int i=0; i < m_numplugins; i++)
    {
        if (!FMOD_stricmp(m_plugin_name[i], dspname))
        {
            unsigned int handle;

            m_system->getPluginHandle(FMOD_PLUGINTYPE_DSP, i, &handle);

            return m_system->createDSPByPlugin(handle, unit);
        }
    }

    return FMOD_ERR_DSP_NOTFOUND;
}


//
// Get a reverb definition by name from the current list of definitions
//
FMOD_RESULT EventSystemI::getReverbDef(const char *reverbdefname, ReverbDef **reverbdef, int *index)
{
    int id;

    if (!reverbdefname || !reverbdef)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *reverbdef = 0;
    id = 0;

    for (LinkedListNode *node = m_reverbdefhead.getNext(); node != &m_reverbdefhead; node = node->getNext())
    {
        if (!FMOD_stricmp(((ReverbDef *)node)->m_name, reverbdefname))
        {
            *reverbdef = (ReverbDef *)node;
            if (index)
            {
                *index = id;
            }
            return FMOD_OK;
        }
        id++;
    }

    return FMOD_ERR_INVALID_PARAM;
}

//
// Get a reverb definition by index [0...n-1] from the current list of definition
//
FMOD_RESULT EventSystemI::getReverbDef(const int index, ReverbDef **reverbdef)
{
    if (!reverbdef || (index < 0))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *reverbdef = (ReverbDef *)m_reverbdefhead.getNodeByIndex(index);

    return *reverbdef ? FMOD_OK : FMOD_ERR_INVALID_PARAM;
}


/*
    Clear all the event reverb
    a reverb definition whose index matches the 1st parameter
*/
FMOD_RESULT EventSystemI::clearReverb()
{
    LinkedListNode *node, *next;

    for (node = m_eventreverbhead.getNext(); node != &m_eventreverbhead; node = next)
    {
        next = node->getNext();
        EventReverbI *eventreverb = (EventReverbI *)node;

        eventreverb->release();
    }

    return FMOD_OK;
}


class EventSystemInitCleanup
{
public:
    EventSystemInitCleanup() : m_system(0), m_speakermode(FMOD_SPEAKERMODE_MAX), 
          m_outputformat(FMOD_SOUND_FORMAT_MAX), m_outputrate(0)
    { }

    void saveSettings(System *system)
    {
        m_system = system;
        m_system->getSpeakerMode(&m_speakermode);
        SystemI *systemi = (SystemI*)m_system;
        m_outputformat = systemi->mOutputFormat;
        m_outputrate   = systemi->mOutputRate;
    }

    void cleanup(bool)
    {
        if(m_system)
        {
            m_system->setSpeakerMode(m_speakermode);
            SystemI *systemi = (SystemI*)m_system;
            systemi->mOutputFormat = m_outputformat;
            systemi->mOutputRate   = m_outputrate;
        }
    }

private:
    System *m_system;
    FMOD_SPEAKERMODE m_speakermode;
    FMOD_SOUND_FORMAT m_outputformat;
    int m_outputrate;
};


FMOD_RESULT EventSystemI::init(int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata, FMOD_EVENT_INITFLAGS eventflags)
{
	unsigned int seed;
	CHECK_RESULT(FMOD_OS_Time_GetMs(&seed));

	srand(seed);

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::init", "maxchannels = %d.  flags = %08x\n", maxchannels, flags));

    m_initflags = eventflags;
    m_system_initflags = flags;

    if (m_initflags & FMOD_EVENT_INIT_DONTUSENAMES)
    {
        m_flags |= EVENTSYSTEM_FLAGS_NAMELESS;
    }

    AutoCleanup<bool, EventSystemInitCleanup> initCleanup(true);
    initCleanup.saveSettings(m_system);

    CHECK_RESULT(m_system->init(maxchannels, flags, extradriverdata));

    AutoClose<EventSystemI> eventsystemCleanup(this);

    CHECK_RESULT(loadPlugins());

    m_mastercategory = FMOD_Object_Alloc(EventCategoryI);
    if (!m_mastercategory)
    {
        return FMOD_ERR_MEMORY;
    }
    m_mastercategory->init();

    m_mastercategory->m_name = FMOD_strdup(CATEGORY_NAME_MASTER);
    if (!m_mastercategory->m_name)
    {
        return FMOD_ERR_MEMORY;
    }
       
    CHECK_RESULT(m_mastercategory->createDSPNetwork(0));

    m_grouptempbuffer = (int *)EventSystem_Memory_Alloc(m_grouptempbuffersize * sizeof(int));
    if (!m_grouptempbuffer)
    {
        return FMOD_ERR_MEMORY;
    }

    if(m_initflags & FMOD_EVENT_INIT_USE_GUIDS)
    {
        m_eventguidhash = EventSystem_Object_Alloc(BucketHash);
        if (!m_eventguidhash)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    /*
        Create music category
    */
    m_musiccategory = FMOD_Object_Alloc(EventCategoryI);
    if (!m_musiccategory)
    {
        return FMOD_ERR_MEMORY;
    }
    m_musiccategory->init();

    m_musiccategory->m_name = FMOD_strdup(CATEGORY_NAME_MUSIC);
    if (!m_musiccategory->m_name)
    {
        return FMOD_ERR_MEMORY;
    }

    CHECK_RESULT(m_musiccategory->createDSPNetwork(m_mastercategory));
    CHECK_RESULT(m_mastercategory->addCategory(m_musiccategory));

    eventsystemCleanup.releasePtr();
    initCleanup.releasePtr();

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::init", "done\n"));

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::close()
{
    if(m_musiccategory)
    {
        if(!(m_mastercategory && m_mastercategory->m_categoryhead
             && m_mastercategory->m_categoryhead->exists(m_musiccategory)))
        {
            CHECK_RESULT(m_musiccategory->release());
        }
        m_musiccategory = 0;
    }
    if(m_eventguidhash)
    {
        CHECK_RESULT(m_eventguidhash->release());
        m_eventguidhash = 0;
    }
    if(m_grouptempbuffer)
    {
        FMOD_Memory_Free(m_grouptempbuffer);
        m_grouptempbuffer = 0;
    }
    if(m_mastercategory)
    {
        CHECK_RESULT(m_mastercategory->release());
        m_mastercategory = 0;
    }
    if(m_plugin_name)
    {
        for(int i = 0; i < m_numplugins; ++i)
        {
            if(m_plugin_name[i])
            {
                FMOD_Memory_Free(m_plugin_name[i]);
            }
        }
        FMOD_Memory_Free(m_plugin_name);
        m_plugin_name = 0;
    }
    if(m_system)
    {
        CHECK_RESULT(m_system->close());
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
FMOD_RESULT EventSystemI::release()
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::release", "----------------------------------------\n"));
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::release", "releasing..\n"));

    SoundBank::flushLoadQueue();
    CHECK_RESULT(unload());
    CHECK_RESULT(SoundBank::staticRelease());

#ifdef FMOD_SUPPORT_AUDITIONCLIENT
    if (m_exportpath)
    {
        FMOD_Memory_Free(m_exportpath);
    }
#endif

    if (m_mediapath)
    {
        FMOD_Memory_Free(m_mediapath);
    }

    if (m_pluginpath)
    {
        FMOD_Memory_Free(m_pluginpath);
    }

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    if (m_musicsystem)
    {
        CHECK_RESULT(m_musicsystem->release());
        m_musicsystem = 0;
    }

    CHECK_RESULT(CoreCueRepository::releaseRepository());
    CHECK_RESULT(CoreParameterRepository::releaseRepository());
    CHECK_RESULT(CoreSceneRepository::releaseRepository());
    CHECK_RESULT(CoreThemeRepository::releaseRepository());
	CHECK_RESULT(CoreTimelineRepository::releaseRepository());
    CHECK_RESULT(CoreSegmentRepository::releaseRepository());
    CHECK_RESULT(CoreLinkRepository::releaseRepository());

    if (Composition_GetCoreFactory())
    {
        EventSystem_Memory_Free(Composition_GetCoreFactory());
        Composition_SetCoreFactory(0);
    }
    #endif

    CHECK_RESULT(close());

    if (m_system)
    {
        CHECK_RESULT(m_system->release());
        m_system = 0;
    }

    {
        LinkedListNode *current = (MemoryFSB *)(m_memoryfsbhead.getNext());
        while (current != &m_memoryfsbhead)
        {
            LinkedListNode *next = current->getNext();

            current->removeNode();
            FMOD_Memory_Free(current);

            current = next;
        }
    }

    removeNode();
    FMOD_Memory_Free(this);

    g_eventsystemi = 0;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::release", "released.\n"));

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
FMOD_RESULT EventSystemI::update()
{
    if (m_mastercategory)
    {
        unsigned int ms, elapsed;
        FMOD_RESULT  result;

        /*
            Calculate the time delta since this was last called.
        */
        if (!m_time)
        {
            FMOD_OS_Time_GetMs(&m_time);
        }

        FMOD_OS_Time_GetMs(&ms);

        if (ms >= m_time)
        {
            elapsed = ms - m_time;
        }
        else
        {
            /*
                Timestamp has wrapped around?
            */
            elapsed = ms;
        }

        m_time = ms;

        for (LinkedListNode *projectnode = m_eventprojecthead.getNext(); projectnode != &m_eventprojecthead; projectnode = projectnode->getNext())
        {
            EventProjectI  *project = (EventProjectI *)projectnode;
            LinkedListNode *node    = &project->m_updatetimeparameter_head;
            LinkedListNode *next    = node->getNext();

            node = next;

            while (next != &project->m_updatetimeparameter_head)
            {
                next = node->getNext();

                EventI *eventi = (EventI *)node->getData();

                node = next;

                result = eventi->updateTimeParameters(elapsed);

                if (result == FMOD_ERR_CHANNEL_STOLEN)
                {
                    // This band-aid solution is here because we didn't have time
                    // to dig into EventImplComplex::update and find out why it
                    // isn't handling stolen channels properly.
                    const char* groupname = eventi->get_eventgroupi()->m_name.pointer() ? eventi->get_eventgroupi()->m_name.pointer() : "???";
                    const char* eventname = eventi->get_name() ? eventi->get_name() : "???";
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::update",
                        "Event %s/%s failed update due to a stolen channel! Attempting to continue anyway...\n",
                        groupname, eventname));
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::update",
                        "    This may be resolved by increasing the maxchannels parameter of EventSystem::init.\n"));
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::update",
                        "    Contact FMOD support for more information.\n"));
                }
                else if (result != FMOD_OK)
                {
                    const char* groupname = eventi->get_eventgroupi()->m_name.pointer() ? eventi->get_eventgroupi()->m_name.pointer() : "???";
                    const char* eventname = eventi->get_name() ? eventi->get_name() : "???";
                    FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "EventSystemI::update", "Event %s/%s failed update! result = %d\n",
                        groupname, eventname, result));
                    FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "EventSystemI::update",
                        "    Contact FMOD support for more information.\n"));

                    return result;
                }
            }
        }

        /*
            Update event queues
        */
        for (LinkedListNode *queuenode = m_eventqueuehead.getNext(); queuenode != &m_eventqueuehead; queuenode = queuenode->getNext())
        {
            EventQueueI *queue = (EventQueueI *)queuenode;
            CHECK_RESULT(queue->update(elapsed));
        }
    }

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    if(m_musicsystem)
    {
        CHECK_RESULT(m_musicsystem->update());
    }
    #endif

    m_flags &= ~EVENTSYSTEM_FLAGS_UPDATE_DISTANCEPARAM;

    return m_system->update();
}


FMOD_RESULT EventSystemI::loadPlugins()
{
    if ((m_initflags & FMOD_EVENT_INIT_SEARCH_PLUGINS) && m_pluginpath)
    {
#if defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWS64)
        struct _finddata_t fd;
        char findspec[1024];
        sprintf(findspec, "%s%s*.*", m_pluginpath ? m_pluginpath : "", m_pluginpath ? "\\" : "");
        #if defined(PLATFORM_WINDOWS64)
        intptr_t handle = _findfirst(findspec, &fd);
        intptr_t rc = handle;
        #else
        long handle = _findfirst(findspec, &fd);
        int rc = handle;
        #endif
        unsigned int pluginhandle;

        while (rc > -1)
        {
            if (FMOD_strlen(fd.name) > 4)
            {
                if (!FMOD_stricmp(fd.name + FMOD_strlen(fd.name) - 4, ".dll"))
                {
                    FMOD_RESULT result;
                    char filename[256];

                    sprintf(filename, "%s%s%s", m_pluginpath ? m_pluginpath : "", m_pluginpath ? "\\" : "", fd.name);

                    result = m_system->loadPlugin(filename, &pluginhandle);
                    /*
                        Don't care about load errors - if it didn't load, it didn't load
                    */
                    if(result != FMOD_ERR_FILE_NOTFOUND && result != FMOD_ERR_FORMAT && result != FMOD_ERR_FILE_BAD)
                    {
                        CHECK_RESULT(result);
                    }
                }
            }

            rc = _findnext(handle, &fd);
        }
#endif
#if defined(PLATFORM_MAC)
        DIR           *dir = NULL;
        struct dirent *entry;

        dir = opendir(m_pluginpath);

        if (dir)
        {
            while ((entry = readdir(dir)) != NULL)
            {
                /*
                    Don't try to load hidden files (also "." and "..")
                */
                if (entry->d_name[0] != '.')
                {
                    FMOD_RESULT result;
                    char filename[256];

                    sprintf(filename, "%s%s%s", m_pluginpath ? m_pluginpath : "", m_pluginpath ? "/" : "", entry->d_name);

                    result = m_system->loadPlugin(filename, 0, 0);
                    /*
                        Don't care about load errors - if it didn't load, it didn't load
                    */
                    if(result != FMOD_ERR_FILE_NOTFOUND && result != FMOD_ERR_FORMAT)
                    {
                        CHECK_RESULT(result);
                    }
                }
            }

            closedir(dir);
        }
#endif
    }

    CHECK_RESULT(getPluginNames());

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::getPluginNames()
{
    int new_numplugins;

    CHECK_RESULT(m_system->getNumPlugins(FMOD_PLUGINTYPE_DSP, &new_numplugins));

    if (new_numplugins > m_numpluginnames)
    {
        int new_numpluginnames = new_numplugins + 10;
        // m_plugin_name gets cleaned up by EventSystemI::close if there's an error
        char **new_plugin_name = (char **)FMOD_Memory_Calloc(new_numpluginnames * sizeof(char *));
        if (!new_plugin_name)
        {
            return FMOD_ERR_MEMORY;
        }

        if (m_plugin_name)
        {
            memcpy(new_plugin_name, m_plugin_name, m_numplugins * sizeof(char *));
            FMOD_Memory_Free(m_plugin_name);
        }

        m_numpluginnames = new_numpluginnames;
        m_plugin_name    = new_plugin_name;
    }

    m_numplugins = new_numplugins;

    for (int i=0; i < m_numplugins; i++)
    {
        if (!m_plugin_name[i])
        {
            char         name[1024];
            unsigned int version;
            unsigned int handle;

            CHECK_RESULT(m_system->getPluginHandle(FMOD_PLUGINTYPE_DSP, i, &handle));
            CHECK_RESULT(m_system->getPluginInfo(handle, 0, name, 1023, &version));
            name[1023] = 0;

            m_plugin_name[i] = FMOD_strdup(name);
            if (!m_plugin_name[i])
            {
                return FMOD_ERR_MEMORY;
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
FMOD_RESULT EventSystemI::setMediaPath(const char *path)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (m_mediapath)
    {
        FMOD_Memory_Free(m_mediapath);
        m_mediapath = 0;
    }

    char c = (path && FMOD_strlen(path)) ? path[FMOD_strlen(path) - 1] : 0;
    if (c && (c != '/') && (c != '\\'))
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::setMediaPath", "Warning: Possibly forgot to put a slash/backslash at the end of media path: \"%s\"\n", path));
    }

    return path ? (((m_mediapath = FMOD_strdup(path)) != NULL) ? FMOD_OK : FMOD_ERR_MEMORY) : FMOD_OK;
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
FMOD_RESULT EventSystemI::setPluginPath(const char *path)
{
    if (m_pluginpath)
    {
        FMOD_Memory_Free(m_pluginpath);
        m_pluginpath = 0;
    }

    if (path)
    {
        m_pluginpath = FMOD_strdup(path);
        return m_pluginpath ? FMOD_OK : FMOD_ERR_MEMORY;
    }
    else
    {
        return FMOD_OK;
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
FMOD_RESULT EventSystemI::getVersion(unsigned int *version)
{
    if (!version)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *version = FMOD_EVENT_VERSION;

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
FMOD_RESULT EventSystemI::getInfo(FMOD_EVENT_SYSTEMINFO *info)
{
    int threadid;
    int wavebankcount    = 0;
    int numplayingevents = 0;
    
    if (!info)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    if (info->maxwavebanks > 1000 || (info->maxwavebanks && !info->wavebankinfo) || (!info->maxwavebanks && info->wavebankinfo))
    {
        return FMOD_ERR_INVALID_PARAM;  /* Just in case they didnt FMOD_memset the struct. */
    }

    info->numevents      = 0;
    info->numinstances   = 0;

    for (LinkedListNode *projectnode = m_eventprojecthead.getNext(); projectnode != &m_eventprojecthead; projectnode = projectnode->getNext())
    {
        EventProjectI *project = (EventProjectI *)projectnode;

        /*
            Get wavebank info for all banks in this project
        */
        LinkedListNode *soundbanknode;

        for (soundbanknode = project->m_soundbankhead.getNext(); soundbanknode != &project->m_soundbankhead; soundbanknode = soundbanknode->getNext())
        {
            if ((wavebankcount < info->maxwavebanks) && info->wavebankinfo)
            {
                SoundBank *soundbank = (SoundBank *)soundbanknode;
                CHECK_RESULT(soundbank->getInfo(&info->wavebankinfo[wavebankcount]));
            }

            wavebankcount++;
        }

        /*
            Count number of events and event instances
        */
        info->numevents += project->m_numevents;
        for (int i=0; i < (int)project->m_numevents; i++)
        {
            info->numinstances += project->m_eventtable[i]->get_numinstances();
        }

        /*
            Count number of playing events
        */
        LinkedListNode *playingeventnode;

        for (playingeventnode = project->m_updatetimeparameter_head.getNext(); playingeventnode != &project->m_updatetimeparameter_head; playingeventnode = playingeventnode->getNext())
        {
            EventI *eventi = (EventI *)playingeventnode->getData();

            if (info->playingevents && numplayingevents < info->numplayingevents)
            {
                info->playingevents[numplayingevents] = (FMOD_EVENT *)eventi->get_usereventhandle();
            }

            numplayingevents++;
        }
    }

    info->maxwavebanks     = wavebankcount;
    info->numplayingevents = numplayingevents;

    for (threadid = 0; threadid < FMOD_ASYNC_MAXTHREADS; threadid++)
    {
        info->numloadsqueued[threadid] = SoundBank::gSoundBankQueueNumUsed[threadid];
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
FMOD_RESULT EventSystemI::getSystemObject(System **system)
{
    if (!system)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *system = m_system;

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
FMOD_RESULT EventSystemI::readSoundDefDef(File *file, unsigned int fileversion, SoundDefDef *sounddefdef)
{
    unsigned int tmpuint;

    CHECK_RESULT(file->read(&tmpuint, 4, 1));
    if(fileversion >= 0x00410000)
    {
        sounddefdef->setPlaylistSettingsBinary(tmpuint);
    }
    else
    {
        SoundDefPlaylistSettings settings;
        settings.setOldPlaylistMode(static_cast<SoundDefPlaylistSettings::OldPlaylistMode>(tmpuint));
        sounddefdef->setPlaylistSettingsBinary(settings.binary());
    }

    if (fileversion >= 0x00260000)
    {
        CHECK_RESULT(file->read(&sounddefdef->m_spawntime_min, 4, 1));
        CHECK_RESULT(file->read(&sounddefdef->m_spawntime_max, 4, 1));
        sounddefdef->validateSpawntimes();
    }
    else if (fileversion >= 0x00220000)
    {
        float spawn_intensity;
        CHECK_RESULT(file->read(&spawn_intensity, 4, 1));
        sounddefdef->setSpawnIntensity(spawn_intensity);
    }
    else
    {
        CHECK_RESULT(file->read(&sounddefdef->m_spawntime_min, 4, 1));
        CHECK_RESULT(file->read(&sounddefdef->m_spawntime_max, 4, 1));
        sounddefdef->validateSpawntimes();
    }

    CHECK_RESULT(file->read(&sounddefdef->m_spawn_max, 4, 1));
    CHECK_RESULT(file->read(&sounddefdef->m_volume, 4, 1));

    if (fileversion >= 0x001b0000)
    {
        CHECK_RESULT(file->read(&tmpuint, 4, 1));
        sounddefdef->setVolumeRandMethod((RandMethod)tmpuint);
    }
    else
    {
        sounddefdef->setVolumeRandMethod(RAND_MINMAX);
    }

    CHECK_RESULT(file->read(&sounddefdef->m_volume_random_min, 4, 1));
    CHECK_RESULT(file->read(&sounddefdef->m_volume_random_max, 4, 1));

    if (fileversion >= 0x001b0000)
    {
        CHECK_RESULT(file->read(&sounddefdef->m_volume_randomization, 4, 1));
    }
    else
    {
        sounddefdef->m_volume_randomization = 0.0f;
    }

    CHECK_RESULT(file->read(&sounddefdef->m_pitch, 4, 1));

    if (fileversion >= 0x001b0000)
    {
        CHECK_RESULT(file->read(&tmpuint, 4, 1));
        sounddefdef->setPitchRandMethod((RandMethod)tmpuint);
    }
    else
    {
        sounddefdef->setPitchRandMethod(RAND_MINMAX);
    }

    CHECK_RESULT(file->read(&sounddefdef->m_pitch_random_min, 4, 1));
    CHECK_RESULT(file->read(&sounddefdef->m_pitch_random_max, 4, 1));

    if (fileversion >= 0x001b0000)
    {
        CHECK_RESULT(file->read(&sounddefdef->m_pitch_randomization, 4, 1));
    }
    else
    {
        sounddefdef->m_pitch_randomization = 0.0f;
    }

    if (fileversion >= 0x003c0000)
    {
        CHECK_RESULT(file->read(&tmpuint, 4, 1));
        sounddefdef->setPitchRecalculateMode((RecalculateMode)tmpuint);
    }
    else
    {
        sounddefdef->setPitchRecalculateMode(RECALCULATE_ALWAYS);
    }

    if (fileversion >= 0x00440000)
    {
        CHECK_RESULT(file->read(&sounddefdef->m_position_randomization_min, 4, 1));
    }
    else
    {
        sounddefdef->m_position_randomization_min = 0.0f;
    }

    if (fileversion >= 0x002A0000)
    {
        CHECK_RESULT(file->read(&sounddefdef->m_position_randomization_max, 4, 1));
    }
    else
    {
        sounddefdef->m_position_randomization_max = 0.0f;
    }
    
    if (fileversion >= 0x003E0000)
    {
        CHECK_RESULT(file->read(&sounddefdef->m_triggerdelay_min, 2, 1));
        CHECK_RESULT(file->read(&sounddefdef->m_triggerdelay_max, 2, 1));
    }
    else
    {
        sounddefdef->m_triggerdelay_min = 0;
        sounddefdef->m_triggerdelay_max = 0;
    }

    if (fileversion >= 0x003F0000)
    {
        CHECK_RESULT(file->read(&sounddefdef->m_spawncount, 2, 1));
    }
    else
    {
        sounddefdef->m_spawncount = 0;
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
FMOD_RESULT EventSystemI::buildEventI(const unsigned int eventdataflags, const unsigned int eventtype, EventMemPool *mempool, EventI **e)
{
    FMOD_RESULT  result;
    EventI      *eventi = 0;
    unsigned int mempoolsize = 0;

    if (!e)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *e = 0;

    AutoFree eventi_cleanup;

#ifdef __FMOD_EVENT_TOOL
    eventi = FMOD_Object_Alloc(FMOD::EventI);
    eventi_cleanup = eventi;
#else
    if (mempool)
    {
        eventi = EventMemPool_new(mempool, EventI);
    }
    else
    {
        eventi = EventSystem_Object_Alloc(EventI);
        eventi_cleanup = eventi;
    }
#endif
    if (!eventi)
    {
        return FMOD_ERR_MEMORY;
    }

    mempoolsize += SimpleMemPool_memsize(sizeof(EventI));

    AutoFree parent_cleanup;
    AutoFree guid_cleanup;

    if (eventdataflags & EVENTDATA_PARENT)
    {
#ifdef __FMOD_EVENT_TOOL
        eventi->m_data_parent = FMOD_Object_Alloc(FMOD::EventData_Parent);
        parent_cleanup = eventi->m_data_parent;
#else
        if (mempool)
        {
            eventi->m_data_parent = EventMemPool_new(mempool, EventData_Parent);
        }
        else
        {
            eventi->m_data_parent = EventSystem_Object_Alloc(EventData_Parent);
            parent_cleanup = eventi->m_data_parent;
        }
#endif
        if (!eventi->m_data_parent)
        {
            return FMOD_ERR_MEMORY;
        }

        mempoolsize += SimpleMemPool_memsize(sizeof(EventData_Parent));

        if(g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USE_GUIDS)
        {
#ifdef __FMOD_EVENT_TOOL
            eventi->m_data_parent->m_guid = FMOD_Object_Alloc(FMOD_GUID);
            guid_cleanup = eventi->m_data_parent->m_guid;
#else
            if (mempool)
            {
                eventi->m_data_parent->m_guid = EventMemPool_new(mempool, FMOD_GUID);
            }
            else
            {
                eventi->m_data_parent->m_guid = EventSystem_Object_Alloc(FMOD_GUID);
                guid_cleanup = eventi->m_data_parent->m_guid;
            }
#endif
            if (!eventi->m_data_parent->m_guid)
            {
                return FMOD_ERR_MEMORY;
            }

            mempoolsize += SimpleMemPool_memsize(sizeof(FMOD_GUID));
        }
        else
        {
            eventi->m_data_parent->m_guid = 0;
        }
    }

    AutoFree instance_cleanup;

    if (eventdataflags & EVENTDATA_INSTANCE)
    {
#ifdef __FMOD_EVENT_TOOL
        eventi->m_data_instance = FMOD_Object_Alloc(FMOD::EventData_Instance);
        instance_cleanup = eventi->m_data_instance;
#else
        if (mempool)
        {
            eventi->m_data_instance = EventMemPool_new(mempool, EventData_Instance);
        }
        else
        {
            eventi->m_data_instance = EventSystem_Object_Alloc(EventData_Instance);
            instance_cleanup = eventi->m_data_instance;
        }
#endif
        if (!eventi->m_data_instance)
        {
            return FMOD_ERR_MEMORY;
        }

        mempoolsize += SimpleMemPool_memsize(sizeof(EventData_Instance));
    }

    AutoReleasePooled<EventImpl> impl_cleanup(mempool);

    if (eventtype == EVENT_EXFLAGS_TYPE_COMPLEX)
    {
#ifdef __FMOD_EVENT_TOOL
        eventi->m_impl = FMOD_Object_Alloc(FMOD::EventImplComplex);
        impl_cleanup = eventi->m_impl;
#else
        eventi->m_impl = EventMemPool_new(mempool, EventImplComplex);
        impl_cleanup = eventi->m_impl;
#endif
        mempoolsize += SimpleMemPool_memsize(sizeof(EventImplComplex));
    }
    else
    {
#ifdef __FMOD_EVENT_TOOL
        eventi->m_impl = FMOD_Object_Alloc(FMOD::EventImplSimple);
        impl_cleanup = eventi->m_impl;
#else
        eventi->m_impl = EventMemPool_new(mempool, EventImplSimple);
        impl_cleanup = eventi->m_impl;
#endif
        mempoolsize += SimpleMemPool_memsize(sizeof(EventImplSimple));
    }

    if (!eventi->m_impl)
    {
        return FMOD_ERR_MEMORY;
    }

    result = eventi->get_impl()->init(eventi);
    if (result != FMOD_OK)
    {
        return result;
    }

    result = eventi->init();
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (eventdataflags & EVENTDATA_PARENT)
    {
        eventi->set_mempoolsize(mempoolsize);
    }
#endif

    *e = eventi;

    impl_cleanup.releasePtr();
    instance_cleanup.releasePtr();
    guid_cleanup.releasePtr();
    parent_cleanup.releasePtr();
    eventi_cleanup.releasePtr();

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
FMOD_RESULT EventSystemI::getMusicSystem(MusicSystem **musicsystem)
{
#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    if (!musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *musicsystem = m_musicsystem;

    return FMOD_OK;
#else
    return FMOD_ERR_UNSUPPORTED;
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
FMOD_RESULT EventSystemI::setLanguage(const char *language)
{
    FMOD_strncpy(m_currentlanguage, language, FMOD_STRING_MAXNAMELEN);

    for (LinkedListNode *node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = node->getNext())
    {
        EventProjectI *project = (EventProjectI *)node;

        project->getLanguageIndex(language, &project->m_currentlanguage);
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
FMOD_RESULT EventSystemI::getLanguage(char *language)
{
    if (!language)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_strncpy(language, m_currentlanguage, FMOD_STRING_MAXNAMELEN);
    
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
FMOD_RESULT EventSystemI::registerDSP(FMOD_DSP_DESCRIPTION *description, unsigned int *handle)
{   
    if (!description)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (handle)
    {
        *handle = 0;
    }

    CHECK_RESULT(m_system->registerDSP(description, handle));
    CHECK_RESULT(getPluginNames());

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
// objectCounts should be of size OBJECTCOUNT_MAX
static FMOD_RESULT readObjectCountTable(File* file, int* objectCounts)
{
    int tableSize = 0;
    CHECK_RESULT(file->read(&tableSize, 4, 1));

    // read object counts
    for(int i = 0; i < tableSize; ++i)
    {
        int object_type;
        CHECK_RESULT(file->read(&object_type, 4, 1));

        if(object_type < 0)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "readObjectCountTable", "invalid object type: %d\n", object_type));
            return FMOD_ERR_FILE_BAD;
        }

        if(object_type < OBJECTCOUNT_MAX)
        {
            CHECK_RESULT(file->read(&objectCounts[object_type], 4, 1));
        }
        else
        {
            // ignore unrecognised types
            CHECK_RESULT(file->seek(4, SEEK_CUR));
        }
    }

    return FMOD_OK;
}

static bool isLoadFromMemory(const FMOD_EVENT_LOADINFO* loadinfo)
{
    return (FMOD_MEMBER_EXISTS(loadinfo, loadfrommemory_length)
            && (loadinfo->loadfrommemory_length != 0));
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
FMOD_RESULT EventSystemI::load(const char *name_or_data, FMOD_EVENT_LOADINFO *loadinfo, EventProject **project)
{
    File            *file = 0;

    char             filebufferstackmem[(8 * 1024) + FMOD_FILE_ALIGN];
    void            *filebufferstack = (void *)FMOD_ALIGNPOINTER(filebufferstackmem, FMOD_FILE_ALIGN);
    FMOD::MemoryFile memfile;
    FMOD::UserFile   userfile;
    FMOD::DiskFile   diskfile;

    /*
        Check if event system has been initialised
    */
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    /*
        Check if we're loading from memory or file
    */
    if (FMOD_MEMBER_EXISTS(loadinfo, loadfrommemory_length))
    {
        if (loadinfo->loadfrommemory_length > 50*1024*1024)
        {
            /*
                If user is telling us that the FEV is >50mb in length then assume that they didn't
                initialise the loadinfo struct and bail out
            */
            return FMOD_ERR_INVALID_PARAM;
        }
    }

    /*
        Open FEV file either from memory or disk as required
    */
    if (isLoadFromMemory(loadinfo))
    {
        file = (FMOD::File *)&memfile;
        
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::load", "name_or_data %p  loadfrommemory_length %d\n", name_or_data, loadinfo->loadfrommemory_length));

        file->init((FMOD::SystemI *)m_system, 0, 0);       
        CHECK_RESULT(file->open(name_or_data, loadinfo->loadfrommemory_length));
    }
    else
    {
        unsigned int blocksize = ((FMOD::SystemI *)m_system)->mBufferSize;
        char fullpath[512];

        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::load", "name_or_data %s\n", name_or_data));

        if (m_mediapath)
        {
            FMOD_strcpy(fullpath, m_mediapath);
            FMOD_strcat(fullpath, name_or_data);
        }
        else
        {
            FMOD_strcpy(fullpath, name_or_data);
        }

        if (((FMOD::SystemI *)m_system)->mUsesUserCallbacks)
        {
            file = &userfile;
        }
        else
        {
            file = &diskfile;
        }
        file->init((FMOD::SystemI *)m_system, 0, blocksize);
        if (blocksize && blocksize <= (8*1024))
        {
            /*  Stop it from doing an alloc, so that it doesn't fragment memory  */
            file->setBuffer(filebufferstack);
        }
        
        CHECK_RESULT(file->open(fullpath, 0));
    }

    AutoClose<File> fileCleanup(file);

    /*
        Select loading method based on magic at top of file.
    */
    {
        unsigned int magic;
        CHECK_RESULT(file->read(&magic, 4, 1));

        if (magic == FEV_MAGIC)
        {
            CHECK_RESULT(loadLegacyFEV(file, name_or_data, loadinfo, project));
        }
        else if(magic == RIFF::CHUNKID_RIFF)
        {
            CHECK_RESULT(loadChunkedFEV(file, name_or_data, loadinfo, project));
        }
        else
        {
            return FMOD_ERR_FORMAT;
        }
    }

    return FMOD_OK;
}

class PostLoadFixupVisitor : public EventDataVisitor
{
public:
    PostLoadFixupVisitor(const char*, FMOD_EVENT_LOADINFO*);

protected:
    FMOD_RESULT visitEventProjectIInternal( EventProjectI* );
    FMOD_RESULT visitSoundBankInternal( SoundBank* );
    FMOD_RESULT visitEventGroupIInternal( EventGroupI* ) { return FMOD_OK; }
    FMOD_RESULT visitEventIInternal( EventI* ) { return FMOD_OK; }
    FMOD_RESULT visitEventImplSimpleInternal( EventImplSimple* ) { return FMOD_OK; }
    FMOD_RESULT visitEventImplComplexInternal( EventImplComplex* ) { return FMOD_OK; }
    FMOD_RESULT visitEventCategoryInternal( EventCategory* ) { return FMOD_OK; }
    FMOD_RESULT visitEventLayerInternal( EventLayer* ) { return FMOD_OK; }
    FMOD_RESULT visitEventParameterIInternal( EventParameterI* ) { return FMOD_OK; }
    FMOD_RESULT visitEventParameterDefInternal( EventParameterDef* def );
    FMOD_RESULT visitUserPropertyInternal( UserProperty* ) { return FMOD_OK; }
    FMOD_RESULT visitEventEnvelopeInternal( EventEnvelope* ) { return FMOD_OK; }
    FMOD_RESULT visitEventEnvelopeDefInternal( EventEnvelopeDef* ) { return FMOD_OK; }
    FMOD_RESULT visitEventEnvelopePointInternal( EventEnvelopePoint* ) { return FMOD_OK; }
    FMOD_RESULT visitReverbDefInternal( ReverbDef* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefInternal( SoundDef* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefDefInternal( SoundDefDef* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefWaveformInternal( SoundDefWaveform* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefOscillatorInternal( SoundDefOscillator* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefNullInternal( SoundDefNull* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefProgrammerInternal( SoundDefProgrammer* ) { return FMOD_OK; }
    FMOD_RESULT visitEventSoundInternal( EventSound* ) { return FMOD_OK; }
    FMOD_RESULT visitEventSoundDefInternal( EventSoundDef* ) { return FMOD_OK; }

private:
    char m_fevpath[512];
    bool m_fevpathfirst;
};

PostLoadFixupVisitor::PostLoadFixupVisitor(const char* name_or_data, FMOD_EVENT_LOADINFO* loadinfo)
{
    FMOD_memset(m_fevpath, 0, 512);
    m_fevpathfirst = false;
    int i;

    if(!isLoadFromMemory(loadinfo))
    {
        /*
            If the user specified "foo/bar.fev" as the filename, we want to set fevpath to "mediapath/foo/"
        */
        for (i=FMOD_strlen(name_or_data); i > 0; i--)
        {
            if ((name_or_data[i] == '/') || (name_or_data[i] == '\\'))
            {
                break;
            }
        }
        if (i)
        {
            m_fevpathfirst = true;

            if (g_eventsystemi->m_mediapath)
            {
                FMOD_strcat(m_fevpath, g_eventsystemi->m_mediapath);
                FMOD_strncat(m_fevpath, name_or_data, i + 1);
            }
            else
            {
                FMOD_strncpy(m_fevpath, name_or_data, i + 1);
            }
        }
    }
}

FMOD_RESULT PostLoadFixupVisitor::visitEventProjectIInternal(EventProjectI *project)
{
    /*
        Build a list of referenced SoundBanks for all EventGroups
    */
    for (LinkedListNode *eventgroup_node = project->m_eventgrouphead.getNext(); eventgroup_node != &project->m_eventgrouphead; eventgroup_node = eventgroup_node->getNext())
    {
        // TODO remove recursion from EventGroupI::buildSoundBankList and move this call to
        //      PostLoadFixupVisitor::visitEventGroupIInternal
        CHECK_RESULT(((EventGroupI *)eventgroup_node)->buildSoundBankList());
    }

    /*
        Get the language index for the project based on the user setting.
    */
    CHECK_RESULT(project->getLanguageIndex(project->m_eventsystem->m_currentlanguage, &project->m_currentlanguage));

    /*
        Calc soundbank usage for music system
    */
    if (project->m_hasmusicdata)
    {
        CHECK_RESULT(CoreSegmentRepository::repository()->postLoadFixup());
    }

    return FMOD_OK;
}

FMOD_RESULT PostLoadFixupVisitor::visitSoundBankInternal( SoundBank* soundbank )
{
    CHECK_RESULT(soundbank->init(g_eventsystemi->m_mediapath,
                                 m_fevpath, m_fevpathfirst));
    return FMOD_OK;
}

FMOD_RESULT PostLoadFixupVisitor::visitEventParameterDefInternal( EventParameterDef* def )
{
    if (!FMOD_strcmp(def->m_name, EVENTPARAMETER_AUTONAME_DISTANCE))
    {
        def->m_flags |= EVENTPARAMETERDEF_FLAGS_DISTANCE;
    }
    else if (!FMOD_strcmp(def->m_name, EVENTPARAMETER_AUTONAME_LISTENER_ANGLE))
    {
        def->m_flags |= EVENTPARAMETERDEF_FLAGS_LISTENER_ANGLE;
    }
    else if (!FMOD_strcmp(def->m_name, EVENTPARAMETER_AUTONAME_EVENT_ANGLE))
    {
        def->m_flags |= EVENTPARAMETERDEF_FLAGS_EVENT_ANGLE;
    }

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::loadLegacyFEV(File* file, const char *name_or_data,
                                        FMOD_EVENT_LOADINFO *loadinfo,
                                        EventProject** project)
{
    unsigned int   fileversion;               // Loading context - needs to be passed down to all readers - put this in EventProject?
    TypedMemPool  *pool = 0;
    TypedMemPool::TypeTable localTypeTable;
    EventProjectI *newproject = 0;

    unsigned int   sizeof_sounddef_pool = 0;

    /*
        Read file version and make sure we can handle it
    */
    CHECK_RESULT(file->read(&fileversion, 4, 1));

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::load", "fileversion = 0x%08x (0x%08x, 0x%08x)\n", fileversion, OLDEST_SUPPORTED_FEV_FILEVERSION, NEWEST_SUPPORTED_FEV_FILEVERSION));

    if (fileversion < OLDEST_SUPPORTED_FEV_FILEVERSION)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::load", "OLDEST_SUPPORTED_FEV_FILEVERSION\n"));
        return FMOD_ERR_VERSION;
    }

    if (fileversion > NEWEST_SUPPORTED_FEV_FILEVERSION)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::load", "NEWEST_SUPPORTED_FEV_FILEVERSION\n"));
        return FMOD_ERR_VERSION;
    }

//=======================================================================================================
//=======================================================================================================
//=======================================================================================================

    /*
        Read sizeof SoundDef pool. It's written to the FEV twice - once 32bit and once 64bit.
    */
    if (fileversion >= 0x002E0000)
    {
        CHECK_RESULT(file->read(&sizeof_sounddef_pool, 4, 1));
    }

    if (fileversion >= 0x00320000)
    {
#if defined(PLATFORM_64BIT)
        // use 64-bit size instead
        CHECK_RESULT(file->read(&sizeof_sounddef_pool, 4, 1));
#else
        // skip 64-bit size
        CHECK_RESULT(file->seek(4, SEEK_CUR));
#endif
    }

    /*
        Read object count table for pooled allocs
    */
    if (fileversion >= 0x00400000)
    {
        int objectCounts[OBJECTCOUNT_MAX] = {0};
        CHECK_RESULT(readObjectCountTable(file, objectCounts));

        localTypeTable[TYPEID_EVENTPROJECTI].mMax = objectCounts[OBJECTCOUNT_EVENTPROJECT];
        localTypeTable[TYPEID_EVENTI].mMax = objectCounts[OBJECTCOUNT_EVENTSIMPLE]
                                         + objectCounts[OBJECTCOUNT_EVENTCOMPLEX];
        localTypeTable[TYPEID_EVENTENVELOPEPOINT_PTR].mMax = objectCounts[OBJECTCOUNT_EVENTENVELOPEPOINT];
        localTypeTable[TYPEID_EVENTSOUND].mMax = objectCounts[OBJECTCOUNT_EVENTSOUND];
        localTypeTable[TYPEID_EVENTSOUNDDEF].mMax = objectCounts[OBJECTCOUNT_EVENTSOUND];
        localTypeTable[TYPEID_EVENTPARAMETERI].mMax = objectCounts[OBJECTCOUNT_EVENTPARAMETER];
        localTypeTable[TYPEID_EVENTPARAMETERDEF].mMax = objectCounts[OBJECTCOUNT_EVENTPARAMETER];
        localTypeTable[TYPEID_EVENTLAYER].mMax = objectCounts[OBJECTCOUNT_EVENTLAYER];
        localTypeTable[TYPEID_EVENTENVELOPE].mMax = objectCounts[OBJECTCOUNT_EVENTENVELOPE];
        localTypeTable[TYPEID_EVENTENVELOPEDEF].mMax = objectCounts[OBJECTCOUNT_EVENTENVELOPE];
        localTypeTable[TYPEID_CHAR].mMax = objectCounts[OBJECTCOUNT_CHAR_EVENTPROJECT_NAME]
                                         + objectCounts[OBJECTCOUNT_CHAR_SOUNDBANK_NAME]
                                         + objectCounts[OBJECTCOUNT_CHAR_EVENTGROUP_NAME]
                                         + objectCounts[OBJECTCOUNT_CHAR_USERPROPERTY_NAME]
                                         + objectCounts[OBJECTCOUNT_CHAR_USERPROPERTY_VALUE]
                                         + objectCounts[OBJECTCOUNT_CHAR_EVENTPARAMETER_NAME]
                                         + objectCounts[OBJECTCOUNT_CHAR_EVENT_NAME];

        pool = EventSystem_Object_Alloc(TypedMemPool);
        if(!pool)
        {
            return FMOD_ERR_MEMORY;
        }

        CHECK_RESULT(pool->init(&localTypeTable));
    }

    newproject = EventMemPool_new(pool, EventProjectI);
    if (!newproject)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<EventProjectI> newprojectCleanup(newproject);

    newproject->m_mempool = pool;
    newproject->m_eventsystem = this;
    unsigned int projectid = 0;
    CHECK_RESULT(generateProjectId(&projectid));
    newproject->setId(projectid);
    newproject->m_numlanguages = 1;

    if (FMOD_MEMBER_EXISTS(loadinfo, sizeof_instancepool_simple))
    {
        if (loadinfo->sizeof_instancepool_simple)
        {
            CHECK_RESULT(newproject->createInstancePool(loadinfo->sizeof_instancepool_simple));
        }
    }

    CHECK_RESULT(readLegacyData(file, name_or_data,
                                loadinfo, fileversion, sizeof_sounddef_pool,
                                newproject));

    if(pool)
    {
        // there should be no more allocations beyond this point
        // this makes sure we don't use localTypeTable after it has gone out of scope
        pool->endAllocation();
    }

    // do some post-processing of event data
    {
        PostLoadFixupVisitor visitor(name_or_data, loadinfo);
        CHECK_RESULT(newproject->accept( &visitor ));
    }

    if (project)
    {
        *project = newproject;
    }

    newprojectCleanup.releasePtr();

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::load", "done.\n"));

    return FMOD_OK;
}



FMOD_RESULT EventSystemI::readLegacyData(File* file, const char *name_or_data,
                                         FMOD_EVENT_LOADINFO *loadinfo,
                                         int fileversion,
                                         unsigned int sizeof_sounddef_pool,
                                         EventProjectI* newproject)
{
    FMOD_RESULT    result = FMOD_OK;

    unsigned int   i, name_len;

    unsigned int   new_num_eventtable_entries;
    unsigned int   new_num_loadedevents;

    bool           comp_data_present = false;

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    AutoClose<MusicSystemI> musicsystem_cleanup;
    MusicSettings *musicsettings = 0;
    AutoFree musicsettings_cleanup;
    #endif

    m_project_numevents = 0;

    if (fileversion >= 0x00190000)
    {
        CHECK_RESULT(file->read(&name_len, 4, 1));

        newproject->m_name = EventMemPool_newArray(newproject->m_mempool, char, name_len);
        if (!newproject->m_name)
        {
            return FMOD_ERR_MEMORY;
        }

        CHECK_RESULT(file->read(newproject->m_name, 1, name_len));
    }
    else
    {
        if (isLoadFromMemory(loadinfo))
        {
            newproject->m_name =  EventMemPool_newArray(newproject->m_mempool, char, 1);
            if (!newproject->m_name)
            {
                return FMOD_ERR_MEMORY;
            }
            newproject->m_name[0] = 0;
        }
        else
        {
            for (i=FMOD_strlen(name_or_data); (i > 0) && (name_or_data[i] != '/'); i--) ;
            if (i > 0)
            {
                i++;
            }
            char *projectname = (char *)&name_or_data[i];

            newproject->m_name =  EventMemPool_newArray(newproject->m_mempool, char, FMOD_strlen(projectname) + 1);
            if (!newproject->m_name)
            {
                return FMOD_ERR_MEMORY;
            }
            FMOD_strcpy(newproject->m_name, projectname);

            for (i=FMOD_strlen(newproject->m_name); (i > 0) && (newproject->m_name[i] != '.'); i--) ;
            if (i > 0)
            {
                newproject->m_name[i] = 0;
            }
        }
    }

    /*
        Don't allow the same project to be loaded more than once
    */
    {
        LinkedListNode *projectnode;

        for (projectnode = m_eventprojecthead.getNext(); projectnode != &m_eventprojecthead; projectnode = projectnode->getNext())
        {
            EventProjectI *project = (EventProjectI *)projectnode;

            /*
                If a project with this name already exists, bail out
            */
            if (!FMOD_strcmp(project->m_name, newproject->m_name))
            {
                return FMOD_ERR_EVENT_ALREADY_LOADED;
            }
        }
    }
    
    /*
        READ SOUNDBANKS
    */
    {
        unsigned int num_soundbanks, num_languages = 1;

        result = file->read(&num_soundbanks, 4, 1);
        GOTO_EVENTSYSTEMI_LOAD_ERROR;

        if (fileversion >= 0x00410000)
        {
            //FIXME: Check that the number of languages is less than FMOD_EVENT_SOUNDBANK_MAXLANGUAGES
            // or change the way fsb_suffixes are stored in the soundbank.
            result = file->read(&num_languages, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;
        }

        if (num_soundbanks)
        {
            newproject->m_soundbankmemory = (SoundBank *)EventSystem_Memory_Alloc(num_soundbanks * sizeof(SoundBank));
            if (!newproject->m_soundbankmemory)
            {
                result = FMOD_ERR_MEMORY;
                goto EVENTSYSTEMI_LOAD_ERROR;
            }

            newproject->m_sizeof_soundbankmemory = num_soundbanks * sizeof(SoundBank);
        }

        SoundBank *soundbankmemory_ptr = newproject->m_soundbankmemory;

        for (i=0; i < num_soundbanks; i++)
        {
            SoundBank *soundbank;
            
            soundbank = soundbankmemory_ptr;
            new (soundbank) SoundBank;
            
            soundbankmemory_ptr++;

            soundbank->m_project = newproject;
            soundbank->addBefore(&newproject->m_soundbankhead);

            if (FMOD_MEMBER_EXISTS(loadinfo, encryptionkey))
            {
                if (loadinfo->encryptionkey)
                {
                    soundbank->m_encryptionkey = EventSystem_strdup(loadinfo->encryptionkey);
                    if (!soundbank->m_encryptionkey)
                    {
                        result = FMOD_ERR_MEMORY;
                        goto EVENTSYSTEMI_LOAD_ERROR;
                    }
                }
            }

            result = file->read(&soundbank->m_mode, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            if (fileversion >= 0x00140000)
            {
                result = file->read(&soundbank->m_maxstreams, 4, 1);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
            }
            else
            {
                soundbank->m_maxstreams = m_maxstreamsperbank;
            }

            if (fileversion >= 0x003d0000)
            {
                unsigned int count;
                
                for (count = 0; count < num_languages; count++)
                {
                    result = file->read(&soundbank->m_fsbhash[count], 1, 8); //to preser
                    GOTO_EVENTSYSTEMI_LOAD_ERROR;
                    
                    if (fileversion >= 0x00410000)
                    {
                        result = file->read(&soundbank->m_fsbsuffix[count].index(), 4, 1);
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;
                    }
                }
            }
            else
            {
                soundbank->m_fsbhash[0] = 0;
            }

            result = file->read(&name_len, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            soundbank->m_name = EventMemPool_newArray(newproject->m_mempool, char, name_len);
            if (!soundbank->m_name)
            {
                result = FMOD_ERR_MEMORY;
                goto EVENTSYSTEMI_LOAD_ERROR;
            }
            result = file->read(soundbank->m_name, 1, name_len);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;
        }
    }

    /*
        READ CATEGORIES
    */
    result = m_mastercategory->load(file, fileversion, loadinfo, 0, 0);
    GOTO_EVENTSYSTEMI_LOAD_ERROR;

    /*
        READ EVENT GROUPS
    */
    {
        unsigned int num_eventgroups, eventgroup_count;

        new_num_eventtable_entries = m_num_eventtable_entries;

        result = file->read(&num_eventgroups, 4, 1);
        GOTO_EVENTSYSTEMI_LOAD_ERROR;

        if (num_eventgroups)
        {
            newproject->m_eventgroupmemory = (EventGroupI *)EventSystem_Memory_Alloc(num_eventgroups * sizeof(EventGroupI));
            if (!newproject->m_eventgroupmemory)
            {
                result = FMOD_ERR_MEMORY;
                goto EVENTSYSTEMI_LOAD_ERROR;
            }

            newproject->m_sizeof_eventgroupmemory = num_eventgroups * sizeof(EventGroupI);
        }

        EventGroupI *eventgroupmemory_ptr = newproject->m_eventgroupmemory;

        for (eventgroup_count = 0; eventgroup_count < num_eventgroups; eventgroup_count++)
        {
            EventGroupI *eventgroupi;
            
            eventgroupi = eventgroupmemory_ptr;
            new (eventgroupi) EventGroupI;
            eventgroupmemory_ptr++;

            eventgroupi->init();

            eventgroupi->addBefore(&newproject->m_eventgrouphead);
            eventgroupi->m_index = newproject->m_eventgrouphead.count() - 1;
            eventgroupi->m_project = newproject;
            eventgroupi->m_project->m_numeventgroups++;

            result = eventgroupi->load(file, fileversion, loadinfo, &new_num_eventtable_entries);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;
        }
    }

    if (sizeof_sounddef_pool)
    {
        newproject->m_sounddef_pool = FMOD_Object_Alloc(SimpleMemPool);
        if (!newproject->m_sounddef_pool)
        {
            result = FMOD_ERR_MEMORY;
            goto EVENTSYSTEMI_LOAD_ERROR;
        }
        if (!newproject->m_sounddef_pool->init(sizeof_sounddef_pool))
        {
            result = FMOD_ERR_MEMORY;
            goto EVENTSYSTEMI_LOAD_ERROR;
        }
    }

    /*
        Read SoundDefDefs and SoundDefs
    */
    {
        unsigned int num_sounddefs, num_sounddefdefs;

        if (fileversion >= 0x002E0000)
        {
            /*
                READ SOUNDDEFDEFS
            */
            result = file->read(&num_sounddefdefs, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            if (num_sounddefdefs)
            {
                newproject->m_sizeof_sounddefdefmemory = num_sounddefdefs * sizeof(SoundDefDef);

                newproject->m_sounddefdefmemory = (SoundDefDef *)EventSystem_Memory_Alloc(newproject->m_sizeof_sounddefdefmemory);
                if (!newproject->m_sounddefdefmemory)
                {
                    result = FMOD_ERR_MEMORY;
                    goto EVENTSYSTEMI_LOAD_ERROR;
                }
            }

            SoundDefDef *sounddefdefmemory_ptr = newproject->m_sounddefdefmemory;
            unsigned int sounddefdef_count;

            for (sounddefdef_count=0; sounddefdef_count < num_sounddefdefs; sounddefdef_count++)
            {
                SoundDefDef *sounddefdef;

                sounddefdef = sounddefdefmemory_ptr;
                new (sounddefdef) SoundDefDef;
                sounddefdefmemory_ptr++;

                result = readSoundDefDef(file, fileversion, sounddefdef);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
            }
        }

        /*
            READ SOUNDDEFS
        */
        result = file->read(&num_sounddefs, 4, 1);
        GOTO_EVENTSYSTEMI_LOAD_ERROR;

        if (num_sounddefs)
        {
            newproject->m_sizeof_sounddefmemory = num_sounddefs * sizeof(SoundDef);

            newproject->m_sounddefmemory = (SoundDef *)EventSystem_Memory_Alloc(newproject->m_sizeof_sounddefmemory);
            if (!newproject->m_sounddefmemory)
            {
                result = FMOD_ERR_MEMORY;
                goto EVENTSYSTEMI_LOAD_ERROR;
            }
        }

        if (fileversion < 0x002E0000)
        {
            num_sounddefdefs = num_sounddefs;

            if (num_sounddefdefs)
            {
                newproject->m_sounddefdefmemory = (SoundDefDef *)EventSystem_Memory_Alloc(num_sounddefdefs * sizeof(SoundDefDef));
                if (!newproject->m_sounddefdefmemory)
                {
                    result = FMOD_ERR_MEMORY;
                    goto EVENTSYSTEMI_LOAD_ERROR;
                }
            }
        }

        SoundDef    *sounddefmemory_ptr    = 0;
        SoundDefDef *sounddefdefmemory_ptr = newproject->m_sounddefdefmemory;

        sounddefmemory_ptr    = newproject->m_sounddefmemory;
        sounddefdefmemory_ptr = newproject->m_sounddefdefmemory;

        unsigned int sounddef_count;
        for (sounddef_count=0; sounddef_count < num_sounddefs; sounddef_count++)
        {
            int entry_count, numentriesinfile, defindex;
            SoundDef *sounddef;

            sounddef = sounddefmemory_ptr;
            new (sounddef) SoundDef;
            sounddefmemory_ptr++;

            if (fileversion >= 0x00410000)
            {
                result = file->read(&sounddef->m_name.index(), 4, 1);   // string index - will be fixed up later
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
            }
            else
            {
                result = file->read(&name_len, 4, 1);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
                sounddef->m_name = (char *)SimpleMemPool_alloc(newproject->m_sounddef_pool, name_len);
                if (!sounddef->m_name)
                {
                    result = FMOD_ERR_MEMORY;
                    goto EVENTSYSTEMI_LOAD_ERROR;
                }
                result = file->read(sounddef->m_name, 1, name_len);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
            }

            if (fileversion >= 0x002E0000)
            {
                /*
                    If we do have a SoundDefDef dictionary, dereference it now...
                */
                result = file->read(&defindex, 4, 1);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
                sounddef->m_def = &newproject->m_sounddefdefmemory[defindex];
            }
            else
            {
                /*
                    ...else read in a SoundDefDef for every single SoundDef and dereference it
                */
                SoundDefDef *sounddefdef = sounddefdefmemory_ptr;
                new (sounddefdef) SoundDefDef;
                sounddefdefmemory_ptr++;
                sounddef->m_def = sounddefdef;
                result = readSoundDefDef(file, fileversion, sounddefdef);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
            }

            result = file->read(&numentriesinfile, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;
            sounddef->m_numentries = numentriesinfile;

            if (FMOD_MEMBER_EXISTS(loadinfo, sounddefentrylimit))
            {
                if (sounddef->m_numentries && ((loadinfo->sounddefentrylimit > 0.0f) && (loadinfo->sounddefentrylimit < 1.0f)))
                {
                    sounddef->m_numentries = (int)(((float)sounddef->m_numentries * loadinfo->sounddefentrylimit) + 0.5f);
                    if (!sounddef->m_numentries)
                    {
                        sounddef->m_numentries = 1;
                    }
                }
            }

            if (sounddef->m_numentries)
            {
                sounddef->m_entry = (SoundDefWaveform *)SimpleMemPool_calloc(newproject->m_sounddef_pool, ((sizeof(SoundDefWaveform) + 3) & ~3) * sounddef->m_numentries);
                if (!sounddef->m_entry)
                {
                    result = FMOD_ERR_MEMORY;
                    goto EVENTSYSTEMI_LOAD_ERROR;
                }
            }

            for (entry_count=0; entry_count < numentriesinfile; entry_count++)
            {
                int entry_type, weight;
                SoundDefWaveform tempentry;

                result = file->read(&entry_type, 4, 1);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;

                if (fileversion >= 0x000e0000)
                {
                    result = file->read(&weight, 4, 1);
                    GOTO_EVENTSYSTEMI_LOAD_ERROR;
                }
                else
                {
                    weight = 100;
                }

                if (entry_type == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
                {
                    SoundDefWaveform *sounddefwaveform = &tempentry;

                    new (sounddefwaveform) SoundDefWaveform;

                    if (fileversion >= 0x00110000)
                    {
                        sounddefwaveform->m_weight = weight;
                    }
                    else
                    {
                        sounddefwaveform->m_weight = 100;
                    }

                    if (fileversion >= 0x00410000)
                    {
                        char filename[256];

                        result = file->read(&name_len, 4, 1);
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;
                        result = file->read(filename, 1, name_len);
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;

                        if ((m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER) ||
                            (m_initflags & FMOD_EVENT_INIT_DETAILED_SOUNDDEF_INFO))
                        {
                            sounddefwaveform->m_sourcefilename = FMOD_strdup(filename);
                        }

                        result = file->read(&sounddefwaveform->m_soundbank.index(), 4, 1);          // soundbank index
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;
                    }
                    else
                    {
                        char filename[256];
                        char soundbankname[256];

                        result = file->read(&name_len, 4, 1);
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;
                        result = file->read(filename, 1, name_len);
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;
                        result = file->read(&name_len, 4, 1);
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;
                        result = file->read(soundbankname, 1, name_len);
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;

                        if ((m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER) ||
                            (m_initflags & FMOD_EVENT_INIT_DETAILED_SOUNDDEF_INFO))
                        {
                            sounddefwaveform->m_sourcefilename = FMOD_strdup(filename);
                        }

                        if (!(m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER))
                        {
                            result = newproject->getSoundbank(soundbankname, &sounddefwaveform->m_soundbank.pointer());
                            GOTO_EVENTSYSTEMI_LOAD_ERROR;
                        }
                    }

                    result = file->read(&sounddefwaveform->m_subsoundindex, 4, 1);
                    GOTO_EVENTSYSTEMI_LOAD_ERROR;

                    if (fileversion >= 0x00080000)
                    {
                        result = file->read(&sounddefwaveform->m_lengthms, 4, 1);
                        GOTO_EVENTSYSTEMI_LOAD_ERROR;
                    }
                    else
                    {
                        sounddefwaveform->m_lengthms = 0;
                    }
                }
                else if (entry_type == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_OSCILLATOR)
                {
                    SoundDefOscillator *sounddefoscillator = (SoundDefOscillator *)&tempentry;

                    new (sounddefoscillator) SoundDefOscillator;

                    sounddefoscillator->m_weight = weight;

                    result = file->read(&sounddefoscillator->m_osctype, 4, 1);
                    GOTO_EVENTSYSTEMI_LOAD_ERROR;
                    result = file->read(&sounddefoscillator->m_frequency, 4, 1);
                    GOTO_EVENTSYSTEMI_LOAD_ERROR;
                }
                else if (entry_type == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL)
                {
                    SoundDefNull *sounddefnull = (SoundDefNull *)&tempentry;

                    new (sounddefnull) SoundDefNull;

                    sounddefnull->m_weight = weight;
                }
                else if (entry_type == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_PROGRAMMER)
                {
                    SoundDefProgrammer *sounddefprogrammer = (SoundDefProgrammer *)&tempentry;

                    new (sounddefprogrammer) SoundDefProgrammer;

                    sounddefprogrammer->m_weight = weight;
                }

                if (entry_count < sounddef->m_numentries)
                {
                    FMOD_memcpy(&sounddef->m_entry[entry_count], &tempentry, sizeof(SoundDefWaveform));
                }
            }

            // create shuffle table if needed
            if(sounddef->m_def->playlistMode() == SoundDefPlaylistSettings::Shuffle &&
                sounddef->m_def->shuffleGlobal() &&
                sounddef->m_numentries > 1)
            {
                sounddef->m_shuffletable = (int *)EventSystem_Memory_Calloc(sounddef->m_numentries * sizeof(int));
                if (!sounddef->m_shuffletable)
                {
                    result = FMOD_ERR_MEMORY;
                    goto EVENTSYSTEMI_LOAD_ERROR;
                }

                for (int i=0; i < sounddef->m_numentries; i++)
                {
                    sounddef->m_shuffletable[i] = i;
                }
            }

            sounddef->m_def->m_project = newproject;
            sounddef->addBefore(&newproject->m_sounddefhead);
        }

        /*
            Dereference soundnames to sounddefs
        */
        LinkedListNode *eventgroup_node;
        for (eventgroup_node = newproject->m_eventgrouphead.getNext(); eventgroup_node != &newproject->m_eventgrouphead; eventgroup_node = eventgroup_node->getNext())
        {
            EventGroupI *eventgroupi = (EventGroupI *)eventgroup_node;
            result = newproject->dereferenceSoundnames(fileversion, eventgroupi);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;
        }
    }

    /*
        Read reverb definitions
    */ 
    if (fileversion >= 0x00150000)
    {
        unsigned int  num_reverbdefs=0;
        unsigned int  deprecated_field;
        result = file->read(&num_reverbdefs, 4, 1);
        GOTO_EVENTSYSTEMI_LOAD_ERROR;

        for (int reverbdef_count=0; reverbdef_count < (int)num_reverbdefs; reverbdef_count++)
        {
            ReverbDef *reverbdef = EventSystem_Object_Alloc(ReverbDef);
            if (!reverbdef)
            {
                result = FMOD_ERR_MEMORY;
                goto EVENTSYSTEMI_LOAD_ERROR;
            }

            AutoRelease<ReverbDef> reverbdef_cleanup(reverbdef);

            result = file->read(&name_len, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            reverbdef->m_name = (char *)EventSystem_Memory_Calloc(name_len);
            if (!reverbdef->m_name)
            {
                result = FMOD_ERR_MEMORY;
                goto EVENTSYSTEMI_LOAD_ERROR;
            }

            result = file->read(reverbdef->m_name, 1, name_len);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;
            
            //
            // I3DL2
            //
            result = file->read(&reverbdef->m_props.Room, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.RoomHF, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&deprecated_field, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.DecayTime, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.DecayHFRatio, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.Reflections, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.ReflectionsDelay, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.Reverb, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.ReverbDelay, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.Diffusion, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.Density, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.HFReference, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            if (fileversion >= 0x001c0000)
            {
                result = file->read(&reverbdef->m_props.RoomLF, 4, 1);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;

                result = file->read(&reverbdef->m_props.LFReference, 4, 1);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
            }

            //
            // non-I3DL2
            //
            result = file->read(&reverbdef->m_props.Instance, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.Environment, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&deprecated_field, 4, 1);               // EnvSize
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.EnvDiffusion, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.RoomLF, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.DecayLFRatio, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            for(i=0;i<3;i++)
            {
                result = file->read(&deprecated_field, 4, 1);           // Reflections Pan
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
            }

            for(i=0;i<3;i++)
            {
                result = file->read(&deprecated_field, 4, 1);           // Reverb Pan
                GOTO_EVENTSYSTEMI_LOAD_ERROR;
            }

            result = file->read(&deprecated_field, 4, 1);               // Echo Time
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&deprecated_field, 4, 1);               // Echo Depth
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.ModulationTime, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.ModulationDepth, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&deprecated_field, 4, 1);               // AirAbsorptionHF
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.LFReference, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            result = file->read(&reverbdef->m_props.Flags, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            ReverbDef *rd = NULL;
            result = getReverbDef(reverbdef->m_name, &rd);
            if (result == FMOD_OK)
            {
                rd->release();
            }

            reverbdef->addBefore(&m_reverbdefhead);            
            reverbdef_cleanup.releasePtr();

            reverbdef->m_eventproject = newproject;
        }
    }

    result = newproject->createEventTable(m_project_numevents, 0);
    GOTO_EVENTSYSTEMI_LOAD_ERROR;

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    if (fileversion >= 0x002F0000)
    {
    	unsigned int comp_end = 0, comp_pos = 0;

	    /*
		    Composition data
	    */
	    do
	    {
		    ChunkHeader header;

		    result = file->read(&header.size, 4, 1);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

		    result = file->read(&header.tag, 4, 1); 
            GOTO_EVENTSYSTEMI_LOAD_ERROR;

            if (fileversion < 0x00300000)
            {
                // header tag was written big-endian in old versions
                header.tag = FMOD_SWAPENDIAN_DWORD(header.tag);
            }

            if(m_hasmusicdata && header.hasData())
            {
		        switch(header.tag)
		        {
		        case CHUNKTAG_COMPOSITION_CONTAINER:
		        case CHUNKTAG_MUSIC_SETTINGS:
                    // These tags are present in all projects
                    break;
                default:
                    // we currently don't support loading multiple
                    // projects with music data
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::load", "\n\nERROR: Music data already loaded! FMOD currently only supports loading one project containing music data at a time.\n\n"));
                    result = FMOD_ERR_UNSUPPORTED;
                    goto EVENTSYSTEMI_LOAD_ERROR;
                }
            }

		    switch(header.tag)
		    {
		    case CHUNKTAG_COMPOSITION_CONTAINER :
			    result = file->tell(&comp_end);
                GOTO_EVENTSYSTEMI_LOAD_ERROR;

			    comp_end += header.getDataSize();

                if(header.hasData())
                {
                    if(!CoreLinkRepository::repository()
                       || !CoreCueRepository::repository()
                       || !CoreParameterRepository::repository()
                       || !CoreSceneRepository::repository()
                       || !CoreThemeRepository::repository()
                       || !CoreTimelineRepository::repository()
                       || !CoreSegmentRepository::repository())
                    {
                        // not enough memory for composition repositories
                        result = FMOD_ERR_MEMORY;
                        goto EVENTSYSTEMI_LOAD_ERROR;
                    }
                }
			    break;

		    case CHUNKTAG_MUSIC_SETTINGS:
                result = readMusicSettingsChunk(header, file, fileversion, &musicsettings);
                musicsettings_cleanup = musicsettings;
			    break;
		    case CHUNKTAG_LINK_CONTAINER:
			    result = CoreLinkRepository::repository()->readChunk(header, file, fileversion);
                comp_data_present = true;
			    break;
            case CHUNKTAG_CUE_CONTAINER:
                result = CoreCueRepository::repository()->readChunk(header, file, fileversion);
                comp_data_present = true;
                break;
		    case CHUNKTAG_PARAMETER_CONTAINER:
			    result = CoreParameterRepository::repository()->readChunk(header, file, fileversion);
                comp_data_present = true;
			    break;
		    case CHUNKTAG_SCENE_CONTAINER:
			    result = CoreSceneRepository::repository()->readChunk(header, file, fileversion);
                comp_data_present = true;
			    break;
		    case CHUNKTAG_THEME_CONTAINER:
			    result = CoreThemeRepository::repository()->readChunk(header, file, fileversion);
                comp_data_present = true;
			    break;
			case CHUNKTAG_TIMELINE_CONTAINER:
				result = CoreTimelineRepository::repository()->readChunk(header, file, fileversion);
                comp_data_present = true;
				break;
		    case CHUNKTAG_SEGMENT_CONTAINER:
			    result = CoreSegmentRepository::repository()->readChunk(header, file, fileversion);
                comp_data_present = true;
			    break;

		    default:
			    // Skip over unsupported chunk
				result = file->seek(header.getDataSize(), SEEK_CUR);
			    break;
		    }

		    if (result != FMOD_OK)
		    {
			    goto EVENTSYSTEMI_LOAD_ERROR;
		    }

            if (comp_data_present)
            {
                m_musicproject = newproject;
            }

		    result = file->tell(&comp_pos);
            GOTO_EVENTSYSTEMI_LOAD_ERROR;
	    }
	    while(comp_pos < comp_end);

        m_hasmusicdata |= comp_data_present;
        
        newproject->m_hasmusicdata = comp_data_present;
    }
    #endif


//=================================================================================================================
//=================================================================================================================
//=================================================================================================================

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    if (!m_musicsystem->ready() && comp_data_present)
    {
		/*
			Initialize music system
		*/
        if(!Composition_GetCoreFactory())
        {
		    RuntimeCoreFactory *factory = EventSystem_Object_Alloc(RuntimeCoreFactory);
		    if (!factory)
		    {
                result = FMOD_ERR_MEMORY;
                goto EVENTSYSTEMI_LOAD_ERROR;
		    }
		    Composition_SetCoreFactory(factory);
        }

        // pipe music system output through the music channelgroup
        ChannelGroup *channelgroup;
        result = m_musiccategory->getChannelGroup(&channelgroup);
        GOTO_EVENTSYSTEMI_LOAD_ERROR;

        result = m_musicsystem->initMusicEngine(channelgroup, musicsettings);
        GOTO_EVENTSYSTEMI_LOAD_ERROR;

        musicsettings_cleanup.releasePtr();
        musicsystem_cleanup = m_musicsystem;
    }
    #endif
    
    if (m_num_loadedevents + m_project_numevents >= 1<<EVENTHANDLE_ID_BITS)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "EventSystemI::readLegacyData", "Error! Loading this project has made FMOD exceed its event limit of %d events.  Attempted to store %d events.  Contact support or reduce event count.\n", 1<<EVENTHANDLE_ID_BITS, m_num_loadedevents + m_project_numevents));

        result = FMOD_ERR_MEMORY;
        GOTO_EVENTSYSTEMI_LOAD_ERROR;
    }

    new_num_loadedevents = m_num_loadedevents + m_project_numevents;
    m_num_loadedevents = new_num_loadedevents;
    newproject->addBefore(&g_eventsystemi->m_eventprojecthead);

    /*
        Rebuild event table with the new size
        This should be the last thing we do here! Don't do anything that could fail after calling this function
    */
    result = rebuildEventTable(new_num_eventtable_entries, new_num_loadedevents);
    GOTO_EVENTSYSTEMI_LOAD_ERROR;

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    musicsystem_cleanup.releasePtr();
    #endif

    return FMOD_OK;

EVENTSYSTEMI_LOAD_ERROR:
    return result;
}


static inline bool operator==(const FMOD_GUID &lhs, const FMOD_GUID &rhs)
{
    return lhs.Data1 == rhs.Data1 &&
           lhs.Data2 == rhs.Data2 &&
           lhs.Data3 == rhs.Data3 &&
           FMOD_memcmp(lhs.Data4, rhs.Data4, 8) == 0;
}


static inline bool operator!=(const FMOD_GUID &lhs, const FMOD_GUID &rhs)
{
    return !(lhs == rhs);
}


static bool compareEventGUIDs(const void *guid, void *event)
{
    EventI *eventi = static_cast<EventI *>(event);

    return *static_cast<const FMOD_GUID *>(guid) == *eventi->get_guid();
}


/*
    This is Bob Jenkins' One-at-a-Time Hash from:
    http://burtleburtle.net/bob/hash/doobs.html

    Also mentioned in Wikipedia at:
    http://en.wikipedia.org/wiki/Hash_table#Choosing_a_good_hash_function
*/
unsigned int oneAtATimeHash(const unsigned char *key, unsigned int len)
{
    unsigned int hash, i;

    for(hash = 0, i = 0; i < len; ++i)
    {
        hash += key[i];
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }

    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);

    return hash;
} 


static size_t hashGUID(const void *guid)
{
    return oneAtATimeHash(static_cast<const unsigned char *>(guid), sizeof(FMOD_GUID));
}


FMOD_RESULT EventSystemI::rebuildGUIDTable(unsigned int num_eventtable_entries, unsigned int num_loadedevents)
{
    BucketHash newhash;

    CHECK_RESULT(newhash.init(num_loadedevents, compareEventGUIDs, hashGUID));

    const FMOD_GUID GUID_ZERO = {0};

    for(unsigned int i = 0; i < num_eventtable_entries; ++i)
    {
        EventI *event = m_eventtable[i];

        // a GUID of all zeros means there was no GUID in the FEV
        if(event && *event->get_guid() != GUID_ZERO)
        {
            EventI *existing = (EventI *)newhash.find(event->get_guid());

            if(existing)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                      "EventSystemI::rebuildGUIDTable",
                      "Error! Event '%s' has the same GUID as event '%s'!\n",
                      event->get_name(), existing->get_name()));

                return FMOD_ERR_EVENT_GUIDCONFLICT;
            }
            else
            {
                CHECK_RESULT(newhash.insert(event->get_guid(), event));
            }
        }
    }

    CHECK_RESULT(newhash.moveTo(m_eventguidhash));

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::rebuildEventTable(unsigned int num_eventtable_entries, unsigned int num_loadedevents)
{
    FMOD_RESULT result = createEventTable(num_eventtable_entries);
    if (result != FMOD_OK)
    {
        return result;
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::rebuildEventTable", "%d entries\n", num_eventtable_entries));

    if (m_initflags & FMOD_EVENT_INIT_USE_GUIDS)
    {
        result = rebuildGUIDTable(num_eventtable_entries, num_loadedevents);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    m_num_eventtable_entries = num_eventtable_entries;

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::createEventTable(unsigned int num_eventtable_entries, EventGroupI *eventgroup)
{
    FMOD_RESULT     result;
    LinkedListNode *node;
    EventGroupI    *eg;
    EventI         *event;

    if (!eventgroup)
    {
        for (LinkedListNode *projectnode = m_eventprojecthead.getNext(); projectnode != &m_eventprojecthead; projectnode = projectnode->getNext())
        {
            EventProjectI *project = (EventProjectI *)projectnode;

            for (node = project->m_eventgrouphead.getNext(); node != &project->m_eventgrouphead; node = node->getNext())
            {
                eg = (EventGroupI *)node;

                result = createEventTable(num_eventtable_entries, eg);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }
    }
    else
    {
        if (eventgroup->m_eventgrouphead)
        {
            for (node = eventgroup->m_eventgrouphead->getNext(); node != eventgroup->m_eventgrouphead; node = node->getNext())
            {
                eg = (EventGroupI *)node;

                result = createEventTable(num_eventtable_entries, eg);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }

        for (node = eventgroup->m_eventhead.getNext(); node != &eventgroup->m_eventhead; node = node->getNext())
        {
            event = (EventI *)node;
            setEventTableEntry(num_eventtable_entries, event->get_systemid(), event);
        }
    }

    return FMOD_OK;
}


void EventSystemI::setEventTableEntry(unsigned int num_eventtable_entries, unsigned int systemid, EventI *event)
{
    /* systemid can be >= m_numeventtableentries after an event is loaded, but
       before rebuildEventTable has been called (e.g. if EventSystemI::load is
       aborting due to an error)
     */
    if (systemid < num_eventtable_entries)
    {
        m_eventtable[systemid] = event;
    }
}


unsigned int EventSystemI::getEventID(unsigned int *new_num_eventtable_entries)
{
    if (m_eventtable)
    {
        for (unsigned int i=0; i < m_num_eventtable_entries; i++)
        {
            if (!m_eventtable[i])
            {
                m_eventtable[i] = (EventI *)0xface0ff;
                return i;
            }
        }
    }

    return ((*new_num_eventtable_entries)++);
}


FMOD_RESULT EventSystemI::setFlags(unsigned int flags)
{
    if (flags & (EVENTSYSTEM_FLAGS_ATTACH | EVENTSYSTEM_FLAGS_AUDITION))
    {
        m_flags &= ~(EVENTSYSTEM_FLAGS_ATTACH | EVENTSYSTEM_FLAGS_AUDITION);
    }

    m_flags |= (flags & (EVENTSYSTEM_FLAGS_ATTACH | EVENTSYSTEM_FLAGS_AUDITION));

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
FMOD_RESULT EventSystemI::unload()
{
    LinkedListNode *node, *next;

    for (node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = next)
    {
        next = node->getNext();
        ((EventProjectI *)node)->release();
    }

    for (node = m_reverbdefhead.getNext(); node != &m_reverbdefhead; node = next)
    {
        next = node->getNext();
        ((ReverbDef *)node)->removeNode();
        ((ReverbDef *)node)->release();
    }

    clearReverb();

    for (node = m_eventqueuehead.getNext(); node != &m_eventqueuehead; node = next)
    {
        next = node->getNext();
        ((EventQueueI *)node)->release();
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
FMOD_RESULT EventSystemI::getProject(const char *name, EventProject **project)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!name || !project)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *project = (EventProject *)getProjectPtr(name);

    return *project ? FMOD_OK : FMOD_ERR_INVALID_PARAM;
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
FMOD_RESULT EventSystemI::getProjectByIndex(int index, EventProject **project)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!project || !m_eventprojecthead.count())
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *project = (EventProjectI *)m_eventprojecthead.getNodeByIndex(index);

    return *project ? FMOD_OK : FMOD_ERR_INVALID_PARAM;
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
FMOD_RESULT EventSystemI::getNumProjects(int *numprojects)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!numprojects)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numprojects = m_eventprojecthead.count();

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
FMOD_RESULT EventSystemI::getCategory(const char *name, EventCategory **category)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!name || !category)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (!FMOD_stricmp(name, CATEGORY_NAME_MASTER))
    {
        *category = (EventCategory *)m_mastercategory;
        return FMOD_OK;
    }
    else
    {
        return m_mastercategory->getCategory(name, category);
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
FMOD_RESULT EventSystemI::getCategoryByIndex(int index, EventCategory **category)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!category)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *category = 0;

    if (index == -1)
    {
        *category = m_mastercategory;
        return FMOD_OK;
    }
    else
    {
        return m_mastercategory->getCategoryByIndex(index, category);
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
FMOD_RESULT EventSystemI::getMusicCategory(EventCategory **category)
{
    if (!m_musiccategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!category)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *category = m_musiccategory;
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
FMOD_RESULT EventSystemI::getNumCategories(int *numcategories)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    return m_mastercategory->getNumCategories(numcategories);
}


FMOD_RESULT EventSystemI::getReverbPreset(const char *name, FMOD_REVERB_PROPERTIES *prop, int *index)
{
    FMOD_RESULT  result;
    ReverbDef   *pDef;

    if (!name || !prop)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ((result = getReverbDef(name, &pDef, index)) != FMOD_OK)
    {
        return result;
    }

    *prop = pDef->m_props;

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::getReverbPresetByIndex(const int index, FMOD_REVERB_PROPERTIES *prop, char **name)
{
    FMOD_RESULT   result;
    ReverbDef    *pDef = NULL;

    if (!prop)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if ((result = getReverbDef(index, &pDef)) != FMOD_OK)
    {
        return result;
    }

    *prop = pDef->m_props;

    if (name)
    {
        *name = pDef->m_name;
    }

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::getNumReverbPresets(int *numreverbs)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!numreverbs)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numreverbs = m_reverbdefhead.count();

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::createReverb(EventReverb **eventreverb)
{
    FMOD_RESULT result;
    Reverb *reverb;
    EventReverbI *neweventreverb;

    if (!eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    /*
        Create a virtual system reverb
    */
    result = m_system->createReverb(&reverb);
    if(result != FMOD_OK)
    {
        return result;
    }

    /*
        Make a new EventReverbI instance and attach to the eventsystem
    */
    neweventreverb = FMOD_Object_Alloc(EventReverbI);
    if (!neweventreverb)
    {
        return FMOD_ERR_MEMORY;
    }

    neweventreverb->init(reverb);
    neweventreverb->addBefore(&m_eventreverbhead);

    *eventreverb = neweventreverb;

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::setReverbAmbientProperties(FMOD_REVERB_PROPERTIES* prop)
{
    return m_system->setReverbAmbientProperties(prop);
}


FMOD_RESULT EventSystemI::getReverbAmbientProperties(FMOD_REVERB_PROPERTIES* prop)
{
    return m_system->getReverbAmbientProperties(prop);
}


FMOD_RESULT EventSystemI::setReverbProperties(const FMOD_REVERB_PROPERTIES *prop)
{
    return m_system->setReverbProperties(prop);
}


FMOD_RESULT EventSystemI::getReverbProperties(FMOD_REVERB_PROPERTIES *prop)
{
    return m_system->getReverbProperties(prop);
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
FMOD_RESULT EventSystemI::getGroup(const char *name, bool cacheevents, EventGroup **group)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!name || !group)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    char *p = (char *)name;
    for (; *p && (*p != '/'); p++) ;

    if (!*p)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    for (LinkedListNode *node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = node->getNext())
    {
        EventProjectI *project = (EventProjectI *)node;

        if (project->m_name && ((FMOD_strlen(project->m_name) == (p - name)) && !FMOD_strnicmp(project->m_name, name, (int)(p - name))))
        {
            return project->getGroup(p, cacheevents, group);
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
FMOD_RESULT EventSystemI::getEvent(const char *name, FMOD_EVENT_MODE mode, Event **event)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!name || !event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    char *p = (char *)name;
    for (; *p && (*p != '/'); p++) ;

    if (!*p)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    for (LinkedListNode *node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = node->getNext())
    {
        EventProjectI *project = (EventProjectI *)node;

        if (project->m_name && ((FMOD_strlen(project->m_name) == (p - name)) && !FMOD_strnicmp(project->m_name, name, (int)(p - name))))
        {
            return project->getEvent(p, mode, event);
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
FMOD_RESULT EventSystemI::getEventBySystemID(unsigned int systemid, FMOD_EVENT_MODE mode, Event **event)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (systemid >= m_num_eventtable_entries)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (mode & FMOD_EVENT_INFOONLY)
    {
        CHECK_RESULT(createEventHandle(m_eventtable[systemid], event, mode));
    }
    else
    {
        return m_eventtable[systemid]->get_eventgroupi()->getEventInstance(m_eventtable[systemid], event, mode);
    }

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::getEventByGUID(const FMOD_GUID *guid, FMOD_EVENT_MODE mode, Event **event)
{
    if(!guid || !event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(!m_eventguidhash)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    EventI *eventi = (EventI *)m_eventguidhash->find(guid);

    if(!eventi)
    {
        return FMOD_ERR_EVENT_NOTFOUND;
    }

    if (mode & FMOD_EVENT_INFOONLY)
    {
        CHECK_RESULT(createEventHandle(eventi, event, mode));
    }
    else
    {
        EventGroupI *group = eventi->get_eventgroupi();
        CHECK_RESULT(group->getEventInstance(eventi, event, mode));
    }

    return FMOD_OK;
}


/*
    This function expects a GUID string formatted like:
    {11111111-2222-3333-4444-444444444444}
    Where the digits 1 to 4 represent the Data1 to Data4 values.
    This is described in http://en.wikipedia.org/wiki/Guid#Text_encoding
*/
FMOD_RESULT EventSystemI::getEventByGUIDString(const char *guid, FMOD_EVENT_MODE mode, Event **event)
{
    const int GUIDSTRING_LENGTH = 38;

    if(!guid || FMOD_strlen(guid) != GUIDSTRING_LENGTH ||
       guid[0] != '{' || guid[GUIDSTRING_LENGTH - 1] != '}')
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    char buffer[GUIDSTRING_LENGTH + 1];

    FMOD_strncpy(buffer, guid, GUIDSTRING_LENGTH + 1);

    char *data1, *data2, *data3, *data4a, *data4b;
    const int DATA1_OFFSET = 1;         // "{"
    const int DATA1_LENGTH = 9;         // "11111111-"
    const int DATA2_LENGTH = 5;         // "2222-"
    const int DATA3_LENGTH = 5;         // "3333-"
    const int DATA4a_LENGTH = 5;        // "4444-"
    const int DATA4b_LENGTH = 13;       // "444444444444}"

    data1 = buffer + DATA1_OFFSET;
    data2 = data1 + DATA1_LENGTH;
    data3 = data2 + DATA2_LENGTH;
    data4a = data3 + DATA3_LENGTH;
    data4b = data4a + DATA4a_LENGTH;

    data1[DATA1_LENGTH - 1] = 0;
    data2[DATA2_LENGTH - 1] = 0;
    data3[DATA3_LENGTH - 1] = 0;
    data4a[DATA4a_LENGTH - 1] = 0;
    data4b[DATA4b_LENGTH - 1] = 0;

    // check that all fields contain only hex digits
    char *fields[5] = {data1, data2, data3, data4a, data4b};
	int i;
    for(i = 0; i < 5; ++i)
    {
        for(char *p = fields[i]; *p; ++p)
        {
            if(!FMOD_ishexdigit(*p))
            {
                return FMOD_ERR_INVALID_PARAM;
            }
        }
    }

    FMOD_GUID tmp_guid;

    tmp_guid.Data1 = FMOD_atoi_hex(data1);
    tmp_guid.Data2 = FMOD_atoi_hex(data2);
    tmp_guid.Data3 = FMOD_atoi_hex(data3);

    unsigned int tmp = FMOD_atoi_hex(data4a);
    tmp_guid.Data4[0] = tmp >> 8;
    tmp_guid.Data4[1] = tmp & 0xFF;

    for(i = 5; i >= 0; --i)
    {
        tmp_guid.Data4[i + 2] = FMOD_atoi_hex(&data4b[i * 2]);
        data4b[i * 2] = 0;
    }

    CHECK_RESULT(getEventByGUID(&tmp_guid, mode, event));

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
FMOD_RESULT EventSystemI::getNumEvents(int *numevents)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!numevents)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *numevents = m_num_loadedevents;

    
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
FMOD_RESULT EventSystemI::set3DNumListeners(int numlisteners)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    return m_system->set3DNumListeners(numlisteners);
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
FMOD_RESULT EventSystemI::get3DNumListeners(int *numlisteners)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    return m_system->get3DNumListeners(numlisteners);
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
FMOD_RESULT EventSystemI::set3DListenerAttributes(int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (pos)
    {
        FMOD_VECTOR oldpos;
        
        m_system->get3DListenerAttributes(listener, &oldpos, 0, 0, 0);

        if (pos->x != oldpos.x ||
            pos->y != oldpos.y ||
            pos->z != oldpos.z)
        {
            m_flags |= EVENTSYSTEM_FLAGS_UPDATE_DISTANCEPARAM;
        }
    }


    return m_system->set3DListenerAttributes(listener, pos, vel, forward, up);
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
FMOD_RESULT EventSystemI::get3DListenerAttributes(int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    return m_system->get3DListenerAttributes(listener, pos, vel, forward, up);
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
FMOD_RESULT EventSystemI::setUserData(void *userdata)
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
FMOD_RESULT EventSystemI::getUserData(void **userdata)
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
FMOD_RESULT EventSystemI::preloadFSB(const char *filename, int streaminstance, Sound *sound, bool unloadprevious)
{
    MemoryFSB *newmemoryfsb;
    FMOD_RESULT result;
    FMOD_SOUND_TYPE type;
    FMOD_MODE mode;

    if (streaminstance < 0)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }
    if (!sound || !filename)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = sound->getMode(&mode);
    if (result != FMOD_OK)
    {
        return result;
    }

    if (streaminstance && !(mode & FMOD_CREATESTREAM))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = sound->getFormat(&type, 0,0,0);
    if (result != FMOD_OK)
    {
        return result;
    }
    
    if (type != FMOD_SOUND_TYPE_FSB)
    {
        return FMOD_ERR_FORMAT;
    }

    for (LinkedListNode *projectnode = m_eventprojecthead.getNext(); projectnode != &m_eventprojecthead; projectnode = projectnode->getNext())
    {
        EventProjectI *project = (EventProjectI *)projectnode;

        /*
            Get wavebank info for all banks in this project
        */
        LinkedListNode *soundbanknode;

        for (soundbanknode = project->m_soundbankhead.getNext(); soundbanknode != &project->m_soundbankhead; soundbanknode = soundbanknode->getNext())
        {
            SoundBank *soundbank = (SoundBank *)soundbanknode;

            if (soundbank->m_sound && soundbank->matchesFilename(filename))
            {
                if (unloadprevious)
                {
                    FMOD::EventProjectI *project = soundbank->m_project;

                    result = freeEventsByBank(filename, true);
                    CHECK_RESULT(result);
                }
                else
                {
                    return FMOD_ERR_EVENT_ALREADY_LOADED;
                }
            }
        }
    }

    newmemoryfsb = FMOD_Object_Alloc(MemoryFSB);
    if (!newmemoryfsb)
    {
        return FMOD_ERR_MEMORY;
    }

    newmemoryfsb->m_sound = sound;
    newmemoryfsb->m_streaminstance = streaminstance;
    FMOD_strcpy(newmemoryfsb->m_name, filename);

    newmemoryfsb->addBefore(&m_memoryfsbhead);
    ((SoundI*)sound)->mFlags |= FMOD_SOUND_FLAG_PRELOADEDFSB;

    return FMOD_OK;
}


bool EventSystemI::soundBankMatchesFilename(SoundBank* soundbank, const char* filename)
{
    if (soundbank->matchesFilename(filename))
    {
        return true;
    }
    else if (m_mediapath)
    {
        char full[256];

        FMOD_strcpy(full, m_mediapath);
        FMOD_strcat(full, filename);
                            
        if(soundbank->matchesFilename(full))
        {
            return true;
        }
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
FMOD_RESULT EventSystemI::freeEventsByBank(const char *name, bool stopevents)
{
    unsigned int count;

    /*
        Free data related to this bank if it is loaded.
    */
    for (count = 0; count < m_num_eventtable_entries; count++)
    {
        EventI *e_original = m_eventtable[count];

        if (e_original && e_original->anyBanksLoaded())
        {
            for (int i=0; i < e_original->get_numsoundbanks(); i++)
            {
                SoundBank *soundbank = e_original->get_soundbank()[i];

                if (soundBankMatchesFilename(soundbank, name))
                {
                    EventInstancePool *pool          = e_original->useInstancePool() ? e_original->get_eventgroupi()->m_project->m_instancepool : 0;
                    int                numinstances  = pool ? pool->get_numinstances()  : e_original->get_numinstances();
                    EventI           **instancearray = pool ? pool->get_instancearray() : e_original->get_instancearray();

                    if (soundbank->isSample())
                    {
                        for (int j=0; j < numinstances; j++)
                        {
                            EventI *e = 0;

                            if (pool)
                            {
                                if (instancearray[j] && (instancearray[j]->get_original() == e_original) && (instancearray[j]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                                {
                                    e = instancearray[j];
                                }
                            }
                            else
                            {
                                e = instancearray[j];
                            }

                            if (e)
                            {
                                if (stopevents)
                                {
                                    CHECK_RESULT(e->stop(true));
                                }
                                CHECK_RESULT(e->get_impl()->unloadAllSounds());    // null out sound references in events that use this soundbank.
                            }
                        }

                        CHECK_RESULT(soundbank->decRefcnt(e_original));
                        CHECK_RESULT(soundbank->releaseSampleInstance(e_original, false));
                                
                        e_original->setBankLoaded(i, false);
                    }
                    else
                    {
                        for (int j=0; j < numinstances; j++)
                        {
                            EventI *e = 0;

                            if (pool)
                            {
                                if (instancearray[j] && (instancearray[j]->get_original() == e_original) && (instancearray[j]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                                {
                                    e = instancearray[j];
                                }
                            }
                            else
                            {
                                e = instancearray[j];
                            }

                            if (e)
                            {
                                CHECK_RESULT(e->get_impl()->unloadAllSounds());    // null out sound references in events that use this soundbank.

                                if ((soundbank->m_mode & FMOD_CREATESTREAM) && e->getBankLoaded(i))
                                {
                                    FMOD_RESULT result;
                                    int numsoundbankrefs_sw = e_original->get_numsoundbankrefs()[i] & 0xffff;
                                    int numsoundbankrefs_hw = (e_original->get_numsoundbankrefs()[i] >> 16) & 0xffff;

                                    result = soundbank->releaseStreamInstances(numsoundbankrefs_sw + numsoundbankrefs_hw, true);
                                    if (result != FMOD_OK)
                                    {
                                        /*
                                            If releaseStreamInstance failed because a sound was not ready then bail out now and
                                            don't continue releasing this event instance
                                        */
                                        e->set_flags(e->get_flags() & ~EVENT_FLAGS_RELEASING);
                                        return result;
                                    }

                                    e->setBankLoaded(i, false);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    for (LinkedListNode* projectNode = m_eventprojecthead.getNext();
        projectNode != &m_eventprojecthead; projectNode = projectNode->getNext())
    {
        EventProjectI* project = static_cast<EventProjectI*>(projectNode);

        for (LinkedListNode* bankNode = project->m_soundbankhead.getNext();
            bankNode != &project->m_soundbankhead; bankNode = bankNode->getNext())
        {
            // unload music system objects that are using this soundbank
            SoundBank* soundbank = static_cast<SoundBank*>(bankNode);

            if (soundBankMatchesFilename(soundbank, name))
            {
                CHECK_RESULT(m_musicsystem->releaseSoundBankReferences(soundbank));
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
FMOD_RESULT EventSystemI::unloadFSB(const char *filename, int streaminstance)
{
    MemoryFSB *current;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::unloadFSB", "%s\n", filename));

    if (streaminstance < 0)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!filename)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    current = (MemoryFSB *)(m_memoryfsbhead.getNext());
    while (current != &m_memoryfsbhead)
    {
        if (!FMOD_stricmp(current->m_name, filename) && streaminstance == current->m_streaminstance)
        {
            FMOD_RESULT result;

            result = freeEventsByBank(current->m_name, false);
            CHECK_RESULT(result);

            current->removeNode();
            ((SoundI*)current->m_sound)->mFlags &= ~FMOD_SOUND_FLAG_PRELOADEDFSB;
            FMOD_Memory_Free(current);
            return FMOD_OK;
        }

        current = (MemoryFSB *)(current->getNext());
    }

    return FMOD_ERR_FILE_NOTFOUND;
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
FMOD_RESULT EventSystemI::getPreloadedFSB(const char *filename, int streaminstance, FMOD::Sound **sound)
{
    MemoryFSB *current;

    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!filename)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    current = (MemoryFSB *)(m_memoryfsbhead.getNext());
    while (current != &m_memoryfsbhead)
    {
        char full[256];

        if (m_mediapath)
        {
            FMOD_strncpy(full, m_mediapath, 256);
            FMOD_strncat(full, current->m_name, 256);
            
            if (!FMOD_strstr(full, ".fsb"))
            {
                FMOD_strncat(full, ".fsb", 256);
            }
        }
        
        if ((!FMOD_stricmp(current->m_name, filename) || (m_mediapath && !FMOD_stricmp(full, filename))) && streaminstance == current->m_streaminstance)
        {
            if (sound)
            {
                *sound = current->m_sound;
            }
            return FMOD_OK;
        }

        current = (MemoryFSB *)(current->getNext());
    }

    return FMOD_ERR_FILE_NOTFOUND;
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
FMOD_RESULT EventSystemI::createEventQueue(EventQueue **queue)
{
    FMOD_RESULT  result;
    EventQueueI *newqueue;

    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!queue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *queue = 0;

    newqueue = FMOD_Object_Alloc(EventQueueI);
    if (!newqueue)
    {
        return FMOD_ERR_MEMORY;
    }

    result = newqueue->init();
    if (result != FMOD_OK)
    {
        FMOD_Memory_Free(newqueue);
        return result;
    }

    newqueue->addBefore(&m_eventqueuehead);

    *queue = newqueue;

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
FMOD_RESULT EventSystemI::createEventQueueEntry(Event *event, EventQueueEntry **entry)
{
    FMOD_RESULT       result;
    EventQueueEntryI *newentry;
    EventI           *eventi;

    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!entry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *entry = 0;

    /*
        Return an error if the specified event is not an INFO_ONLY event. We could just silently find the 
        INFO_ONLY event ourselves and use that but it's probably better to let the user know and not do
        anything sneaky behind the scenes.
    */
    CHECK_RESULT(EventI::validate(event, &eventi));
    if (eventi->get_original())
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    newentry = FMOD_Object_Alloc(EventQueueEntryI);
    if (!newentry)
    {
        return FMOD_ERR_MEMORY;
    }

    result = newentry->init(event);
    if (result != FMOD_OK)
    {
        FMOD_Memory_Free(newentry);
        return result;
    }

    *((EventQueueEntryI **)entry) = newentry;

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_AUDITIONCLIENT

FMOD_RESULT EventSystemI::openFile(const char *filename)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (m_synchfile)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "EventSystemI::openFile", "m_synchfile = %p! - should be null\n", m_synchfile));
        return FMOD_ERR_FILE_BAD;
    }

    if (!m_exportpath)
    {
        #if defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWS64)

        int len = GetTempPath(0, 0);
        if (len)
        {
            m_exportpath = (char *)FMOD_Memory_Alloc(len + 1);
            if (!m_exportpath)
            {
                return FMOD_ERR_MEMORY;
            }
        }

        if (m_exportpath)
        {
            len = GetTempPath(len, m_exportpath);
        }
        else
        {
            m_exportpath = FMOD_strdup("c:\\");
            if (!m_exportpath)
            {
                return FMOD_ERR_MEMORY;
            }
        }

        #elif defined(PLATFORM_XENON)

        m_exportpath = FMOD_strdup("game:\\auditionclient\\");
        if (!m_exportpath)
        {
            return FMOD_ERR_MEMORY;
        }

        #elif defined(PLATFORM_PS3)

        m_exportpath = FMOD_strdup("/app_home/");
        if (!m_exportpath)
        {
            return FMOD_ERR_MEMORY;
        }

        #elif defined(PLATFORM_NGP)

        m_exportpath = FMOD_strdup("host0:auditionclient/");
        if (!m_exportpath)
        {
            return FMOD_ERR_MEMORY;
        }

        #else
    
        m_exportpath = 0;

        #endif

        CHECK_RESULT(setMediaPath(m_exportpath));
    }

    int   pathlen  = m_exportpath ? FMOD_strlen(m_exportpath) : 0;
    int   namelen  = FMOD_strlen(filename);
    char *fullname = (char *)FMOD_alloca(pathlen + namelen + 1);

    if (m_exportpath)
    {
        FMOD_memcpy(fullname, m_exportpath, pathlen);
    }
    FMOD_memcpy(fullname + pathlen, filename, namelen);
    fullname[pathlen + namelen] = 0;

    /*
        Make sure the export path exists
    */
    CHECK_RESULT(createDirectory(m_exportpath));

    m_synchfile = fopen(fullname, "wb");
    if (!m_synchfile)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "EventSystemI::openFile", "could not open %s\n", m_exportpath));
        return FMOD_ERR_FILE_BAD;
    }

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::closeFile(const char *filename)
{
    if (!m_synchfile)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::closeFile", "!m_synchfile\n"));
        return FMOD_ERR_FILE_BAD;
    }

    fclose(m_synchfile);
    m_synchfile = 0;

    int   pathlen  = m_exportpath ? FMOD_strlen(m_exportpath) : 0;
    int   namelen  = FMOD_strlen(filename);
    char *fullname = (char *)FMOD_alloca(pathlen + namelen + 1);

    if (m_exportpath)
    {
        FMOD_memcpy(fullname, m_exportpath, pathlen);
    }
    FMOD_memcpy(fullname + pathlen, filename, namelen);
    fullname[pathlen + namelen] = 0;

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::writeFileData(char *buffer, int buffersize)
{
    if (!m_synchfile)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::writeFileData", "!m_synchfile\n"));
        return FMOD_ERR_FILE_BAD;
    }

    if (fwrite(buffer, 1, buffersize, m_synchfile) != (unsigned int)buffersize)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::writeFileData", "fwrite\n"));
        return FMOD_ERR_FILE_BAD;
    }

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::callEventCallback(EventI *event, FMOD_EVENT_CALLBACKTYPE type, void *param1, void *param2, bool allinstances)
{
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (allinstances && event->isParent())
    {
        if (event->useInstancePool())
        {
            EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
            int                 numinstances  = pool->get_numinstances();
            EventI            **instancearray = pool->get_instancearray();

            for (int i=0; i < numinstances; i++)
            {
                if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    CHECK_RESULT(callEventCallback(instancearray[i], type, param1, param2, allinstances));
                }
            }
        }
        else
        {
            for (int i=0; i < event->get_numinstances(); i++)
            {
                if (event->get_instancearray()[i])
                {
                    CHECK_RESULT(callEventCallback(event->get_instancearray()[i], type, param1, param2, allinstances));
                }
            }
        }
    }

    if (event->get_eventcallback())
    {
        event->callEventCallback(type, param1, param2);
    }

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::targetObjectCommand(char *name, int command, int paramlen, void *param)
{
    FMOD_RESULT result;
    bool nameless = (m_flags & EVENTSYSTEM_FLAGS_NAMELESS) != 0;

    if ((command >= START_CMD_NETEVENTI) && (command <= END_CMD_NETEVENTI))
    {
        EventI *event;
        
        if(nameless)
        {
            event = getEventPtrFromIDPath(name);
        }
        else
        {
            event = getEventPtr(name);
        }

        if (event)
        {
            switch (command)
            {
                /*
                    In normal network tweaking, all event property tweaking goes through this case.
                    DO callEventCallback here to notify the user that something was changed.
                */
                case CMD_NETEVENTI_SETPROPERTYBYINDEX :
                {
                    int index = *((int *)param);
                    int *data = (int *)param + 1;
                    
                    #ifdef PLATFORM_ENDIAN_BIG
                    index = FMOD_SWAPENDIAN_DWORD(index);                   
                    *data = FMOD_SWAPENDIAN_DWORD(*data);
                    #endif

                    result = event->setPropertyByIndex(index, data, false);
                    callEventCallback(event, FMOD_EVENT_CALLBACKTYPE_NET_MODIFIED, (void *)index, (void *)*data, true);
                    return result;
                }

                /*
                    This is a special case that's used in both audition mode (auditionclient) and normal network tweaking
                */
                case CMD_NETEVENTI_UPDATEENVELOPES :
                {
                    return event->updateEnvelopes(param);
                }

                /*
                    The following cases are only used in audition mode i.e. auditionclient, NOT normal network tweaking.
                    Don't callEventCallback for any of these because auditionclient doesn't care.
                    In a perfect world, these would be removed along with the whole audition mode.
                */
                case CMD_NETEVENTI_SETVOLUME :
                {
                    float volume = *((float *)param);

                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(volume);
                    #endif
                    
                    return event->setVolumeInternal(volume, true);
                }

                case CMD_NETEVENTI_SETPITCH :
                {
                    float pitch = *((float *)param);

                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(pitch);
                    #endif

                    return event->setPitchInternal(pitch, true);
                }

                case CMD_NETEVENTI_SETSPEAKERLEVELS :
                {
                    struct _speakerlevels
                    {
                        float l, c, r, ls, rs, lb, rb, lfe;
                    } *speakerlevels = (_speakerlevels *)param;
                    
                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(speakerlevels->l);
                    FMOD_SWAPENDIAN_FLOAT(speakerlevels->c);
                    FMOD_SWAPENDIAN_FLOAT(speakerlevels->r);
                    FMOD_SWAPENDIAN_FLOAT(speakerlevels->ls);
                    FMOD_SWAPENDIAN_FLOAT(speakerlevels->rs);
                    FMOD_SWAPENDIAN_FLOAT(speakerlevels->lb);
                    FMOD_SWAPENDIAN_FLOAT(speakerlevels->rb);
                    FMOD_SWAPENDIAN_FLOAT(speakerlevels->lfe);
                    #endif

                    return event->setSpeakerMixInternal(speakerlevels->l, speakerlevels->r, speakerlevels->c, speakerlevels->lfe, speakerlevels->lb, speakerlevels->rb, speakerlevels->ls, speakerlevels->rs, true);
                }
                
                case CMD_NETEVENTI_SETDOPPLERSCALE :
                {
                    float scale = *((float *)param);

                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(scale);
                    #endif

                    #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
                    return event->set3DDopplerScaleInternal(scale, true);
                    #else
                    return FMOD_OK;
                    #endif
                }

                case CMD_NETEVENTI_SETREVERBWETLEVEL :
                {
                    float db = *((float *)param);

                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(db);
                    #endif

                    #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
                    return event->setReverbWetLevelDBInternal(db, true);
                    #else
                    return FMOD_OK;
                    #endif
                }

                case CMD_NETEVENTI_SETREVERBDRYLEVEL :
                {
                    float db = *((float *)param);

                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(db);
                    #endif

                    #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
                    return event->setReverbDryLevelDBInternal(db, true);
                    #else
                    return FMOD_OK;
                    #endif
                }

                case CMD_NETEVENTI_SETSPEAKERSPREAD :
                {
                    float angle = *((float *)param);

                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(angle);
                    #endif

                    #ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
                    return event->setSpeakerSpreadInternal(angle, true);
                    #else
                    return FMOD_OK;
                    #endif
                }

                case CMD_NETEVENTI_SET3DPANLEVEL :
                {
                    float level = *((float *)param);

                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(level);
                    #endif

                    #ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
                    return event->set3DPanLevelInternal(level, true);
                    #else
                    return FMOD_OK;
                    #endif
                }

                case CMD_NETEVENTI_SETCONESETTINGS :
                {
                    struct conesettings_t
                    {
                        float i_angle;
                        float o_angle;
                        float o_volume;
                    } *conesettings = (conesettings_t *)param;


                    #ifdef PLATFORM_ENDIAN_BIG
                    FMOD_SWAPENDIAN_FLOAT(conesettings->i_angle);
                    FMOD_SWAPENDIAN_FLOAT(conesettings->o_angle);
                    FMOD_SWAPENDIAN_FLOAT(conesettings->o_volume);
                    #endif

                    #ifdef FMOD_EVENT_SUPPORT_CONES
                    return event->set3DConeSettingsInternal(conesettings->i_angle, conesettings->o_angle, conesettings->o_volume, true);
                    #else
                    return FMOD_OK;
                    #endif
                }
            }
        }

        return FMOD_OK;
    }
    else if ((command >= START_CMD_NETEVENTSOUND) && (command <= END_CMD_NETEVENTSOUND))
    {
        EventSound *sound;
        EventI     *event;
        
        result = getEventSoundPtr(name, &sound, &event, nameless);
        if (result != FMOD_OK)
        {
            return result;
        }

        switch (command)
        {
            case CMD_NETEVENTSOUND_SETVOLUME :
            {
                float volume = *((float *)param);

                #ifdef PLATFORM_ENDIAN_BIG
                FMOD_SWAPENDIAN_FLOAT(volume);
                #endif
                
                sound->m_def->m_volume = volume;

                return result;
            }
        }
    }
    else if ((command >= START_CMD_NETEVENTREVERB) && (command <= END_CMD_NETEVENTREVERB))
    {
        ReverbDef *reverbdef;

        result = getReverbDef(name, &reverbdef);
        if (result != FMOD_OK)
        {
            return result;
        }

        switch (command)
        {
            case CMD_NETEVENTREVERB_SETPROPERTIES :
            {
                FMOD_REVERB_PROPERTIES *props = (FMOD_REVERB_PROPERTIES *)param;

                #ifdef PLATFORM_ENDIAN_BIG
                props->Instance = FMOD_SWAPENDIAN_DWORD(props->Instance);
                props->Environment = FMOD_SWAPENDIAN_DWORD(props->Environment);
                FMOD_SWAPENDIAN_FLOAT(props->EnvDiffusion);
                props->Room = FMOD_SWAPENDIAN_DWORD(props->Room);
                props->RoomHF = FMOD_SWAPENDIAN_DWORD(props->RoomHF);
                props->RoomLF = FMOD_SWAPENDIAN_DWORD(props->RoomLF);
                FMOD_SWAPENDIAN_FLOAT(props->DecayTime);
                FMOD_SWAPENDIAN_FLOAT(props->DecayHFRatio);
                FMOD_SWAPENDIAN_FLOAT(props->DecayLFRatio);
                props->Reflections = FMOD_SWAPENDIAN_DWORD(props->Reflections);
                FMOD_SWAPENDIAN_FLOAT(props->ReflectionsDelay);
                props->Reverb = FMOD_SWAPENDIAN_DWORD(props->Reverb);
                FMOD_SWAPENDIAN_FLOAT(props->ReverbDelay);
                FMOD_SWAPENDIAN_FLOAT(props->ModulationTime);
                FMOD_SWAPENDIAN_FLOAT(props->ModulationDepth);
                FMOD_SWAPENDIAN_FLOAT(props->HFReference);
                FMOD_SWAPENDIAN_FLOAT(props->LFReference);
                FMOD_SWAPENDIAN_FLOAT(props->Diffusion);
                FMOD_SWAPENDIAN_FLOAT(props->Density);
                props->Flags = FMOD_SWAPENDIAN_DWORD(props->Flags);
                #endif

                /*
                    Copy props to ReverbDef
                */
                FMOD_memcpy(&reverbdef->m_props, props, sizeof(FMOD_REVERB_PROPERTIES));

                /*
                    Copy props to EventReverbI instances
                */
                for (LinkedListNode *node = m_eventreverbhead.getNext(); node != &m_eventreverbhead; node = node->getNext())
                {
                    EventReverbI *reverbi = (EventReverbI *)node;

                    if (reverbi->m_parent == reverbdef)
                    {
                        bool active;

                        result = reverbi->setProperties(props);
                        if (result != FMOD_OK)
                        {
                            return result;
                        }

                        reverbi->getActive(&active);

                        if (active)
                        {
                            /*
                                Actually setReverbProperties if this instance is active
                            */
                            result = reverbi->setActive(true);
                            if (result != FMOD_OK)
                            {
                                return result;
                            }
                        }
                    }
                }

                return result;
            }
        }
    }
    else if ((command >= START_CMD_NETEVENTCATEGORYI) && (command <= END_CMD_NETEVENTCATEGORYI))
    {
        FMOD_RESULT    result;
        EventCategory *category;
            
        CHECK_RESULT(result = getCategory(name, &category));

        switch (command)
        {
            case CMD_NETEVENTCATEGORYI_SETVOLUME :
            {
                float volume = *((float *)param);

                #ifdef PLATFORM_ENDIAN_BIG
                FMOD_SWAPENDIAN_FLOAT(volume);
                #endif
                
                result = category->setVolume(volume);

//AJS                callEventCallback(event, FMOD_EVENT_CALLBACKTYPE_NET_MODIFIED, (void *)FMOD_EVENTPROPERTY_VOLUME, *((void **)&volume), true);

                return result;
            }

            case CMD_NETEVENTCATEGORYI_SETPITCH :
            {
                float pitch = *((float *)param);

                #ifdef PLATFORM_ENDIAN_BIG
                FMOD_SWAPENDIAN_FLOAT(pitch);
                #endif
                
                result = category->setPitch(pitch, FMOD_EVENT_PITCHUNITS_RAW);

//AJS                callEventCallback(event, FMOD_EVENT_CALLBACKTYPE_NET_MODIFIED, (void *)FMOD_EVENTPROPERTY_VOLUME, *((void **)&volume), true);

                return result;
            }
        }
    }

    return FMOD_ERR_INVALID_PARAM;
}

#endif

//CHUNKED FEV STUFF////////////////////////////////////////////////////////////
class FormatInfoReader : public RIFF::AtomicChunkReader
{
public:
    FormatInfoReader() : m_fileversion(0) { }

    int fileversion() const { return m_fileversion; }

    bool supportsChunk( const RIFF::ChunkHeader& header )
    {
        return header.id() == RIFF::CHUNKID_FORMAT_INFO;
    }

    FMOD_RESULT read( File* file, const RIFF::ChunkHeader& header )
    {
        CHECK_RESULT(file->read(&m_fileversion, 4, 1));

        return FMOD_OK;
    }

private:
    int m_fileversion;
};

const unsigned int OLDEST_CHUNKED_FEV_FILEVERSION = 0x00410000;

template<class T>
class NullLookup : public Lookup<T>
{
public:
    FMOD_RESULT get(int index, T** pointer) const { *pointer = 0; return FMOD_OK; }
};

class RepositoryLookupVisitor : public EventDataVisitor
{
public:
    RepositoryLookupVisitor(const Lookup<EventEnvelopePoint>* pointRepository,
                            const Lookup<char>* stringRepository,
                            const Lookup<SoundBank>* soundBankRepository)
        : mPointRepository(pointRepository), mStringRepository(stringRepository),
          mSoundBankRepository(soundBankRepository)
    {}

protected:
    FMOD_RESULT visitEventProjectIInternal( EventProjectI* );
    FMOD_RESULT visitSoundBankInternal( SoundBank* );
    FMOD_RESULT visitEventGroupIInternal( EventGroupI* );
    FMOD_RESULT visitEventIInternal( EventI* );
    FMOD_RESULT visitEventImplSimpleInternal( EventImplSimple* ) { return FMOD_OK; }
    FMOD_RESULT visitEventImplComplexInternal( EventImplComplex* ) { return FMOD_OK; }
    FMOD_RESULT visitEventCategoryInternal( EventCategory* ) { return FMOD_OK; }
    FMOD_RESULT visitEventLayerInternal( EventLayer* ) { return FMOD_OK; }
    FMOD_RESULT visitEventParameterIInternal( EventParameterI* ) { return FMOD_OK; }
    FMOD_RESULT visitEventParameterDefInternal( EventParameterDef* );
    FMOD_RESULT visitUserPropertyInternal( UserProperty* ) { return FMOD_OK; }
    FMOD_RESULT visitEventEnvelopeInternal( EventEnvelope* ) { return FMOD_OK; }
    FMOD_RESULT visitEventEnvelopeDefInternal( EventEnvelopeDef* );
    FMOD_RESULT visitEventEnvelopePointInternal( EventEnvelopePoint* ) { return FMOD_OK; }
    FMOD_RESULT visitReverbDefInternal( ReverbDef* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefInternal( SoundDef* );
    FMOD_RESULT visitSoundDefDefInternal( SoundDefDef* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefWaveformInternal( SoundDefWaveform* );
    FMOD_RESULT visitSoundDefOscillatorInternal( SoundDefOscillator* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefNullInternal( SoundDefNull* ) { return FMOD_OK; }
    FMOD_RESULT visitSoundDefProgrammerInternal( SoundDefProgrammer* ) { return FMOD_OK; }
    FMOD_RESULT visitEventSoundInternal( EventSound* ) { return FMOD_OK; }
    FMOD_RESULT visitEventSoundDefInternal( EventSoundDef* ) { return FMOD_OK; }

private:
    const Lookup<EventEnvelopePoint>* mPointRepository;
    const Lookup<char>*               mStringRepository;
    const Lookup<SoundBank>*          mSoundBankRepository;

};

FMOD_RESULT RepositoryLookupVisitor::visitEventProjectIInternal( EventProjectI* project )
{
    return FMOD_OK;
}

FMOD_RESULT RepositoryLookupVisitor::visitEventGroupIInternal( EventGroupI* group )
{
    CHECK_RESULT(mStringRepository->get(group->m_name.index(), &group->m_name.pointer()));

    return FMOD_OK;
}

FMOD_RESULT RepositoryLookupVisitor::visitEventIInternal( EventI* event )
{
    IndexPointer<char> name = event->get_name();

    CHECK_RESULT(mStringRepository->get(name.index(), &name.pointer()));
    event->set_name(name);

    return FMOD_OK;
}

FMOD_RESULT RepositoryLookupVisitor::visitEventParameterDefInternal( EventParameterDef* def )
{
    CHECK_RESULT(mStringRepository->get(def->m_name.index(), &def->m_name.pointer()));

    return FMOD_OK;
}

FMOD_RESULT RepositoryLookupVisitor::visitEventEnvelopeDefInternal( EventEnvelopeDef* def )
{
    for( int i = 0; i < def->m_pointcount; ++i )
    {
        CHECK_RESULT(mPointRepository->get(def->m_points[i].index(),
                                           &def->m_points[i].pointer()));
    }

    return FMOD_OK;
}

FMOD_RESULT RepositoryLookupVisitor::visitSoundDefInternal( SoundDef* sounddef)
{
    return mStringRepository->get(sounddef->m_name.index(), &sounddef->m_name.pointer());
}

FMOD_RESULT RepositoryLookupVisitor::visitSoundDefWaveformInternal( SoundDefWaveform* sounddefwaveform )
{
    if (!(g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER))
    {
        CHECK_RESULT(mSoundBankRepository->get(sounddefwaveform->m_soundbank.index(),
                                               &sounddefwaveform->m_soundbank.pointer()));
    }

    return FMOD_OK;
}

FMOD_RESULT RepositoryLookupVisitor::visitSoundBankInternal( SoundBank* soundbank )
{
    for(int i = 0; i < soundbank->m_project->m_numlanguages; ++i)
    {
        CHECK_RESULT(mStringRepository->get(soundbank->m_fsbsuffix[i].index(),
                                            &soundbank->m_fsbsuffix[i].pointer()));
    }

    return FMOD_OK;
}

/*****************************************************************************/

class ReaderState
{
public:
    ReaderState(EventSystemI* eventsystem, FMOD_EVENT_LOADINFO* loadinfo)
        : m_eventsystem(eventsystem), m_loadinfo(loadinfo), m_project(0)
    { }

    ~ReaderState()
    {
        if(m_project)
        {
            // clear repository indices
            {
                NullLookup<EventEnvelopePoint> nullPointRepository;
                NullLookup<char> nullStringRepository;
                NullLookup<SoundBank> nullBankRepository;

                RepositoryLookupVisitor visitor(&nullPointRepository,
                                                &nullStringRepository,
                                                &nullBankRepository);
                m_project->accept(&visitor);
            }

            m_project->release();
        }
    }

    EventProjectI* releaseProjectPtr()
    {
        EventProjectI* project = m_project;
        m_project = 0;

        return project;
    }

    EventSystemI* eventsystem() const { return m_eventsystem; }
    EventProjectI* project() const { return m_project; }

    FMOD_RESULT createProject(TypedMemPool::TypeTable& typeTable)
    {
        TypedMemPool* pool = EventSystem_Object_Alloc(TypedMemPool);
        if(!pool)
        {
            return FMOD_ERR_MEMORY;
        }
        AutoRelease<TypedMemPool> poolCleanup(pool);

        CHECK_RESULT(pool->init(&typeTable));

        m_project = EventMemPool_new(pool, EventProjectI);
        if (!m_project)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "ReaderState::createProject", "m_project\n"));
            return FMOD_ERR_MEMORY;
        }
        AutoRelease<EventProjectI> projectCleanup(m_project);

        m_project->m_mempool = pool;
        m_project->m_eventsystem = m_eventsystem;

        unsigned int projectid = 0;
        CHECK_RESULT(m_eventsystem->generateProjectId(&projectid));

        m_project->setId(projectid);

        if (FMOD_MEMBER_EXISTS(m_loadinfo, sizeof_instancepool_simple))
        {
            if (m_loadinfo->sizeof_instancepool_simple)
            {
                CHECK_RESULT(m_project->createInstancePool(m_loadinfo->sizeof_instancepool_simple));
            }
        }

        // we're loading a chunked FEV, so we expect a string repository chunk
        m_project->stringRepository().setActive(true);

        poolCleanup.releasePtr();
        projectCleanup.releasePtr();

        return FMOD_OK;
    }

private:
    EventSystemI* m_eventsystem;
    FMOD_EVENT_LOADINFO* m_loadinfo;
    EventProjectI* m_project;
};

class ObjectCountTableReader : public RIFF::AtomicChunkReader
{
public:
    ObjectCountTableReader( ReaderState& state ) : mReaderState(state) { }

    // ChunkReader functions
    bool supportsChunk( const RIFF::ChunkHeader& header )
    {
        return header.id() == RIFF::CHUNKID_OBJECT_COUNT_TABLE;
    }

    FMOD_RESULT read( File* file, const RIFF::ChunkHeader& header )
    {
        int objectCounts[OBJECTCOUNT_MAX] = {0};
        CHECK_RESULT(readObjectCountTable(file, objectCounts));

        // translate to actual object counts
        mTypeTable[TYPEID_EVENTPROJECTI].mMax = objectCounts[OBJECTCOUNT_EVENTPROJECT];
        mTypeTable[TYPEID_EVENTI].mMax = objectCounts[OBJECTCOUNT_EVENTSIMPLE]
                                         + objectCounts[OBJECTCOUNT_EVENTCOMPLEX];
        mTypeTable[TYPEID_EVENTENVELOPEPOINT_PTR].mMax = objectCounts[OBJECTCOUNT_EVENTENVELOPEPOINT];
        mTypeTable[TYPEID_EVENTSOUND].mMax = objectCounts[OBJECTCOUNT_EVENTSOUND];
        mTypeTable[TYPEID_EVENTSOUNDDEF].mMax = objectCounts[OBJECTCOUNT_EVENTSOUND];
        mTypeTable[TYPEID_EVENTPARAMETERI].mMax = objectCounts[OBJECTCOUNT_EVENTPARAMETER];
        mTypeTable[TYPEID_EVENTPARAMETERDEF].mMax = objectCounts[OBJECTCOUNT_EVENTPARAMETER];
        mTypeTable[TYPEID_EVENTLAYER].mMax = objectCounts[OBJECTCOUNT_EVENTLAYER];
        mTypeTable[TYPEID_EVENTENVELOPE].mMax = objectCounts[OBJECTCOUNT_EVENTENVELOPE];
        mTypeTable[TYPEID_EVENTENVELOPEDEF].mMax = objectCounts[OBJECTCOUNT_EVENTENVELOPE];
        mTypeTable[TYPEID_CHAR].mMax = objectCounts[OBJECTCOUNT_CHAR_EVENTPROJECT_NAME]
                                         + objectCounts[OBJECTCOUNT_CHAR_SOUNDBANK_NAME]
                                         + objectCounts[OBJECTCOUNT_CHAR_USERPROPERTY_NAME]
                                         + objectCounts[OBJECTCOUNT_CHAR_USERPROPERTY_VALUE];

        CHECK_RESULT(mReaderState.createProject(mTypeTable));

        return FMOD_OK;
    }

private:
    ReaderState& mReaderState;
    TypedMemPool::TypeTable mTypeTable;
};

class EnvelopePointsReader : public RIFF::AtomicChunkReader
{
public:
    EnvelopePointsReader( const ReaderState& readerState )
        : m_readerstate(readerState)
    { }

    // ChunkReader functions
    bool supportsChunk( const RIFF::ChunkHeader& header )
    {
        return header.id() == RIFF::CHUNKID_ENVELOPEPOINT_REPOSITORY;
    }

    FMOD_RESULT read( File* file, const RIFF::ChunkHeader& header )
    {
        int size = 0;
        CHECK_RESULT(file->read(&size, 4, 1));

        if(size > 0)
        {
            EventEnvelopePointRepository& repository = m_readerstate.project()->pointRepository();

            CHECK_RESULT(repository.grow(size));

            for(int i = 0; i < size; ++i)
            {
                EventEnvelopePoint* point;
                CHECK_RESULT(repository.append(&point));

                CHECK_RESULT(file->read(&point->m_x, 4, 1));
                CHECK_RESULT(file->read(&point->m_y, 4, 1));
                CHECK_RESULT(file->read(&point->m_flags, 4, 1));
            }
        }

        return FMOD_OK;
    }

private:
    const ReaderState& m_readerstate;
};

class LegacyDataReader : public RIFF::AtomicChunkReader
{
public:
    LegacyDataReader( ReaderState& readerState,
                      const char* name_or_data,
                      FMOD_EVENT_LOADINFO* loadinfo,
                      int fileversion )
        : mReaderState(readerState), m_name_or_data(name_or_data),
          m_loadinfo(loadinfo), m_fileversion(fileversion)
    { }

    // ChunkReader functions
    bool supportsChunk( const RIFF::ChunkHeader& header )
    {
        return header.id() == RIFF::CHUNKID_LEGACY_DATA;
    }

    FMOD_RESULT read( File* file, const RIFF::ChunkHeader& header )
    {
        /*
            Read sizeof SoundDef pool. It's written to the FEV twice - once 32bit and once 64bit.
        */
        unsigned int sizeof_sounddef_pool;
        CHECK_RESULT(file->read(&sizeof_sounddef_pool, 4, 1));

#if defined(PLATFORM_64BIT)
        // use 64-bit size instead
        CHECK_RESULT(file->read(&sizeof_sounddef_pool, 4, 1));
#else
        // skip 64-bit size
        CHECK_RESULT(file->seek(4, SEEK_CUR));
#endif

        EventSystemI* eventsystem = mReaderState.eventsystem();
        CHECK_RESULT(eventsystem->readLegacyData(file, m_name_or_data,
                                                 m_loadinfo, m_fileversion,
                                                 sizeof_sounddef_pool,
                                                 mReaderState.project()));

        return FMOD_OK;
    }

private:
    ReaderState& mReaderState;
    const char* m_name_or_data;
    FMOD_EVENT_LOADINFO* m_loadinfo;
    int m_fileversion;
};

class StringReader : public RIFF::AtomicChunkReader
{
public:
    StringReader( ReaderState& readerState )
        : mReaderState(readerState)
    { }

    // ChunkReader functions
    bool supportsChunk( const RIFF::ChunkHeader& header )
    {
        return header.id() == RIFF::CHUNKID_STRING_REPOSITORY;
    }

    FMOD_RESULT read( File* file, const RIFF::ChunkHeader& header )
    {
        // TODO handle FMOD_EVENT_INIT_DONTUSENAMES
        unsigned int num_strings;
        CHECK_RESULT(file->read(&num_strings, 4, 1));

        char* string_blob = 0;
        if(num_strings > 0)
        {
            unsigned int string_blob_size = header.size() - 4;
            string_blob = (char *)FMOD_Memory_Alloc(string_blob_size);
            if (!string_blob)
            {
                return FMOD_ERR_MEMORY;
            }

            CHECK_RESULT(file->read(string_blob, 1, string_blob_size));

            #ifdef PLATFORM_ENDIAN_BIG
            // endian swap the offset table
            unsigned int *offset_table = (unsigned int *)string_blob;
            for (unsigned int i=0; i < num_strings; i++)
            {
                offset_table[i] = FMOD_SWAPENDIAN_DWORD(offset_table[i]);
            }
            #endif
        }

        CHECK_RESULT(mReaderState.project()->stringRepository().init(num_strings, string_blob));

        return FMOD_OK;
    }

private:
    ReaderState& mReaderState;
};

class FEVReader : public RIFF::ChunkReader
{
public:
    FEVReader() : m_bodyreader(0) { }

    void setBodyReader(RIFF::ChunkReader* reader) { m_bodyreader = reader; }

    // ChunkReader functions
    bool supportsChunk( const RIFF::ChunkHeader& header ) { return false; }

    FMOD_RESULT beginChunk( const RIFF::ChunkHeader& header,
                            RIFF::ChunkReader** nextReader )
    {
        if(!m_bodyreader->supportsChunk(header))
        {
            return FMOD_ERR_FILE_BAD;
        }

        *nextReader = m_bodyreader;

        return FMOD_OK;
    }

    FMOD_RESULT read( File* file, const RIFF::ChunkHeader& header )
    {
        return FMOD_ERR_INTERNAL;
    }

    FMOD_RESULT endChunk() { return FMOD_OK; }

private:
    RIFF::ChunkReader* m_bodyreader;
};


class LanguageReader : public RIFF::AtomicChunkReader
{
public:
    LanguageReader( ReaderState& readerState )
        : mReaderState(readerState)
    { }

    // ChunkReader functions
    bool supportsChunk( const RIFF::ChunkHeader& header )
    {
        return header.id() == RIFF::CHUNKID_LANGUAGES;
    }

    FMOD_RESULT read( File* file, const RIFF::ChunkHeader& header )
    {
        char *langbuffer;
        int count;
        
        mReaderState.project()->m_languagebuffer = langbuffer = (char *)EventSystem_Memory_Calloc(header.size());
        if (!langbuffer)
        {
            return FMOD_ERR_MEMORY;
        }
        
        CHECK_RESULT(file->read(langbuffer, header.size(), 1, 0));
        
        mReaderState.project()->m_numlanguages = *((unsigned int *)langbuffer);
        #ifdef PLATFORM_ENDIAN_BIG
        mReaderState.project()->m_numlanguages = FMOD_SWAPENDIAN_DWORD(mReaderState.project()->m_numlanguages);
        #endif
        
        langbuffer += sizeof(unsigned int);
        for (count = 0; count < mReaderState.project()->m_numlanguages; count++)
        {
            int len = *((unsigned int *)langbuffer);

            #ifdef PLATFORM_ENDIAN_BIG
            len = FMOD_SWAPENDIAN_DWORD(len);
            #endif

            langbuffer += sizeof(unsigned int);
            
            if (count < EVENTPROJECT_MAX_LANGUAGES)
            {
                mReaderState.project()->m_language[count] = langbuffer;
            }
            else
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::load", "WARNING! exceeded maximum language count of %d.  [%s] being ignored.\n", EVENTPROJECT_MAX_LANGUAGES, langbuffer));
            }
            
            langbuffer += len; 
        }
        
        mReaderState.project()->m_primarylanguage = *((unsigned int *)langbuffer);
        #ifdef PLATFORM_ENDIAN_BIG
        mReaderState.project()->m_primarylanguage = FMOD_SWAPENDIAN_DWORD(mReaderState.project()->m_primarylanguage);
        #endif
        

        return FMOD_OK;
    }

private:
    ReaderState& mReaderState;
};


class ReaderBuilder
{
public:
    ReaderBuilder(EventSystemI* eventsystem,
                  const char* name_or_data,
                  FMOD_EVENT_LOADINFO* loadinfo,
                  int fileVersion)
        : mFileVersion(fileVersion),
          mReaderState(eventsystem, loadinfo),
          mProjectLayout(RIFF::LISTID_PROJECT),
          mObjectCountTableReader(mReaderState),
          mLegacyDataReader(mReaderState, name_or_data, loadinfo, fileVersion),
          mEnvelopePointsReader(mReaderState),
          mStringReader(mReaderState),
          mLanguageReader(mReaderState)
    { }

    FMOD_RESULT buildReaderTree(RIFF::ChunkReader** tree)
    {
        CHECK_RESULT(mMainReader.consume());
        CHECK_RESULT(mProjectListReader.consume());

        RIFF::ListChunkLayout* layout = NULL;
        CHECK_RESULT(buildProjectLayout(&layout));

        mProjectListReader.addLayout(layout);

        mMainReader.setBodyReader(&mProjectListReader);

        *tree = &mMainReader;

        return FMOD_OK;
    }

    EventProjectI* project() const { return mReaderState.project(); }
    EventProjectI* releaseProjectPtr()
    {
        return mReaderState.releaseProjectPtr();
    }

private:
    int mFileVersion;

    ReaderState mReaderState;

    FEVReader              mMainReader;
    RIFF::ListChunkReader  mProjectListReader;
    RIFF::SimpleListLayout mProjectLayout;
    ObjectCountTableReader mObjectCountTableReader;
    LegacyDataReader       mLegacyDataReader;
    EnvelopePointsReader   mEnvelopePointsReader;
    StringReader           mStringReader;
    LanguageReader         mLanguageReader;

    FMOD_RESULT buildProjectLayout(RIFF::ListChunkLayout** layout)
    {
        CHECK_RESULT(mProjectLayout.consume());

        CHECK_RESULT(mObjectCountTableReader.consume());
        mProjectLayout.setHeaderReader(&mObjectCountTableReader);

        CHECK_RESULT(mLegacyDataReader.consume());
        mProjectLayout.addBodyReader(&mLegacyDataReader);

        CHECK_RESULT(mEnvelopePointsReader.consume());
        mProjectLayout.addBodyReader(&mEnvelopePointsReader);

        CHECK_RESULT(mStringReader.consume());
        mProjectLayout.addBodyReader(&mStringReader);

        CHECK_RESULT(mLanguageReader.consume());
        mProjectLayout.addBodyReader(&mLanguageReader);

        *layout = &mProjectLayout;

        return FMOD_OK;
    }
};


FMOD_RESULT EventSystemI::loadChunkedFEV(FMOD::File* file, const char* name_or_data,
                                         FMOD_EVENT_LOADINFO *loadinfo,
                                         EventProject** project)
{
    // TODO endianness
    int riffChunkSize;
    CHECK_RESULT(file->read(&riffChunkSize, 4, 1));

    unsigned int riffChunkEnd;
    CHECK_RESULT(file->tell(&riffChunkEnd));
    riffChunkEnd += riffChunkSize;

    // TODO endianness
    int formType;
    CHECK_RESULT(file->read(&formType, 4, 1));

    if(formType != RIFF::FORMID_FEV)
    {
        return FMOD_ERR_FORMAT;
    }

    RIFF::ChunkHeader formatHeader;
    CHECK_RESULT(formatHeader.read(file));

    FormatInfoReader formatReader;
    if(!formatReader.supportsChunk(formatHeader))
    {
        return FMOD_ERR_FILE_BAD;
    }

    formatReader.read(file, formatHeader);

    if(formatReader.fileversion() < OLDEST_CHUNKED_FEV_FILEVERSION)
    {
        return FMOD_ERR_FILE_BAD;
    }

    if(formatReader.fileversion() > NEWEST_SUPPORTED_FEV_FILEVERSION)
    {
        return FMOD_ERR_VERSION;
    }

    ReaderBuilder builder(this, name_or_data, loadinfo, formatReader.fileversion());

    RIFF::ChunkReader* reader = NULL;
    CHECK_RESULT(builder.buildReaderTree(&reader));

    CHECK_RESULT(RIFF::readChunks(file, reader));

    unsigned int position;
    CHECK_RESULT(file->tell(&position));

    if(position != riffChunkEnd)
    {
        return FMOD_ERR_FILE_BAD;
    }

    EventProjectI* newproject = builder.project();

    // FIXME if the two calls below fail, newproject will leak
    // look up shared data in repositories
    {
        RepositoryLookupVisitor visitor(&newproject->pointRepository(),
                                        &newproject->stringRepository(),
                                        newproject);
        CHECK_RESULT(newproject->accept( &visitor ));
    }

    // do fixups that depend on repository lookups being done
    {
        PostLoadFixupVisitor visitor(name_or_data, loadinfo);
        CHECK_RESULT(newproject->accept( &visitor ));
    }

    if (project)
    {
        *project = newproject;
    }

    builder.releaseProjectPtr();

    return FMOD_OK;
}
//END CHUNKED FEV STUFF////////////////////////////////////////////////////////////

FMOD_RESULT EventSystemI::createEventHandle(EventI *event, Event **desthandle, FMOD_EVENT_MODE eventmode, bool pooled)
{
    EventI       *parent = event->get_original() ? event->get_original() : event;
    unsigned int  handle = 0;
    int           instance;

    if(!desthandle)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (pooled)
    {
        EventProjectI *project = parent->get_eventgroupi()->m_project;
        unsigned int   refcnt;

        /*
            Should never happen but just in case
        */
        if (eventmode & FMOD_EVENT_INFOONLY)
        {
            return FMOD_ERR_EVENT_INFOONLY;
        }

        CHECK_RESULT(project->m_instancepool->getEventInstanceIndex(event, &instance));

        event->incRefcnt(true);
        refcnt = event->get_refcnt();

        handle |= ((unsigned int)1  << EVENTHANDLE_POOL_SHIFT);
        handle |= (project->getId() << EVENTHANDLE_POOL_PROJECT_SHIFT);
        handle |= (instance         << EVENTHANDLE_POOL_INSTANCE_SHIFT);
        handle |= (refcnt           << EVENTHANDLE_POOL_REFCNT_SHIFT);
    }
    else
    {
        if (parent->get_instancearray())
        {
            /*
                This event has an instance array so it must be a non-pooled event - find this instance's index as usual
            */
            for (instance=0; instance < parent->get_numinstances(); instance++)
            {
                if (parent->get_instancearray()[instance] == event)
                {
                    break;
                }
            }
        }
        else
        {
            /*
                This event has no instance array so it must be a pooled event - but, being as "pooled" == false, this must 
                be the infoonly event which, of course, is not pooled itself (only instances of it are pooled). Set "instance"
                to "numinstances" to signify that this is infoonly
            */
            instance = parent->get_numinstances();
        }

        if ((eventmode & FMOD_EVENT_INFOONLY) == 0)
        {
            event->incRefcnt(false);
        }

        handle |= (event->get_systemid() << EVENTHANDLE_ID_SHIFT);
        handle |= (instance              << EVENTHANDLE_INSTANCE_SHIFT);
        handle |= (event->get_refcnt()   << EVENTHANDLE_REFCNT_SHIFT);
    }

    event->set_usereventhandle(handle);

    *desthandle = (Event *)((FMOD_UINT_NATIVE)handle);

    return FMOD_OK;
}


unsigned int EventSystemI::createEventParameterHandle(EventParameterI *eventparameter)
{
    EventI         *parent = eventparameter->m_eventi->get_original() ? eventparameter->m_eventi->get_original() : eventparameter->m_eventi;
    unsigned int    handle = 0;
    int             instance, index;
    LinkedListNode *node;

    for (index=0, node=((EventImplComplex *)(eventparameter->m_eventi->get_impl()))->get_parameterhead()->getNext(); node != ((EventImplComplex *)(eventparameter->m_eventi->get_impl()))->get_parameterhead(); index++, node = node->getNext())
    {
        EventParameterI *p = (EventParameterI *)node;

        if (p == eventparameter)
        {
            break;
        }
    }

    for (instance=0; instance < parent->get_numinstances(); instance++)
    {
        if (parent->get_instancearray()[instance] == eventparameter->m_eventi)
        {
            break;
        }
    }

    handle |= (eventparameter->m_eventi->get_systemid() << PARAMETERHANDLE_ID_SHIFT);
    handle |= (instance                                 << PARAMETERHANDLE_INSTANCE_SHIFT);
    handle |= (index                                    << PARAMETERHANDLE_INDEX_SHIFT);
    handle |= ((eventparameter->m_eventi->get_refcnt() & PARAMETERHANDLE_REFCNT_MASK) << PARAMETERHANDLE_REFCNT_SHIFT);

    return handle;
}


EventI *EventSystemI::getEventPtr(const char *name)
{
    if (!m_mastercategory || !name)
    {
        return 0;
    }

    int i, namelen = FMOD_strlen(name);

    char *projectname = (char *)name;
    for (i=0; (i < namelen) && (projectname[i] != '/'); i++) ;
    if (i >= namelen)
    {
        return 0;
    }
    projectname[i] = 0;

    char *groupname = &projectname[i + 1];
    char *eventname = groupname;

    for (i = FMOD_strlen(eventname) - 1; (i > 0) && (eventname[i] != '/'); i--) ;
    if (i)
    {
        eventname[i] = 0;
        eventname = eventname + i + 1;

        EventProjectI *project = getProjectPtr(projectname);
        if (project)
        {
            EventGroupI *group = project->getGroupPtr(groupname);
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
    }

    return 0;
}


EventI *EventSystemI::getEventPtrFromIDPath(char *path)
{
    if (!m_mastercategory || !path)
    {
        return 0;
    }

    int i, pathlen = FMOD_strlen(path);

    char *projectname = (char *)path;
    for (i=0; (i < pathlen) && (projectname[i] != '/'); i++) ;
    if (i >= pathlen)
    {
        return 0;
    }
    projectname[i] = 0;

    char *group_path = &path[i + 1];
    char *event_id = group_path;

    for (i = FMOD_strlen(event_id) - 1; (i > 0) && (event_id[i] != '/'); i--) ;
    if (i)
    {
        event_id[i] = 0;
        event_id = event_id + i + 1;

        EventProjectI *project = getProjectPtr(projectname);
        if (project)
        {
            EventGroupI *group = project->getGroupPtrFromIDPath(group_path);
            if (group)
            {
                EventI *e = 0;

                int index = FMOD_atoi(event_id);
                if(index >= 0)
                {
                    e = (EventI *)group->m_eventhead.getNodeByIndex(index);
                }

                return e;
            }
        }
    }

    return 0;
}


EventProjectI *EventSystemI::getProjectPtr(const char *name)
{
    if (!m_mastercategory || !name)
    {
        return 0;
    }

    for (LinkedListNode *node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = node->getNext())
    {
        if (((EventProjectI *)node)->m_name && !FMOD_stricmp(((EventProjectI *)node)->m_name, name))
        {
            return (EventProjectI *)node;
        }
    }

    return 0;
}


FMOD_RESULT EventSystemI::getEventSoundPtr(const char *name, EventSound **rs, EventI **re, bool nameless)
{
    if (!name || !rs || !re)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    char *p         = (char *)name;
    char *eventname = p;

    *rs = 0;
    *re = 0;

    for (; *p && ((*p != ';') && (*(p + 1) != ';')); p++) ;
    if (!*p)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *++p = 0;
    p += 2;

    char *layername = p;

    for (; *p && ((*p != ';') && (*(p + 1) != ';')); p++) ;
    if (!*p)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *++p = 0;
    p += 2;

    char *soundname = p;

    EventI *event;
    if(nameless)
    {
        event = getEventPtrFromIDPath(eventname);
    }
    else
    {
        event = getEventPtr(eventname);
    }
    if (!event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    int layerindex = FMOD_atoi(layername);
    int soundpos   = FMOD_atoi(soundname);

    FMOD_RESULT result = event->m_impl->getSound(layerindex, soundpos, rs);
    if (result != FMOD_OK)
    {
        return FMOD_OK;
    }

    *re = event;

    return FMOD_OK;
}


/*
    Get the visual position of a sound in its layer i.e. 0th, 1st, 2nd sound etc.
*/
int EventSystemI::getSoundPosInLayer(EventSound *sound, EventLayer *layer)
{
    int pos = 0;

    for (LinkedListNode *node = layer->m_soundhead.getNext(); node != &layer->m_soundhead; node = node->getNext())
    {
        EventSound *s = (EventSound *)node;

        if (s->m_def->m_x < sound->m_def->m_x)
        {
            pos++;
        }
    }

    return pos;
}


FMOD_RESULT EventSystemI::getSoundMemoryUsed(Sound *sound, unsigned int *memoryused)
{
    if (!sound || !memoryused)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    SoundI *soundi = (SoundI *)sound;
    if (!soundi)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *memoryused = soundi->mMemoryUsed;

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::getProjectById(unsigned int projectid, EventProjectI **project)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!project || !m_eventprojecthead.count())
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *project = 0;

    for (LinkedListNode *node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = node->getNext())
    {
        if (((EventProjectI *)node)->m_id == projectid)
        {
            *project = (EventProjectI *)node;
            return FMOD_OK;
        }
    }

    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventSystemI::generateProjectId(unsigned int *projectid)
{
    if (!m_mastercategory)
    {
        return FMOD_ERR_INITIALIZATION;
    }

    if (!projectid)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    unsigned int i, id = m_lastprojectid;

    for (i=0; i < EVENTHANDLE_POOL_PROJECT_MASK; i++)
    {
        id++;
        if (id > EVENTHANDLE_POOL_PROJECT_MASK)
        {
            id = 0;
        }

        LinkedListNode *node;
        for (node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = node->getNext())
        {
            if (((EventProjectI *)node)->getId() == id)
            {
                /*
                    Found an id clash
                */
                break;
            }
        }

        if (node == &m_eventprojecthead)
        {
            /*
                If we looked through the whole project list and found no id clashes then this id is good
            */
            break;
        }
    }

    if (i >= EVENTHANDLE_POOL_PROJECT_MASK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSystemI::generateProjectId", "More than %d projects loaded. That's too many.\n", EVENTHANDLE_POOL_PROJECT_MASK));
        return FMOD_ERR_EVENT_INTERNAL;
    }

    m_lastprojectid = id;
    *projectid      = id;

    return FMOD_OK;
}


int EventSystemI::getNumSoundbanks()
{
    LinkedListNode *node;
    int numsoundbanks = 0;

    for (node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = node->getNext())
    {
        EventProjectI *eventprojecti = (EventProjectI *)node;
        numsoundbanks += eventprojecti->m_soundbankhead.count();
    }

    return numsoundbanks;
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
FMOD_RESULT EventSystemI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
#endif
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventSystemI::getMemoryUsedImpl(MemoryTracker *tracker)
{
    LinkedListNode *node;

    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTSYSTEM, sizeof(*this));

    if (m_system)
    {
        CHECK_RESULT(((SystemI *)m_system)->getMemoryUsed(tracker));
    }

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    if (m_musicsystem)
    {
        CHECK_RESULT(((MusicSystemI *)m_musicsystem)->getMemoryUsed(tracker));
    }
    #endif

    if (m_mediapath)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_mediapath) + 1);
    }

    if (m_pluginpath)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_pluginpath) + 1);
    }

    if (m_plugin_name && m_numplugins)
    {
        for (int i=0; i < m_numplugins; i++)
        {
            if (m_plugin_name[i])
            {
                tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_plugin_name[i]) + 1);
            }
        }

        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTSYSTEM, m_numpluginnames * sizeof(char *));
    }

    if (m_eventtable)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTSYSTEM, m_num_eventtable_entries * sizeof(EventI *));
    }

    for (node = m_reverbdefhead.getNext(); node != &m_reverbdefhead; node = node->getNext())
    {
        ReverbDef *reverbdef = (ReverbDef *)node;
        CHECK_RESULT(reverbdef->getMemoryUsed(tracker));
    }

    for (node = m_eventreverbhead.getNext(); node != &m_eventreverbhead; node = node->getNext())
    {
        EventReverbI *eventreverbi = (EventReverbI *)node;
        CHECK_RESULT(eventreverbi->getMemoryUsed(tracker));
    }

    for (node = m_eventqueuehead.getNext(); node != &m_eventqueuehead; node = node->getNext())
    {
        EventQueueI *eventqueuei = (EventQueueI *)node;
        CHECK_RESULT(eventqueuei->getMemoryUsed(tracker));
    }

    for (node = m_eventprojecthead.getNext(); node != &m_eventprojecthead; node = node->getNext())
    {
        EventProjectI *eventprojecti = (EventProjectI *)node;
        CHECK_RESULT(eventprojecti->getMemoryUsed(tracker));
    }

    for (node = m_memoryfsbhead.getNext(); node != &m_memoryfsbhead; node = node->getNext())
    {
        MemoryFSB *memoryfsb = (MemoryFSB *)node;
        CHECK_RESULT(memoryfsb->getMemoryUsed(tracker));
    }

    if (m_mastercategory)
    {
        CHECK_RESULT(m_mastercategory->getMemoryUsed(tracker));
    }

    if (m_grouptempbuffer)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTSYSTEM, m_grouptempbuffersize * sizeof(int));
    }

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    if (Composition_GetCoreFactory())
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(RuntimeCoreFactory));

        CHECK_RESULT(Composition_GetCoreFactory()->getCueRepository()->getMemoryUsed(tracker));
        CHECK_RESULT(Composition_GetCoreFactory()->getParameterRepository()->getMemoryUsed(tracker));
        CHECK_RESULT(Composition_GetCoreFactory()->getSceneRepository()->getMemoryUsed(tracker));
        CHECK_RESULT(Composition_GetCoreFactory()->getThemeRepository()->getMemoryUsed(tracker));
        CHECK_RESULT(Composition_GetCoreFactory()->getTimelineRepository()->getMemoryUsed(tracker));
        CHECK_RESULT(Composition_GetCoreFactory()->getSegmentRepository()->getMemoryUsed(tracker));
        CHECK_RESULT(Composition_GetCoreFactory()->getLinkRepository()->getMemoryUsed(tracker));
    }
    #endif

    return FMOD_OK;
}


FMOD_RESULT EventSystemI::getMemoryUsed(unsigned int category, MemoryTracker *tracker)
{
    if (!tracker)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    CHECK_RESULT(getMemoryUsed(0));
    CHECK_RESULT(getMemoryUsed(tracker));

    return FMOD_OK;
}

#endif

}
