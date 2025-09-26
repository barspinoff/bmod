/*
    fmod_eventi.h - Implementation of data-driven event classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2005.
*/

#ifndef __FMOD_EVENTSYSTEMI_H__
#define __FMOD_EVENTSYSTEMI_H__

#ifndef __FMOD_EVENT_H__
#include "fmod_event.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _SYSTEM_STRING_H
#include "fmod_string.h"
#endif
#ifndef _INC_STDIO      // Could do to be more cross-platform...
#include <stdio.h>
#endif
#ifndef _FMOD_FILE_DISK_H
#include "fmod_file_disk.h"
#endif
#ifndef _FMOD_EVENTGROUPI_H
#include "fmod_eventgroupi.h"
#endif
#ifndef _FMOD_EVENTPROJECTI_H
#include "fmod_eventprojecti.h"
#endif
#ifndef __FMOD_SOUNDBANK_H__
#include "fmod_soundbank.h"
#endif
#ifndef _FMOD_SOUNDDEF_H
#include "fmod_sounddef.h"
#endif
#ifndef __FMOD_EVENTREVERB_H__
#include "fmod_eventreverb.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

#if defined(PLATFORM_XENON) || (defined(PLATFORM_WINDOWS) && !defined(PLATFORM_WINDOWSRT)) || defined(PLATFORM_PS3) || defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_DURANGO) || defined(PLATFORM_ORBIS)
    #define FMOD_SUPPORT_AUDITIONCLIENT
#endif

/*
    Values for EventSystem::m_flags
*/
const unsigned int EVENTSYSTEM_FLAGS_ATTACH                 = 0x00000001;
const unsigned int EVENTSYSTEM_FLAGS_AUDITION               = 0x00000002;
const unsigned int EVENTSYSTEM_FLAGS_NAMELESS               = 0x00000004;
const unsigned int EVENTSYSTEM_FLAGS_UPDATE_DISTANCEPARAM   = 0x00000008;

namespace FMOD
{
    class System;
    class MusicSystemI;
    class EventSystemI;
    class EventCategoryI;
    class BucketHash;

    class MemoryFSB : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

      public:
        char          m_name[FMOD_STRING_MAXNAMELEN];
        Sound        *m_sound;
        int           m_streaminstance;
    };

//AJS
    const unsigned int MEMCATEGORY_FEV      = 0x00000001;
    const unsigned int MEMCATEGORY_INSTANCE = 0x00000002;
    const unsigned int MEMCATEGORY_WAVEDATA = 0x00000004;
    const unsigned int MEMCATEGORY_STREAMS  = 0x00000008;
    const unsigned int MEMCATEGORY_SAMPLES  = 0x00000010;
    const unsigned int MEMCATEGORY_STRINGS  = 0x00000020;
    const unsigned int MEMCATEGORY_ALL      = 0xFFFFFFFF;


    class EventSystemI : public EventSystem, public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        System                    *m_system;
        MusicSystemI              *m_musicsystem;
        EventProjectI             *m_musicproject;
        bool                       m_hasmusicdata; // FIXME this is temporary
        char                      *m_mediapath;
        char                      *m_pluginpath;
        unsigned int               m_time;
        int                        m_numplugins;        // How many DSP plugins are known to the system
        int                        m_numpluginnames;    // Number of entries in m_plugin_name array. This should be > m_numplugins to allow user to call registerDSP a few times without a realloc
        char                     **m_plugin_name;       // Array of DSP plugin names
#ifdef FMOD_SUPPORT_AUDITIONCLIENT
        FILE                      *m_synchfile;
        char                      *m_exportpath;        // For audition client
