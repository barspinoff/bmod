/*
    fmod_eventreverb.cpp - Event reverb class
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTREVERB_H__
#include "fmod_eventreverb.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef _FMOD_REVERBI_H
#include "fmod_reverbi.h"
#endif

#include <string.h>

namespace FMOD
{

ReverbDef::ReverbDef()
{
    m_name = 0;
    FMOD_REVERB_PROPERTIES props = FMOD_PRESET_OFF;
    FMOD_memcpy(&m_props, &props, sizeof(FMOD_REVERB_PROPERTIES));
    m_eventproject = 0;
}


FMOD_RESULT ReverbDef::init(ReverbDef *that)
{
    if (that->m_name)
    {
        m_name = EventSystem_strdup(that->m_name);
        if (!m_name)
        {
            return FMOD_ERR_MEMORY;
        }
    }
    else
    {
        m_name = 0;
    }

    FMOD_memcpy(&m_props, &(that->m_props), sizeof(FMOD_REVERB_PROPERTIES));
    m_eventproject = 0;

    return FMOD_OK;
}


FMOD_RESULT ReverbDef::release()
{
    if (m_name)
    {
        EventSystem_Memory_Free(m_name);
    }

    removeNode();

    EventSystem_Memory_Free(this);
    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT ReverbDef::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_REVERBDEF, sizeof(*this));

    if (m_name)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_name) + 1);
    }

    return FMOD_OK;
}

#endif

FMOD_RESULT ReverbDef::accept( EventDataVisitor* visitor )
{
    return visitor->visitReverbDef( this );
}

EventReverbI::EventReverbI()
{
    m_reverb = 0;
    m_userdata = 0;
}


FMOD_RESULT EventReverbI::init(Reverb *reverb)
{
    m_reverb = reverb;

    return FMOD_OK;
}


FMOD_RESULT EventReverbI::release()
{
    if (m_reverb)
    {
        m_reverb->release();
    }
    
    removeNode();

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}


FMOD_RESULT EventReverbI::setProperties(const FMOD_REVERB_PROPERTIES *props)
{
    if(m_reverb)
    {
        return m_reverb->setProperties(props);
    }
    else
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
}


FMOD_RESULT EventReverbI::getProperties(FMOD_REVERB_PROPERTIES *props)
{
    if(m_reverb)
    {
        return m_reverb->getProperties(props);
    }
    else
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
}


FMOD_RESULT EventReverbI::set3DAttributes(const FMOD_VECTOR *position, float mindistance, float maxdistance)
{
    if(m_reverb)
    {
        return m_reverb->set3DAttributes(position, mindistance, maxdistance);
    }
    else
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
}


FMOD_RESULT EventReverbI::get3DAttributes(FMOD_VECTOR *position, float *mindistance, float *maxdistance)
{
    if (m_reverb)
    {
        return m_reverb->get3DAttributes(position, mindistance, maxdistance);
    }
    else
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
}


FMOD_RESULT EventReverbI::setActive(bool active)
{ 
    if (m_reverb)
    {
        return m_reverb->setActive(active);
    }
    else
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
}


FMOD_RESULT EventReverbI::getActive(bool *active)
{ 
    if (m_reverb)
    {
        return m_reverb->getActive(active);
    }
    else
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
}


FMOD_RESULT EventReverbI::setUserData(void *userdata)
{
    m_userdata = userdata;
    
    return FMOD_OK;
}


FMOD_RESULT EventReverbI::getUserData(void **userdata)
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
FMOD_RESULT EventReverbI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
#endif
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventReverbI::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTREVERB, sizeof(*this));

    if (m_reverb)
    {
        ReverbI *reverbi = (ReverbI *)m_reverb;
        CHECK_RESULT(reverbi->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif


}
