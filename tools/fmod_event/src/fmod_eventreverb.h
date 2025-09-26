/*
    fmod_eventreverb.h - Event reverb class
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTREVERB_H__
#define __FMOD_EVENTREVERB_H__

#ifndef __FMOD_EVENT_HPP__
#include "fmod_event.hpp"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

/*
    Values for EventReverb::m_flags
*/
const unsigned int EVENTREVERB_FLAGS_ACTIVE = 0x00000001;

namespace FMOD
{
    class EventProjectI;
    class EventSystemI;
    class EventDataVisitor;

    class ReverbDef : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        char                   *m_name;
        FMOD_REVERB_PROPERTIES  m_props;
        EventProjectI          *m_eventproject;

        ReverbDef();
        FMOD_RESULT             init(ReverbDef *that);
        FMOD_RESULT             release();
        FMOD_RESULT             accept( EventDataVisitor* visitor );

    };

    class EventReverbI : public EventReverb, public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        ReverbDef              *m_parent;
        FMOD_REVERB_PROPERTIES  m_props;
        unsigned int            m_flags;
        EventSystemI           *m_eventsystemi;
        Reverb                 *m_reverb;
        void                   *m_userdata;

        EventReverbI();

        FMOD_RESULT                init(Reverb *reverb);

        virtual FMOD_RESULT F_API  release();
        virtual FMOD_RESULT F_API  set3DAttributes(const FMOD_VECTOR *position, float mindistance, float maxdistance);
        virtual FMOD_RESULT F_API  get3DAttributes(FMOD_VECTOR *position, float *mindistance, float *maxdistance);
        virtual FMOD_RESULT F_API  setProperties(const FMOD_REVERB_PROPERTIES *props);
        virtual FMOD_RESULT F_API  getProperties(FMOD_REVERB_PROPERTIES *props);
        virtual FMOD_RESULT F_API  setActive(bool active);
        virtual FMOD_RESULT F_API  getActive(bool *active);
        virtual FMOD_RESULT F_API  setUserData(void *userdata);
        virtual FMOD_RESULT F_API  getUserData(void **userdata);
        virtual FMOD_RESULT F_API  getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);
    };
}


#endif
