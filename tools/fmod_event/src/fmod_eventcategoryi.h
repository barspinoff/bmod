/*
    fmod_categoryi.h - Implementation of data-driven event category classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2006.
*/

#ifndef __FMOD_EVENTCATEGORYI_H__
#define __FMOD_EVENTCATEGORYI_H__

#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

/*
    Values for EventCategoryI::m_flags
*/
const unsigned int EVENTCATEGORY_FLAGS_MAXPLAYBACKSBEHAVIOUR_MASK = 0x00000007; /* Max playbacks behaviour field. */
const unsigned int EVENTCATEGORY_FLAGS_STEALOLDEST         = 0x00000000; /* Default */
const unsigned int EVENTCATEGORY_FLAGS_STEALNEWEST         = 0x00000001;
const unsigned int EVENTCATEGORY_FLAGS_STEALQUIETEST       = 0x00000002;
const unsigned int EVENTCATEGORY_FLAGS_STEALFAIL           = 0x00000003;
const unsigned int EVENTCATEGORY_FLAGS_STEALFAILIFQUIETEST = 0x00000004;
const unsigned int EVENTCATEGORY_FLAGS_PAUSED              = 0x00010000;
const unsigned int EVENTCATEGORY_FLAGS_MUTED               = 0x00020000;

namespace FMOD
{
    const int MAX_CATEGORY_NAME_LEN = 4096;

    class EventLayer;

    class EventCategoryI : public EventCategory, public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        char                      *m_name;
        int                        m_index;
        float                      m_volume;
        float                      m_duckvolume;
        float                      m_pitch;
        unsigned int               m_maxplaybacks;
        unsigned short             m_playcount;
        unsigned int               m_flags;
        LinkedListNode             m_eventhead;
        ChannelGroup              *m_channelgroup;
        EventCategoryI            *m_categoryhead;      // List of sub-categories
        EventCategoryI            *m_parentcategory;
        void                      *m_userdata;

        EventCategoryI();

        FMOD_RESULT                init();
        FMOD_RESULT                init(EventCategoryI *that);
        FMOD_RESULT                release();

        EventCategoryI            *getCategoryPtr(const char *name);
        FMOD_RESULT                load(File *file, unsigned int fileversion, FMOD_EVENT_LOADINFO *loadinfo, EventCategoryI *parentcategory, const char *categorypath);
        FMOD_RESULT                createDSPNetwork(EventCategoryI *parentcategory);
        FMOD_RESULT                releaseDSPNetwork();
        FMOD_RESULT                addCategory(EventCategoryI *category);
        FMOD_RESULT                mergeCategory(EventCategoryI *category, bool override);
        FMOD_RESULT                stealEvent(EventI *event);
        FMOD_RESULT                setDuckVolume(float volume);
        FMOD_RESULT                getDuckVolume(float *volume);
        FMOD_RESULT                updateEventPauseState(bool paused, bool setflag = true);
        bool                       isReallyPaused() const;

        virtual FMOD_RESULT F_API  getInfo(int *index, char **name);
        virtual FMOD_RESULT F_API  getCategory(const char *name, EventCategory **category);
        virtual FMOD_RESULT F_API  getCategoryByIndex(int index, EventCategory **category);
        virtual FMOD_RESULT F_API  getNumCategories(int *numcategories);
        virtual FMOD_RESULT F_API  getParentCategory(EventCategory **category);
        virtual FMOD_RESULT F_API  getEventByIndex(int index, FMOD_EVENT_MODE eventmode, Event **event);
        virtual FMOD_RESULT F_API  getNumEvents(int *numevents);
        virtual FMOD_RESULT F_API  stopAllEvents();
        virtual FMOD_RESULT F_API  setVolume(float volume);
        virtual FMOD_RESULT F_API  getVolume(float *volume);
        virtual FMOD_RESULT F_API  setPitch(float pitch, FMOD_EVENT_PITCHUNITS units = FMOD_EVENT_PITCHUNITS_RAW);
        virtual FMOD_RESULT F_API  getPitch(float *pitch, FMOD_EVENT_PITCHUNITS units = FMOD_EVENT_PITCHUNITS_RAW);
        virtual FMOD_RESULT F_API  setPaused(bool paused);
        virtual FMOD_RESULT F_API  getPaused(bool *paused);
        virtual FMOD_RESULT F_API  setMute(bool paused);
        virtual FMOD_RESULT F_API  getMute(bool *paused);
        virtual FMOD_RESULT F_API  getChannelGroup(ChannelGroup **channelgroup);
        virtual FMOD_RESULT F_API  setUserData(void *userdata);
        virtual FMOD_RESULT F_API  getUserData(void **userdata);
        virtual FMOD_RESULT F_API  getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);
    };
}


#endif
