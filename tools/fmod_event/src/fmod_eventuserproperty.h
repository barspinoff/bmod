/*
    fmod_eventuserproperty.h - Event user property class
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTUSERPROPERTY_H__
#define __FMOD_EVENTUSERPROPERTY_H__

#ifndef __FMOD_EVENT_H__
#include "fmod_event.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{
    class File;
    class EventMemPool;
    class EventDataVisitor;

    class UserProperty : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        char                    *m_name;
        FMOD_EVENTPROPERTY_TYPE  m_type;
        void                    *m_value;

        UserProperty();

        FMOD_RESULT init(UserProperty *that);
        FMOD_RESULT release(EventMemPool *pool);
        FMOD_RESULT load(File *file, unsigned int fileversion, EventMemPool *pool);

        FMOD_RESULT accept( EventDataVisitor* visitor );

    };
}

#endif