#endif
        unsigned int               m_num_eventtable_entries;    // Number of entries in the event table. Note: There may be free slots in the event table if EventProject::release was called
        unsigned int               m_num_loadedevents;          // Actual number of events loaded. May be less than the number of eventtable entries if EventProject::release was called
        EventI                    *m_eventtable[1<<EVENTHANDLE_ID_BITS];
        BucketHash                *m_eventguidhash;
        LinkedListNode             m_reverbdefhead;
        LinkedListNode             m_eventreverbhead;
        LinkedListNode             m_eventqueuehead;
        LinkedListNode             m_eventprojecthead;
        LinkedListNode             m_memoryfsbhead;
        EventCategoryI            *m_mastercategory;
        EventCategoryI            *m_musiccategory;
        ChannelGroup              *m_musicchannelgroup;
        unsigned int               m_flags;
        unsigned int               m_initflags;
        unsigned int               m_system_initflags;
        int                        m_maxstreamsperbank;
        unsigned int               m_project_numevents;
        void                      *m_userdata;
        int                       *m_grouptempbuffer;
        int                        m_grouptempbuffersize;
        unsigned int               m_lastprojectid;
        char                       m_currentlanguage[FMOD_STRING_MAXNAMELEN];

        EventSystemI();

        FMOD_RESULT                createEventHandle      (EventI *event, Event **desthandle, FMOD_EVENT_MODE eventmode, bool pooled = false);
        unsigned int               createEventParameterHandle(EventParameterI *eventparameter);
        EventI                    *getEventPtr            (const char *name);
        EventI                    *getEventPtrFromIDPath  (char *path);
        EventProjectI             *getProjectPtr          (const char *name);
        FMOD_RESULT                getEventSoundPtr       (const char *name, EventSound **sound, EventI **event, bool nameless);
        int                        getSoundPosInLayer     (EventSound *sound, EventLayer *layer);
        FMOD_RESULT                getSoundMemoryUsed     (Sound *sound, unsigned int *memoryused);
        FMOD_RESULT                clearReverb            ();
        FMOD_RESULT                getReverbDef           (const char *reverbdefname, ReverbDef **reverbdef, int *index = 0);
        FMOD_RESULT                getReverbDef           (const int index, ReverbDef **reverbdef);
        FMOD_RESULT                getProjectById         (unsigned int projectid, EventProjectI **project);
        FMOD_RESULT                generateProjectId      (unsigned int *projectid);
        int                        getNumSoundbanks       ();

#ifdef __FMOD_EVENT_TOOL
        virtual FMOD_RESULT        loadSound              (const char *filename, const char *soundbankname, FMOD_MODE mode, SoundBankWaveform *soundbankwaveform, Sound **sound) { return FMOD_OK; }
#endif
        virtual FMOD_RESULT        loadPlugins            ();
        virtual FMOD_RESULT        getPluginNames         ();
        virtual FMOD_RESULT        createDSPByName        (const char *dspname, DSP **unit);
        virtual bool               getMute                () { return false; }
        virtual FMOD_RESULT        rebuildGUIDTable       (unsigned int num_eventtable_entries, unsigned int num_loadedevents);
        virtual FMOD_RESULT        rebuildEventTable      (unsigned int num_eventtable_entries, unsigned int num_loadedevents);
        virtual FMOD_RESULT        createEventTable       (unsigned int num_eventtable_entries, EventGroupI *eventgroup = 0);
        virtual void               setEventTableEntry     (unsigned int num_eventtable_entries, unsigned int systemid, EventI *event);
        virtual unsigned int       getEventID             (unsigned int *new_num_eventtable_entries);
        unsigned int               getFlags               () { return m_flags; }
        virtual FMOD_RESULT        setFlags               (unsigned int flags);
        virtual FMOD_RESULT        readSoundDefDef        (File *file, unsigned int fileversion, SoundDefDef *sounddefdef);
#ifdef __FMOD_EVENT_TOOL
        static FMOD_RESULT        buildEventI            (const unsigned int eventdataflags, const unsigned int eventtype, EventMemPool *mempool, EventI **e);
#else
        virtual FMOD_RESULT        buildEventI            (const unsigned int eventdataflags, const unsigned int eventtype, EventMemPool *mempool, EventI **e);
