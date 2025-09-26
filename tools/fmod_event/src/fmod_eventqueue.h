/*
    fmod_eventqueue.h - Event queue class
    Copyright (c), Firelight Technologies Pty, Ltd. 2010-2011.
*/

#ifndef __FMOD_EVENTQUEUE_H__
#define __FMOD_EVENTQUEUE_H__

#ifndef __FMOD_EVENT_HPP__
#include "fmod_event.hpp"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{
    class EventI;
    class EventCategoryI;

    /*
        Values for EventQueueEntryI::m_flags
    */
    const unsigned char EVENTQUEUEENTRY_FLAGS_STARTED      = 0x00000001;
    const unsigned char EVENTQUEUEENTRY_FLAGS_INTERRUPT    = 0x00000002;
    const unsigned char EVENTQUEUEENTRY_FLAGS_STOP_PENDING = 0x00000004;

    const unsigned char EVENTQUEUEENTRY_PRIORITY_MIN       = 0;
    const unsigned char EVENTQUEUEENTRY_PRIORITY_MAX       = 255;
    const unsigned char EVENTQUEUEENTRY_PRIORITY_DEFAULT   = 128;

    class DuckingCategory : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        private :

        EventCategoryI *m_category;         // Category to duck the volume of
        float           m_ducked_volume;    // Volume to duck down to
        float           m_unducked_volume;  // Volume to unduck the volume to
        unsigned int    m_duck_time;        // How long to ramp down to the ducked volume
        unsigned int    m_unduck_time;      // How long to ramp back up to the unducked volume
        unsigned int    m_timer;            // How long until reach target volume
        unsigned short  m_flags;            // Whether we're ducking or unducking etc.

        /*
            Values for m_flags
        */
        enum
        {
            MASK_STATE = 0x00000003
        };

        enum State
        {
            Unducked    = 0x00000000,
            Ducked      = 0x00000001,
            Unducking   = 0x00000002,
            Ducking     = 0x00000003
        };

        State           state() const;
        void            setState(State state);

        public :

        DuckingCategory();

        FMOD_RESULT     init(EventCategoryI *category, float ducked_volume, float unducked_volume, unsigned int duck_time, unsigned int unduck_time);
        FMOD_RESULT     release();
        FMOD_RESULT     update(unsigned int elapsed);
        FMOD_RESULT     startDucking();
        FMOD_RESULT     stopDucking();
    };

    class EventQueueEntryI : public EventQueueEntry, public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        private :

        void           *m_userdata;
        Event          *m_infoonlyevent;
        Event          *m_realevent;
        unsigned char   m_flags;
        unsigned char   m_priority;
        unsigned int    m_expirytime;
        unsigned int    m_delaytime;

        public :

        EventQueueEntryI();

        FMOD_RESULT               init               (Event *infoonlyevent);
        FMOD_RESULT               update             (unsigned int elapsed);
        FMOD_RESULT               setRealEvent       (Event *realevent);

        unsigned char             getFlags           () { return m_flags; }
        void                      setFlags           (unsigned char p) { m_flags = p; }
        unsigned char             getPriority        () { return m_priority; }
        unsigned int              getExpiryTime      () { return m_expirytime; }
        unsigned int              getDelayTime       () { return m_delaytime; }

        virtual FMOD_RESULT F_API release            ();
        virtual FMOD_RESULT F_API getInfoOnlyEvent   (Event **infoonlyevent);
        virtual FMOD_RESULT F_API getRealEvent       (Event **realevent);
        virtual FMOD_RESULT F_API setPriority        (unsigned char priority);
        virtual FMOD_RESULT F_API getPriority        (unsigned char *priority);
        virtual FMOD_RESULT F_API setExpiryTime      (unsigned int expirytime);
        virtual FMOD_RESULT F_API getExpiryTime      (unsigned int *expirytime);
        virtual FMOD_RESULT F_API setDelayTime       (unsigned int delay);
        virtual FMOD_RESULT F_API getDelayTime       (unsigned int *delay);
        virtual FMOD_RESULT F_API setInterrupt       (bool interrupt);
        virtual FMOD_RESULT F_API getInterrupt       (bool *interrupt);
        virtual FMOD_RESULT F_API setCrossfadeTime   (int crossfade);
        virtual FMOD_RESULT F_API getCrossfadeTime   (int *crossfade);
        virtual FMOD_RESULT F_API setUserData        (void *userdata);
        virtual FMOD_RESULT F_API getUserData        (void **userdata);
        virtual FMOD_RESULT F_API getMemoryInfo      (unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);
    };


    /*
        Values for EventQueueI::m_flags
    */
    const unsigned int EVENTQUEUE_FLAGS_PAUSED    = 0x00000001;

    class EventQueueI : public EventQueue, public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        private :

        void                     *m_userdata;
        LinkedListNode            m_entryhead;
        FMOD_EVENTQUEUE_CALLBACK  m_callback;
        void                     *m_callbackuserdata;
        unsigned int              m_flags;
        LinkedListNode            m_duckingcategory_include;

        public :

        EventQueueI();

        FMOD_RESULT               init               ();
        FMOD_RESULT               update             (unsigned int elapsed);
        FMOD_RESULT               callCallback       (FMOD_EVENTQUEUE_CALLBACKTYPE type, EventQueueEntryI *entryi);
        FMOD_RESULT               getFirstEntry      (EventQueueEntryI **entryi);
        FMOD_RESULT               startDucking       ();
        FMOD_RESULT               stopDucking        ();

        virtual FMOD_RESULT F_API release            ();
        virtual FMOD_RESULT F_API add                (EventQueueEntry *entry, bool allow_duplicates);
        virtual FMOD_RESULT F_API remove             (EventQueueEntry *entry);
        virtual FMOD_RESULT F_API removeHead         ();
        virtual FMOD_RESULT F_API clear              (bool stopallevents);
        virtual FMOD_RESULT F_API findFirstEntry     (EventQueueEntry **entry);
        virtual FMOD_RESULT F_API findNextEntry      (EventQueueEntry **entry);
        virtual FMOD_RESULT F_API setPaused          (bool paused);
        virtual FMOD_RESULT F_API getPaused          (bool *paused);
        virtual FMOD_RESULT F_API includeDuckingCategory (EventCategory *category, float ducked_volume, float unducked_volume, unsigned int duck_time, unsigned int unduck_time);
        virtual FMOD_RESULT F_API excludeDuckingCategory (EventCategory *category);
        virtual FMOD_RESULT F_API setCallback        (FMOD_EVENTQUEUE_CALLBACK callback, void *callbackuserdata);
        virtual FMOD_RESULT F_API setUserData        (void *userdata);
        virtual FMOD_RESULT F_API getUserData        (void **userdata);
        virtual FMOD_RESULT F_API dump               ();
        virtual FMOD_RESULT F_API getMemoryInfo      (unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);
    };
}

#endif
