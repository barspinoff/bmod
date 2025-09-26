#ifndef _FMOD_EVENTGROUPI_H
#define _FMOD_EVENTGROUPI_H

#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{
    const int MAX_GROUP_NAME_LEN = 2048;

    class EventGroupI : public EventGroup, public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        IndexPointer<char>  m_name;
        int                 m_index;
        EVENT_FLAGS         m_flags;
        short int           m_playcount;
        short int           m_loading;
        FMOD_RESULT         m_asyncresult;
        EventGroupI        *m_eventgrouphead;
        EventGroupI        *m_parentgroup;
        EventProjectI      *m_project;
        LinkedListNode      m_eventhead;
        LinkedListNode      m_userpropertyhead;
        EventGroupI        *m_eventgroupmemory;
        int                 m_numeventgroups;
        void               *m_userdata;
        int                 m_numsoundbanks;     // The number of SoundBanks referenced by the Events in this group
        SoundBank         **m_soundbank;         // Pointers to all the SoundBanks referenced by the Events in this group
        int               **m_bankentry_array;   // Array of ptrs to arrays of what soundbank entries are referenced

        EventGroupI();

        FMOD_RESULT         init                    ();
        FMOD_RESULT         init                    (EventGroupI *that);

        FMOD_RESULT         getEventPtr             (const char *name, EventI **e, EventGroupI **g);
        EventGroupI        *getGroupPtr             (const char *name);
        FMOD_RESULT         addEvent                (EventI *event);
        FMOD_RESULT         addGroup                (EventGroupI *group);
        FMOD_RESULT         buildSoundBankList      ();
        FMOD_RESULT         load                    (File *fp, unsigned int fileversion, FMOD_EVENT_LOADINFO *loadinfo, unsigned int *new_num_eventtable_entries);
        FMOD_RESULT         loadEnvelopes           (File *fp, unsigned int fileversion, EventLayer *eventlayer, int num_envelopes);
        FMOD_RESULT         updateTimeParameters    (unsigned int elapsed);
        FMOD_RESULT         duplicateEvent          (EventI *srcevent, EventI **dstevent);
        FMOD_RESULT         createInstances         (EventI *eventi);
        FMOD_RESULT         getEventInstance        (EventI *srcevent, Event **dstevent, FMOD_EVENT_MODE eventmode);
        FMOD_RESULT         stealEventInstance      (EventI *srcevent, EventI **event, bool pooled);
        FMOD_RESULT         release                 (EventMemPool* pool, bool freethis);
        FMOD_RESULT         loadEventDataInternal   (FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE eventmode, EventI *event);
        FMOD_RESULT         freeEventDataInternal   (EventI *event, bool waituntilready = true, bool singleinstance = false);
        FMOD_RESULT         freeInstanceData        (EventI *event, bool waituntilready);
        FMOD_RESULT         freeSampleData          (EventI *event);
        FMOD_RESULT         adjustLoadCount         (int diff);

        FMOD_RESULT        accept                    ( EventDataVisitor* visitor ) { return visitor->visitEventGroupI( this ); }


        virtual FMOD_RESULT F_API loadEventData     (FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE eventmode);
        virtual FMOD_RESULT F_API freeEventData     (Event *event, bool waituntilready = true);
        virtual FMOD_RESULT F_API getInfo           (int *index, char **name);
        virtual FMOD_RESULT F_API getGroup          (const char *name, bool cacheevents, EventGroup **group);
        virtual FMOD_RESULT F_API getGroupByIndex   (int index, bool cacheevents, EventGroup **group);
        virtual FMOD_RESULT F_API getParentGroup    (EventGroup **group);
        virtual FMOD_RESULT F_API getParentProject  (EventProject **project);
        virtual FMOD_RESULT F_API getNumGroups      (int *numgroups);
        virtual FMOD_RESULT F_API getEvent          (const char *name, FMOD_EVENT_MODE eventmode, Event **event);
        virtual FMOD_RESULT F_API getEventByIndex   (int index, FMOD_EVENT_MODE eventmode, Event **event);
        virtual FMOD_RESULT F_API getNumEvents      (int *numevents);
        virtual FMOD_RESULT F_API getProperty       (const char *propertyname, void *value);
        virtual FMOD_RESULT F_API getPropertyByIndex(int propertyindex, void *value);
        virtual FMOD_RESULT F_API getNumProperties  (int *numproperties);
        virtual FMOD_RESULT F_API getState          (FMOD_EVENT_STATE *state);
        virtual FMOD_RESULT F_API setUserData       (void *userdata);
        virtual FMOD_RESULT F_API getUserData       (void **userdata);
        virtual FMOD_RESULT F_API getMemoryInfo     (unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);
    };
}

#endif
