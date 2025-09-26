/*
    fmod_eventuserproperty.cpp - Event user property class
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTUSERPROPERTY_H__
#include "fmod_eventuserproperty.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif

namespace FMOD
{

UserProperty::UserProperty()
{
    m_name  = 0;
    m_type  = FMOD_EVENTPROPERTY_TYPE_INT;
    m_value = 0;
}


FMOD_RESULT UserProperty::init(UserProperty *that)
{
    m_name = 0;
    if (that->m_name)
    {
        m_name = FMOD_strdup(that->m_name);
        if (!m_name)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    m_type  = that->m_type;

    if (m_type == FMOD_EVENTPROPERTY_TYPE_STRING)
    {
        if (that->m_value)
        {
            m_value = FMOD_strdup((char *)that->m_value);
            if (!m_value)
            {
                return FMOD_ERR_MEMORY;
            }
        }
    }
    else
    {
        m_value = that->m_value;
    }

    return FMOD_OK;
}


FMOD_RESULT UserProperty::release(EventMemPool *pool)
{
    if (m_name)
    {
        EventMemPool_free(pool, m_name);
    }

    if ((m_type == FMOD_EVENTPROPERTY_TYPE_STRING) && m_value)
    {
        EventMemPool_free(pool, m_value);
    }

    EventSystem_Memory_Free(this);
    
    return FMOD_OK;
}


FMOD_RESULT UserProperty::load(File *file, unsigned int fileversion, EventMemPool *pool)
{
    FMOD_RESULT  result;
    unsigned int name_len;

    result = file->read(&name_len, 4, 1);
    if (result != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "file->read 57\n"));
        return result;
    }

    m_name = EventMemPool_newArray(pool, char, name_len);
    if (!m_name)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "m_name\n"));
        return FMOD_ERR_MEMORY;
    }
    result = file->read(m_name, 1, name_len);
    if (result != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "file->read 58\n"));
        return result;
    }

    result = file->read(&m_type, 4, 1);
    if (result != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "file->read 59\n"));
        return result;
    }

    switch (m_type)
    {
        int value;

        case FMOD_EVENTPROPERTY_TYPE_INT :
            result = file->read(&value, 1, 4); // Can't read straight into m_value because pointer could be 64 bit
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "file->read 60\n"));
                return result;
            }
            m_value = (void *)((FMOD_SINT_NATIVE)value);

            #ifdef PLATFORM_ENDIAN_BIG
            m_value = (void *)((FMOD_UINT_NATIVE)FMOD_SWAPENDIAN_DWORD((FMOD_UINT_NATIVE)m_value));
            #endif
            break;

        case FMOD_EVENTPROPERTY_TYPE_FLOAT :
        {
            result = file->read(&value, 1, 4); // Can't read straight into m_value because pointer could be 64 bit
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "file->read 61\n"));
                return result;
            }
            m_value = (void *)((FMOD_SINT_NATIVE)value);

            #ifdef PLATFORM_ENDIAN_BIG
            m_value = (void *)((FMOD_UINT_NATIVE)FMOD_SWAPENDIAN_DWORD((FMOD_UINT_NATIVE)m_value));
            #endif
            break;
        }

        case FMOD_EVENTPROPERTY_TYPE_STRING :
        {
            result = file->read(&name_len, 4, 1);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "file->read 62\n"));
                return result;
            }

            m_value = EventMemPool_newArray(pool, char, name_len);
            if (!m_value)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "m_value\n"));
                return FMOD_ERR_MEMORY;
            }

            result = file->read(m_value, 1, name_len);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "UserProperty::load", "file->read 63\n"));
                return result;
            }
            break;
        }
    }

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT UserProperty::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_USERPROPERTY, sizeof(*this));

    if (m_name)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_name) + 1);
    }

    if ((m_type == FMOD_EVENTPROPERTY_TYPE_STRING) && m_value)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen((char *)m_value) + 1);
    }

    return FMOD_OK;
}

#endif

FMOD_RESULT UserProperty::accept( EventDataVisitor* visitor )
{
    return visitor->visitUserProperty(this);
}


}