#endif

        // Initialization / system functions.
        virtual FMOD_RESULT        init                   (int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata, FMOD_EVENT_INITFLAGS eventflags);
        virtual FMOD_RESULT        close                  ();
        virtual FMOD_RESULT        release                ();
        virtual FMOD_RESULT        update                 ();
        virtual FMOD_RESULT        setMediaPath           (const char *path);
        virtual FMOD_RESULT        setPluginPath          (const char *path);
        virtual FMOD_RESULT        getVersion             (unsigned int *version);
        virtual FMOD_RESULT        getInfo                (FMOD_EVENT_SYSTEMINFO *info);
        virtual FMOD_RESULT        getSystemObject        (System **system);
        virtual FMOD_RESULT        getMusicSystem         (MusicSystem **musicsystem);
        virtual FMOD_RESULT        setLanguage            (const char *language);
        virtual FMOD_RESULT        getLanguage            (char *language);
        virtual FMOD_RESULT        registerDSP            (FMOD_DSP_DESCRIPTION *description, unsigned int *handle);

        // FEV load/unload.
        virtual FMOD_RESULT        load                   (const char *name_or_data, FMOD_EVENT_LOADINFO *loadinfo, EventProject **project);
        virtual FMOD_RESULT        unload                 ();

        // Event,EventGroup,EventCategory Retrieval.
        virtual FMOD_RESULT        getProject             (const char *name, EventProject **project);
        virtual FMOD_RESULT        getProjectByIndex      (int index, EventProject **project);
        virtual FMOD_RESULT        getNumProjects         (int *numprojects);
        virtual FMOD_RESULT        getCategory            (const char *name, EventCategory **category);
        virtual FMOD_RESULT        getCategoryByIndex     (int index, EventCategory **category);
        virtual FMOD_RESULT        getMusicCategory       (EventCategory **category);
        virtual FMOD_RESULT        getNumCategories       (int *numcategories);
        virtual FMOD_RESULT        getGroup               (const char *name, bool cacheevents, EventGroup **group);
        virtual FMOD_RESULT        getEvent               (const char *name, FMOD_EVENT_MODE mode, Event **event);
        virtual FMOD_RESULT        getEventBySystemID     (unsigned int systemid, FMOD_EVENT_MODE mode, Event **event);
        virtual FMOD_RESULT        getEventByGUID         (const FMOD_GUID *guid, FMOD_EVENT_MODE mode, Event **event);
        virtual FMOD_RESULT        getEventByGUIDString   (const char *guid, FMOD_EVENT_MODE mode, Event **event);
        virtual FMOD_RESULT        getNumEvents           (int *numevents);

        // Reverb interfaces.
        virtual FMOD_RESULT        setReverbProperties    (const FMOD_REVERB_PROPERTIES* prop);
        virtual FMOD_RESULT        getReverbProperties    (FMOD_REVERB_PROPERTIES* prop);

        virtual FMOD_RESULT        getReverbPreset        (const char *name, FMOD_REVERB_PROPERTIES *prop, int *index);
        virtual FMOD_RESULT        getReverbPresetByIndex (const int index, FMOD_REVERB_PROPERTIES *prop, char **name);
        virtual FMOD_RESULT        getNumReverbPresets    (int *numpresets);
        
        virtual FMOD_RESULT        createReverb           (EventReverb **eventreverb);
        virtual FMOD_RESULT        setReverbAmbientProperties(FMOD_REVERB_PROPERTIES *prop);
        virtual FMOD_RESULT        getReverbAmbientProperties(FMOD_REVERB_PROPERTIES *prop);

        // Event queue interfaces.
        virtual FMOD_RESULT        createEventQueue       (EventQueue **queue);
        virtual FMOD_RESULT        createEventQueueEntry  (Event *event, EventQueueEntry **entry);

        // 3D Listener interface.
        virtual FMOD_RESULT        set3DNumListeners      (int numlisteners);
        virtual FMOD_RESULT        get3DNumListeners      (int *numlisteners);
        virtual FMOD_RESULT        set3DListenerAttributes(int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up);
        virtual FMOD_RESULT        get3DListenerAttributes(int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up);

        // Get/set user data
        virtual FMOD_RESULT        setUserData            (void *userdata);
        virtual FMOD_RESULT        getUserData            (void **userdata);

        // Pre-loading FSB files (from disk or from memory).
        virtual FMOD_RESULT        preloadFSB             (const char *filename, int streaminstance, Sound *sound, bool unloadprevious = false);
        virtual FMOD_RESULT        unloadFSB              (const char *filename, int streaminstance);

        virtual FMOD_RESULT        getMemoryInfo          (unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);

                FMOD_RESULT        getPreloadedFSB        (const char *filename, int streaminstance, Sound **sound);

        static FMOD_RESULT      validate(EventSystem *sound, EventSystemI **systemi);

        #ifdef FMOD_SUPPORT_AUDITIONCLIENT

        virtual FMOD_RESULT        openFile               (const char *filename);
        virtual FMOD_RESULT        closeFile              (const char *filename);
        virtual FMOD_RESULT        writeFileData          (char *buffer, int buffersize);
        virtual FMOD_RESULT        callEventCallback      (FMOD::EventI *event, FMOD_EVENT_CALLBACKTYPE type, void *param1, void *param2, bool allinstances);
        virtual FMOD_RESULT        targetObjectCommand    (char *name, int command, int paramlen, void *param);
        
        #endif

#ifdef FMOD_SUPPORT_MEMORYTRACKER
        virtual FMOD_RESULT        getMemoryUsed          (unsigned int category, MemoryTracker *tracker);
#endif

      private :

        FMOD_RESULT                loadLegacyFEV(File* file, const char* name_or_data,FMOD_EVENT_LOADINFO* loadinfo,EventProject** project);
        FMOD_RESULT                readLegacyData(File* file, const char* name_or_data,FMOD_EVENT_LOADINFO* loadinfo,int fileversion,unsigned int sizeof_sounddef_pool,EventProjectI* newproject);
        FMOD_RESULT                loadChunkedFEV(File* file, const char* name_or_data,FMOD_EVENT_LOADINFO *loadinfo,EventProject** project);
        FMOD_RESULT                freeEventsByBank(const char *name, bool stopevents);
        bool                       soundBankMatchesFilename(SoundBank* soundbank, const char* filename);

        friend class LegacyDataReader;
    };

    extern EventSystemI *g_eventsystemi;
    extern FMOD_RESULT   createDirectory(char *dirname);
}


#endif
