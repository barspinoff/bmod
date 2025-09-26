/*
    fmod_eventenvelope.cpp - Event envelope classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTENVELOPE_H__
#include "fmod_eventenvelope.h"
#endif
#ifndef _FMOD_HPP
#include "fmod.hpp"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef _FMOD_DSPI_H
#include "fmod_dspi.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif

namespace FMOD
{

EventEnvelopePoint::EventEnvelopePoint()
{
    m_x     = 0.0f;
    m_y     = 0.0f;
    m_flags = EVENTENVELOPEPOINT_FLAGS_BEZIER;
}

FMOD_RESULT EventEnvelopePoint::accept( EventDataVisitor* visitor )
{
    return visitor->visitEventEnvelopePoint( this );
}


/*===================================================================*/


EventEnvelope::EventEnvelope()
{
    init((EventEnvelopeDef *)0);
}


FMOD_RESULT EventEnvelope::init(EventEnvelopeDef *that)
{
    m_def        = that;
    m_parent     = 0;
    m_dsp_unit   = 0;
    m_parameteri = 0;
    m_flags      = 0;

    return FMOD_OK;
}


FMOD_RESULT EventEnvelope::release(EventMemPool* pool)
{
    FMOD_RESULT result;

    if (m_def)
    {
        if (--m_def->m_refcnt == 0)
        {
            result = m_def->release(pool);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    if (!m_parent && m_dsp_unit)
    {
        m_dsp_unit->release();
    }
    m_dsp_unit = 0;

    return FMOD_OK;
}


FMOD_RESULT EventEnvelope::accept( EventDataVisitor* visitor )
{
    return visitor->visitEventEnvelope( this );
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventEnvelope::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (!m_parameteri)
    {
        return FMOD_ERR_INTERNAL;
    }
    if (!m_parameteri->m_eventi)
    {
        return FMOD_ERR_INTERNAL;
    }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (m_parameteri->m_eventi->get_mempool())
    {
        // This is an instance and will be pooled so don't count it
    }
    else
#endif
    {
        // This is a parent so count it all
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTENVELOPE, sizeof(*this));
    }

    if (m_def)
    {
        CHECK_RESULT(m_def->getMemoryUsed(tracker));
    }

    if (m_dsp_unit)
    {
        CHECK_RESULT(((DSPI *)m_dsp_unit)->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif


/*===================================================================*/


EventEnvelopeDef::EventEnvelopeDef()
{
    init((System *)0);
}


FMOD_RESULT EventEnvelopeDef::init(System *system)
{
    m_flags          = EVENTENVELOPEDEF_FLAGS_UPDATE;
    m_exflags        = 0;
    m_refcnt         = 0;
    m_dsp_name       = 0;
    m_dsp_paramindex = -1;
    m_parentindex    = -1;
    m_parentdef      = 0;
    m_parameterdef   = 0;
    m_points         = 0;
    m_pointcount     = 0;
    m_mappingmethod  = MAPPING_VANILLA;
    m_last_inval     = 0;
    m_last_outval    = 0;

    return FMOD_OK;
}


FMOD_RESULT EventEnvelopeDef::init(EventEnvelopeDef *that)
{
    m_flags   = that->m_flags;
    m_exflags = that->m_exflags;
    m_refcnt = 0;

    if (that->m_dsp_name)
    {
        m_dsp_name = EventSystem_strdup(that->m_dsp_name);
        if (!m_dsp_name)
        {
            return FMOD_ERR_MEMORY;
        }
    }
    else
    {
        m_dsp_name = 0;
    }

    m_dsp_paramindex = that->m_dsp_paramindex;
    m_parentindex    = that->m_parentindex;
    m_parentdef      = 0;
    m_parameterdef   = that->m_parameterdef;        /* This is used to get an instance later. */
    m_points         = 0;
    m_pointcount     = 0;
    m_mappingmethod  = that->m_mappingmethod;
    m_last_inval     = 0;
    m_last_outval    = 0;

    m_flags &= ~EVENTENVELOPEDEF_FLAGS_CACHEVALID;  /* Because envelope shape may be different */

    return FMOD_OK;
}


FMOD_RESULT EventEnvelopeDef::release(EventMemPool *pool)
{
    if (m_dsp_name)
    {
        EventMemPool_free(pool, m_dsp_name);
    }

    m_pointcount = 0;
    releasePointMemory();

//    EventSystem_Memory_Free(this);

    return FMOD_OK;
}


void EventEnvelopeDef::releasePointMemory()
{
    if(m_points && !(m_exflags & EVENTENVELOPEDEF_EXFLAGS_USINGPROJECTPOOL))
    {
        EventSystem_Memory_Free(m_points);

        m_points = 0;
    }
}


FMOD_RESULT EventEnvelopeDef::getValue(float inval, float *outval)
{
    EventEnvelopePoint *lastpoint = 0;

    if ((m_flags & EVENTENVELOPEDEF_FLAGS_CACHEVALID) && inval == m_last_inval)
    {
        *outval = m_last_outval;
        return FMOD_OK;
    }

    if (m_pointcount == 1)
    {
        *outval = m_points[0]->m_y;
        return FMOD_OK;
    }

    for (int i = 0; i < m_pointcount; ++i)
    {
        EventEnvelopePoint *point = m_points[i];

        if ((point->m_x > inval) && lastpoint)
        {
            if (point->m_flags & EVENTENVELOPEPOINT_FLAGS_BEZIER)
            {
                FMOD_POINT bez[4];
                bez[0].x = lastpoint->m_x;   bez[0].y = lastpoint->m_y;
                bez[3].x = point->m_x;       bez[3].y = point->m_y;
                float midx = lastpoint->m_x + ((point->m_x - lastpoint->m_x) * 0.5f);
                bez[1].x = midx;             bez[1].y = lastpoint->m_y;
                bez[2].x = midx;             bez[2].y = point->m_y;

                FMOD_POINT p;
                FMOD_Bezier(&p, bez, (inval - lastpoint->m_x) / (point->m_x - lastpoint->m_x));

                *outval = p.y;
            }
            else if (point->m_flags & EVENTENVELOPEPOINT_FLAGS_LINEAR)
            {
                float x = (inval - lastpoint->m_x) / (point->m_x - lastpoint->m_x);
                float y = lastpoint->m_y + (x * (point->m_y - lastpoint->m_y));
                *outval = y;
            }
            else if (point->m_flags & EVENTENVELOPEPOINT_FLAGS_POW2STANDARD)
            {
                float x = (inval - lastpoint->m_x) / (point->m_x - lastpoint->m_x);

                float ymin, yrange;
                if(point->m_y > lastpoint->m_y)
                {
                    ymin = lastpoint->m_y;
                    yrange = point->m_y - lastpoint->m_y;
                }
                else
                {
                    ymin = point->m_y;
                    yrange = lastpoint->m_y - point->m_y;
                    x = 1.0f - x;
                }
                float scalefactor = 1024.0f;
                float c = FMOD_LOG(1.0f + scalefactor) / FMOD_LOG(2.0f);
                float d = -1.0f;
                float y = ymin + FMOD::envelopePowerLaw(2.0f, c,d, x) * yrange / scalefactor;  

                *outval = y;
            }
            else if (point->m_flags & EVENTENVELOPEPOINT_FLAGS_FLATMIDDLE)
            {
                float x = (inval - lastpoint->m_x) / (point->m_x - lastpoint->m_x);

                float ymin, yrange;
                if(point->m_y > lastpoint->m_y)
                {
                    ymin = lastpoint->m_y;
                    yrange = point->m_y - lastpoint->m_y;
                    x = 1.0f - x;
                }
                else
                {
                    ymin = point->m_y;
                    yrange = lastpoint->m_y - point->m_y;
                }
                float xt = x - 0.5f;
                float y = ymin + yrange * (0.5f - 4.0f*(xt*xt*xt));  

                *outval = y;
            }
            else
            {
                *outval = 0.0f;
            }

            m_last_inval = inval;
            m_last_outval = *outval;
            m_flags |= EVENTENVELOPEDEF_FLAGS_CACHEVALID;

            return FMOD_OK;
        }
        else
        {
            lastpoint = point;
        }
    }

    /*
        Past the end of the last point
    */
    *outval = lastpoint ? lastpoint->m_y : 0.0f;

    m_last_inval = inval;
    m_last_outval = *outval;
    m_flags |= EVENTENVELOPEDEF_FLAGS_CACHEVALID;

    return FMOD_OK;
}


FMOD_RESULT EventEnvelopeDef::accept( EventDataVisitor* visitor )
{
    return visitor->visitEventEnvelopeDef( this );
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventEnvelopeDef::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTENVELOPEDEF, sizeof(*this));

    if (m_dsp_name)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_dsp_name) + 1);
    }

    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTENVELOPEDEF, sizeof(*m_points) * m_pointcount);

    // FIXME is this correct?
    if(!(m_flags & EVENTENVELOPEDEF_EXFLAGS_USINGSHAREDPOINTS))
    {
        for (int i = 0; i < m_pointcount; ++i)
        {
            EventEnvelopePoint *eventenvelopepoint = m_points[i];
            CHECK_RESULT(eventenvelopepoint->getMemoryUsed(tracker));
        }
    }

    return FMOD_OK;
}

#endif


}
