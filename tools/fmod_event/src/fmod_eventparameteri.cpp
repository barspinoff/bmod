/*
    fmod_eventparameteri.cpp - Implementation of data-driven event classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2006.
*/

#ifndef __FMOD_EVENTPARAMETERI_H__
#include "fmod_eventparameteri.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTENVELOPE_H__
#include "fmod_eventenvelope.h"
#endif
#ifndef __FMOD_EVENTIMPL_COMPLEX_H__
#include "fmod_eventimpl_complex.h"
#endif
#ifndef _FMOD_3D_H
#include "fmod_3d.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif

#include <string.h>

namespace FMOD
{


EventParameterI::EventParameterI()
{
    init(0);
}


FMOD_RESULT EventParameterI::init(EventParameterDef *that)
{
    m_def        = that;
    m_value      = 0.0f;
    m_oldvalue   = 0.0f;
    m_eventi     = 0;
    m_envelope   = 0;
    m_keyoff     = 0;
    m_flags      = 0;
    m_rangemin   = m_def ? m_def->m_rangemin_original : 0.0f;
    m_rangemax   = m_def ? m_def->m_rangemax_original : 0.0f;
    m_seektarget = 0.0f;
    m_userdata   = 0;

    if (that)
    {
        if (that->m_numenvelopes)
        {
            m_envelope = (EventEnvelope **)EventSystem_Memory_Calloc(that->m_numenvelopes * sizeof(EventEnvelope *));
            if (!m_envelope)
            {
                return FMOD_ERR_MEMORY;
            }
        }
        else
        {
            m_envelope = 0;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventParameterI::release(EventMemPool* pool)
{
    FMOD_RESULT result;

    if (m_def)
    {
        if (--m_def->m_refcnt == 0)
        {
            EventGroupI* group = m_eventi ? m_eventi->get_eventgroupi() : 0;
            EventProjectI* project = group ? group->m_project : 0;
            StringRepository* repository = project ? &project->stringRepository() : 0;

            result = m_def->release(pool, repository);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    if (m_envelope)
    {
        EventSystem_Memory_Free(m_envelope);
    }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (!m_eventi || !m_eventi->get_mempool())
    {
#endif
        EventMemPool_free(pool, this);
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    }
#endif

    return FMOD_OK;
}


FMOD_RESULT EventParameterI::update(unsigned int delta)
{
    FMOD_RESULT result;
    unsigned int auto_type = m_def->m_flags & EVENTPARAMETERDEF_FLAGS_AUTO_MASK;

    if (m_def->m_flags & EVENTPARAMETERDEF_FLAGS_AUTOMATIONDISABLED)
    {
        auto_type &= ~EVENTPARAMETERDEF_FLAGS_AUTO_MASK;
    }

    m_oldvalue = m_value;
    m_flags &= ~EVENTPARAMETER_FLAGS_JUSTLOOPED;

    if (m_eventi->isReallyPaused())
    {
        return FMOD_OK;
    }

    if (auto_type == EVENTPARAMETERDEF_FLAGS_DISTANCE)
    {
        if (g_eventsystemi->m_flags & EVENTSYSTEM_FLAGS_UPDATE_DISTANCEPARAM || m_eventi->get_flags() & EVENT_FLAGS_UPDATE_DISTANCEPARAM)
        {
            FMOD_VECTOR listenerpos;

            m_eventi->set_flags(m_eventi->get_flags() & ~EVENT_FLAGS_UPDATE_DISTANCEPARAM);

            result = g_eventsystemi->get3DListenerAttributes(0, &listenerpos, 0, 0, 0);
            if(result != FMOD_OK) 
            {
                return result;
            }

            if (m_eventi->get_mode() & FMOD_3D_HEADRELATIVE)
            {
                const FMOD_VECTOR *p = m_eventi->get_pos();
                m_value = FMOD_Vector_GetLengthFast(p);
            }
            else
            {
                FMOD_VECTOR diff;
                int numlisteners;
            
                result = g_eventsystemi->get3DNumListeners(&numlisteners);
                if(result != FMOD_OK) 
                {
                    return result;
                }

                const FMOD_VECTOR *p = m_eventi->get_pos();
                FMOD_Vector_Subtract(&listenerpos, p, &diff);
                m_value = FMOD_Vector_GetLengthFast(&diff);

                /* Find the closest listener */
                for (int i = 1; i < numlisteners; i++)
                {
                    float temp;

                    result = g_eventsystemi->get3DListenerAttributes(i, &listenerpos, 0, 0, 0);
                    if(result != FMOD_OK) 
                    {
                        return result;
                    }

                    const FMOD_VECTOR *p = m_eventi->get_pos();
                    FMOD_Vector_Subtract(&listenerpos, p, &diff);
            
                    temp = FMOD_Vector_GetLengthFast(&diff);
                    if (temp < m_value)
                    {
                        m_value = temp;
                    }
                }
            }

            result = setValueInternal(m_value);
            if(result != FMOD_OK) 
            {
                return result;
            }
        }
    }
    else if (auto_type == EVENTPARAMETERDEF_FLAGS_LISTENER_ANGLE)
    {
        FMOD_VECTOR currdiff;
        FMOD_VECTOR front, right;
        float       distance;
        float       x, z;
        int         numlisteners;

        result = g_eventsystemi->get3DNumListeners(&numlisteners);
        if(result != FMOD_OK) 
        {
            return result;
        }

        /*
            Angle to emitter from listener this frame 
        */
        if (m_eventi->get_mode() & FMOD_3D_HEADRELATIVE)
        {
            FMOD_Vector_Set(&front, 0.0f, 0.0f, 1.0f);
            FMOD_Vector_Set(&right, 1.0f, 0.0f, 0.0f);

            FMOD_memcpy(&currdiff, m_eventi->get_pos(), sizeof(FMOD_VECTOR));
            distance = FMOD_Vector_GetLength(&currdiff);
        }
        else
        {
            FMOD_VECTOR listenerpos;
            FMOD_VECTOR up;

            result = g_eventsystemi->get3DListenerAttributes(0, &listenerpos, 0, &front, &up);
            if(result != FMOD_OK) 
            {
                return result;
            }

            const FMOD_VECTOR *p = m_eventi->get_pos();
            FMOD_Vector_Subtract(p, &listenerpos, &currdiff);
            distance = FMOD_Vector_GetLength(&currdiff);

            /* Find the closest listener's attributes */
            for(int i = 1; i < numlisteners; ++i)
            {
                float dist;
                FMOD_VECTOR diff, f, u;
                
                result = g_eventsystemi->get3DListenerAttributes(0, &listenerpos, 0, &f, &u);
                if(result != FMOD_OK) 
                {
                    return result;
                }

                const FMOD_VECTOR *p = m_eventi->get_pos();
                FMOD_Vector_Subtract(p, &listenerpos, &diff);

                dist = FMOD_Vector_GetLength(&diff);
                if(dist < distance)
                {
                    currdiff = diff;
                    front = f;
                    up = u;
                    distance = dist;
                }
            }

            FMOD_Vector_CrossProduct(&front, &up, &right);
        }

        if (g_eventsystemi->m_system_initflags & FMOD_INIT_3D_RIGHTHANDED)
        {
            front.z = -front.z;
            currdiff.z = -currdiff.z;
        }

        /*
            Normalize difference vector
        */
        if (distance <= 0)
        {
            FMOD_Vector_Set(&currdiff, 0, 0, 0);
        }
        else
        {
            FMOD_Vector_Scale(&currdiff, 1.0f / distance, &currdiff);
        }

        /*
            Direction of the event
        */
        if(g_eventsystemi->m_initflags & FMOD_EVENT_INIT_ELEVATION_AFFECTS_LISTENER_ANGLE)
        {
            m_value = FMOD_Vector_DotProduct(&currdiff, &front);
            m_value = FMOD_MAX(m_value, -1.0f);
            m_value = FMOD_MIN(m_value, 1.0f);
            m_value = (FMOD_ACOS(m_value) * 180.0f) / FMOD_PI;
        }
        else
        {
            x = FMOD_Vector_DotProduct(&currdiff, &right);
            z = FMOD_Vector_DotProduct(&currdiff, &front);
            m_value = (float)FMOD_Cart2Angle((int)(x * 256), (int)(z * 256));

            /*
                Remap from [0, 360) to [-180, 180)
            */
            if (m_value >= 180)
            {
                m_value -= 360;
            }
        }

        result = setValueInternal(m_value);
        if(result != FMOD_OK) 
        {
            return result;
        }
    }
    else if (auto_type == EVENTPARAMETERDEF_FLAGS_EVENT_ANGLE)
    {
        FMOD_VECTOR currdiff;
        float       distance;
        int         numlisteners;

        /* Check if we actually have an orientation */
        const FMOD_VECTOR *p = m_eventi->get_orientation();
        distance = FMOD_Vector_DotProduct(p, p);
        if(distance == 0.0f)
        {
            result = setValueInternal(0.0f);
            return result;
        }

        result = g_eventsystemi->get3DNumListeners(&numlisteners);
        if(result != FMOD_OK) 
        {
            return result;
        }

        /*
            Angle to emitter from listener this frame 
        */
        if (m_eventi->get_mode() & FMOD_3D_HEADRELATIVE)
        {
            const FMOD_VECTOR *p = m_eventi->get_pos();
            FMOD_Vector_Scale(p, -1, &currdiff);
            distance = FMOD_Vector_GetLength(&currdiff);
        }
        else
        {
            FMOD_VECTOR listenerpos;

            result = g_eventsystemi->get3DListenerAttributes(0, &listenerpos, 0, 0, 0);
            if(result != FMOD_OK) 
            {
                return result;
            }

            const FMOD_VECTOR *p = m_eventi->get_pos();
            FMOD_Vector_Subtract(&listenerpos, p, &currdiff);
            distance = FMOD_Vector_GetLength(&currdiff);

            /* Find the closest listener's attributes */
            for(int i = 1; i < numlisteners; ++i)
            {
                float dist;
                FMOD_VECTOR diff;
                
                result = g_eventsystemi->get3DListenerAttributes(0, &listenerpos, 0, 0, 0);
                if(result != FMOD_OK) 
                {
                    return result;
                }

                const FMOD_VECTOR *p = m_eventi->get_pos();
                FMOD_Vector_Subtract(&listenerpos, p, &diff);
                dist = FMOD_Vector_GetLength(&diff);

                if(dist < distance)
                {
                    currdiff = diff;
                    distance = dist;
                }
            }
        }

        if (g_eventsystemi->m_system_initflags & FMOD_INIT_3D_RIGHTHANDED)
        {
            currdiff.z = -currdiff.z;
        }

        /*
            Normalize difference vector
        */
        if (distance <= 0)
        {
            FMOD_Vector_Set(&currdiff, 0, 0, 0);
        }
        else
        {
            FMOD_Vector_Scale(&currdiff, 1.0f / distance, &currdiff);
        }

        /*
            Direction of the event
        */
        {
            const FMOD_VECTOR *p = m_eventi->get_orientation();
            m_value = FMOD_Vector_DotProduct(&currdiff, p);
        }
        m_value = FMOD_MAX(m_value, -1.0f);
        m_value = FMOD_MIN(m_value, 1.0f);
        m_value = FMOD_ACOS(m_value);

        /*
            Remap from [0, pi] to [0, 180]
        */
        m_value *= (180.0f / FMOD_PI);
        m_value = FMOD_MAX(m_value, 0.0f);
        m_value = FMOD_MIN(m_value, 180.0f);

        result = setValueInternal(m_value);
        if(result != FMOD_OK) 
        {
            return result;
        }
    }
    else
    {
        if (m_flags & EVENTPARAMETER_FLAGS_SEEKING)  // Seek overrides normal velocity 
        {
            float abs_parameter_change = (m_def->m_seekspeed * ((float)delta / 1000.0f));

            if (m_seektarget > m_value)             // Seek forwards at seek speed
            {
                m_value += abs_parameter_change;
                if(m_value > m_seektarget)
                    m_value = m_seektarget;
            }
            else                                    // Seek backwards at seek speed
            {
                m_value -= abs_parameter_change;
                if(m_value < m_seektarget)
                    m_value = m_seektarget;
            }

            if (m_value == m_seektarget)            // Stop seeking if we've reached seek target
            {
                m_flags &= ~EVENTPARAMETER_FLAGS_SEEKING;
            }
        }
        else if (m_def->m_velocity != 0.0f)
        {
            bool stop_event = false;

            m_value += (m_def->m_velocity * ((float)delta / 1000.0f));

            if (m_value > kEVENTPARAMETER_MAX)
            {
                if (m_def->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_ON)
                {
                    m_value -= (kEVENTPARAMETER_MAX - kEVENTPARAMETER_MIN);
                    m_flags |= EVENTPARAMETER_FLAGS_JUSTLOOPED;
                }
                else if (m_def->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_OFF)
                {
                    m_value = kEVENTPARAMETER_MAX;
                }
                else if (m_def->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_OFF_TERMINATE)
                {
                    m_value = kEVENTPARAMETER_MAX;
                    stop_event = true;
                }
            }
            else if (m_value < kEVENTPARAMETER_MIN)
            {
                if (m_def->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_ON)
                {
                    m_value += (kEVENTPARAMETER_MAX - kEVENTPARAMETER_MIN);
                    m_flags |= EVENTPARAMETER_FLAGS_JUSTLOOPED;
                }
                else if (m_def->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_OFF)
                {
                    m_value = kEVENTPARAMETER_MIN;
                }
                else if (m_def->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_OFF_TERMINATE)
                {
                    stop_event = true;
                }
            }

            /*
                Sustain points.
            */
            bool found_sustain = false;

            if (m_def->m_sustainpoint)
            {
                result = checkSustainPoints(&found_sustain);
                if(result != FMOD_OK) 
                {
                    return result;
                }
            }

            if(stop_event && !found_sustain)
            {
                m_eventi->set_flags(m_eventi->get_flags() | EVENT_FLAGS_PARAMSTOP_PENDING);
            }
        }
    }

    if (m_value != m_oldvalue)
    {
        flagEnvelopesForUpdate();
    }

    return FMOD_OK;
}

FMOD_RESULT EventParameterI::setValueInternal(float value)
{
    float oldvalue = m_value;

    m_value = (value - m_rangemin) / (m_rangemax - m_rangemin);

    m_value = FMOD_MIN(m_value, 1.0f);
    m_value = FMOD_MAX(m_value, 0.0f);

    if (m_value != oldvalue)
    {
        m_flags |= EVENTPARAMETER_FLAGS_UPDATED;
    }

    return FMOD_OK;
}


FMOD_RESULT EventParameterI::checkSustainPoints(bool *found)
{
    FMOD_RESULT result;

    if(m_flags & EVENTPARAMETER_FLAGS_JUSTLOOPED)
    {
        bool tmp_found;

        if (m_def->m_velocity >= 0)
        {
            result = checkSustainPoints(m_oldvalue, kEVENTPARAMETER_MAX, &tmp_found);
            if(result != FMOD_OK) 
            {
                return result;
            }

            /* if we hit a sustain point before looping, reset the loop flag
             */
            if(tmp_found)
            {
                m_flags &= ~EVENTPARAMETER_FLAGS_JUSTLOOPED;
            }
            else
            {
                result = checkSustainPoints(kEVENTPARAMETER_MIN, m_value, &tmp_found);
                if(result != FMOD_OK) 
                {
                    return result;
                }
            }
        }
        else
        {
            result = checkSustainPoints(m_oldvalue, kEVENTPARAMETER_MIN, &tmp_found);
            if(result != FMOD_OK) 
            {
                return result;
            }

            /* if we hit a sustain point before looping, reset the loop flag
             */
            if(tmp_found)
            {
                m_flags &= ~EVENTPARAMETER_FLAGS_JUSTLOOPED;
            }
            else
            {
                result = checkSustainPoints(kEVENTPARAMETER_MAX, m_value, &tmp_found);
                if(result != FMOD_OK) 
                {
                    return result;
                }
            }
        }

        if(found)
        {
            *found = tmp_found;
        }
    }
    else
    {
        // avoid decrementing m_keyoff if no time has elapsed
        if(m_value == m_oldvalue)
        {
            if(found)
            {
                *found = false;
            }
            return FMOD_OK;
        }

        result = checkSustainPoints(m_oldvalue, m_value, found);
        if(result != FMOD_OK) 
        {
            return result;
        }
    }

    return FMOD_OK;
}

FMOD_RESULT EventParameterI::checkSustainPoints(float start, float end, bool *found)
{
    if(found)
    {
        *found = false;
    }

    int index = findSustainPoint(start, end, &m_keyoff);

    if(index >= 0)
    {
        m_value = m_def->m_sustainpoint[index];
        if(found)
        {
            *found = true;
        }
    }

    return FMOD_OK;
}


bool EventParameterI::valueOnInterval(float value, float x, float width)
{
	float max = x + width;

    /* special case: for value == kEVENTPARAMETER_MAX, we want to include
     * max in the interval to check (since no intervals should exist beyond
     * kEVENTPARAMETER_MAX)
     */
    if(value == kEVENTPARAMETER_MAX)
    {
        /* check if value lies within the interval [x, max] (include max)
         */
        return (value >= x) && (value <= max+FMOD_SMALLVAL);
    }
    else
    {
        /* check if value lies within the interval [x, max) (exclude max)
         */
        return (value >= x) && (value < max);
    }
}


FMOD_RESULT EventParameterI::onInterval(float x, float width, bool *on)
{
    if(!on || (width < 0))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *on = valueOnInterval(m_value, x, width);

    return FMOD_OK;
}


FMOD_RESULT EventParameterI::passedInterval(float x, float width, bool *passed)
{
    if(!passed || (width < 0))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *passed = false;

    float min, max;
    if(m_oldvalue < m_value)
    {
        min = m_oldvalue;
        max = m_value;
    }
    else
    {
        min = m_value;
        max = m_oldvalue;
    }

    if(m_flags & EVENTPARAMETER_FLAGS_JUSTLOOPED)
    {
        /* check if the interval [x, x + width) intersects one of the 
         * intervals [-infinity, min] or [max, infinity]
         */
        if((x <= min) || (x + width > max))
        {
            *passed = true;
        }
    }
    else
    {
        /* check if the interval [x, x + width) intersects the interval
         * [min, max]
         */
        if((x + width > min) && (x <= max))
        {
            *passed = true;
        }
    }

    return FMOD_OK;
}


int EventParameterI::findSustainPoint(float start, float end, int *keyoff) const
{
    /* scan up or down? */
    if (start < end)
    {
        for (int i = 0; i < m_def->m_numsustainpoints; ++i)
        {
            if (m_def->m_sustainpoint[i] >= start &&
                m_def->m_sustainpoint[i] <= end)
            {
                if (!*keyoff)
                {
                    return i;
                }
                else
                {
                    (*keyoff)--;
                }
            }
        }
    }
    else
    {
        for (int i = m_def->m_numsustainpoints - 1; i >= 0; --i)
        {
            if (m_def->m_sustainpoint[i] <= start &&
                m_def->m_sustainpoint[i] >= end)
            {
                if (!*keyoff)
                {
                    return i;
                }
                else
                {
                    (*keyoff)--;
                }
            }
        }
    }

    // no sustain point found
    return -1;
}


void EventParameterI::predictMovement(float *range_start, float *range_end,
                                      float *final_value) const
{
    // assume a zero-velocity parameter that isn't seeking
    *range_start = m_value;
    *range_end = m_value;
    *final_value = m_value;

    float seek_end = m_value;

    if(m_flags & EVENTPARAMETER_FLAGS_SEEKING)
    {
        // Seek overrides normal velocity, and ignores sustain points
        *final_value = seek_end = m_seektarget;

        // expand range to include seek target
        *range_start = FMOD_MIN(*range_start, m_seektarget);
        *range_end = FMOD_MAX(*range_end, m_seektarget);
    }

    if(m_def->m_velocity != 0)
    {
        int keyoff = 0;

        if(m_eventi->get_flags() & EVENT_FLAGS_PLAYING)
        {
            // event has started, so keyoff won't be reset
            keyoff = m_keyoff;
        }

        if(m_def->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_ON)
        {
            float target, wrap_value;
            if(m_def->m_velocity > 0)
            {
                target = kEVENTPARAMETER_MAX;
                wrap_value = kEVENTPARAMETER_MIN;
            }
            else
            {
                target = kEVENTPARAMETER_MIN;
                wrap_value = kEVENTPARAMETER_MAX;
            }

            bool will_loop = false;
            int index = findSustainPoint(seek_end, target, &keyoff);

            if(index < 0)
            {
                // expand range to include target
                *range_start = FMOD_MIN(*range_start, target);
                *range_end = FMOD_MAX(*range_end, target);

                will_loop = true;
                // check the other half of the loop
                index = findSustainPoint(wrap_value, seek_end, &keyoff);
            }

            if(index >= 0)
            {
                *final_value = m_def->m_sustainpoint[index];

                if(will_loop)
                {
                    // set range end < range start to indicate partial loop
                    if(*final_value < *range_start)
                    {
                        *range_end = *final_value;
                    }
                    else if(*final_value > *range_end)
                    {
                        *range_start = *final_value;
                    }
                    else
                    {
                        // final value falls within range (complete loop)
                        *range_start = kEVENTPARAMETER_MIN;
                        *range_end = kEVENTPARAMETER_MAX;
                    }
                }
                else
                {
                    // expand range to include final value
                    *range_start = FMOD_MIN(*range_start, *final_value);
                    *range_end = FMOD_MAX(*range_end, *final_value);
                }
            }
            else
            {
                // loops forever
                *final_value = -1;
                *range_start = kEVENTPARAMETER_MIN;
                *range_end = kEVENTPARAMETER_MAX;
            }
        }
        else
        {
            float target;
            
            if(m_def->m_velocity > 0)
            {
                target = kEVENTPARAMETER_MAX;
            }
            else
            {
                target = kEVENTPARAMETER_MIN;
            }

            int index = findSustainPoint(seek_end, target, &keyoff);

            if(index >= 0)
            {
                *final_value = m_def->m_sustainpoint[index];
            }
            else
            {
                *final_value = target;
            }

            // expand range to include final value
            *range_start = FMOD_MIN(*range_start, *final_value);
            *range_end = FMOD_MAX(*range_end, *final_value);
        }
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
FMOD_RESULT EventParameterI::getInfo(int *index, char **name)
{
    if (index)
    {
        *index = ((EventImplComplex *)(m_eventi->get_impl()))->get_parameterhead()->getNodeIndex(this);
    }

    if (name)
    {
        *name = m_def->m_name;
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
FMOD_RESULT EventParameterI::setValue(float value)
{
    if (m_def->m_flags & EVENTPARAMETERDEF_FLAGS_AUTO_MASK && !(m_def->m_flags & EVENTPARAMETERDEF_FLAGS_AUTOMATIONDISABLED))
    {
        return FMOD_OK;
    }

    float v = 0.0f;

    if(m_rangemax != m_rangemin)
    {
        v = (value - m_rangemin) / (m_rangemax - m_rangemin);
    }

    if (v > 1.0f)
    {
        v = 1.0f;
    }
    else if (v < 0.0f)
    {
        v = 0.0f;
    }

    /*
        Set the value directly or with a seek, depending on current state
    */
    if (m_value != v)
    {
        if ((m_def->m_seekspeed == 0.0f) || !(m_eventi && (m_eventi->get_flags() & EVENT_FLAGS_PLAYING)) 
#ifndef __FMOD_EVENT_TOOL
            || (m_eventi && !m_eventi->get_original()) 
#endif
            ) 
        {
            m_value = v;        // Direct
            m_oldvalue = m_value;
        }
        else    
        {
            m_seektarget = v;   // Seek
            m_flags |= EVENTPARAMETER_FLAGS_SEEKING;
        }

        flagEnvelopesForUpdate();

        /*
            Update it if it's an instance
        */
        if (m_eventi && m_eventi->get_original())
        {
            FMOD_RESULT result;

            /*
                If sounds are started in m_eventi->update, update its parameters.
                NOTE: FORCED CAST TO EventImplComplex.  If it has a parameter it must be complex event.
            */            
            LinkedListNode *paramhead = ((EventImplComplex *)m_eventi->get_impl())->get_parameterhead();

            for (LinkedListNode *node = paramhead->getNext(); node != paramhead; node = node->getNext())
            {
                EventParameterI *parameter = (EventParameterI *)node;

		        if (parameter->m_def->m_flags & EVENTPARAMETERDEF_FLAGS_AUTO_MASK)
                {
                    FMOD_RESULT result = parameter->update(0);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }
                }
            }

            result = m_eventi->update();
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    if (m_eventi)
    {
        if (!(m_eventi->get_flags() & EVENT_FLAGS_PLAYING) && m_eventi->get_original())
        {
            m_flags |= EVENTPARAMETER_FLAGS_DONTRESET;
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
FMOD_RESULT EventParameterI::getValue(float *value)
{
#ifndef __FMOD_EVENT_TOOL
    if (!m_eventi->get_original())
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
#endif

    if (!value)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *value = m_rangemin + (m_value * (m_rangemax - m_rangemin));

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
FMOD_RESULT EventParameterI::setVelocity(float velocity)
{
#ifndef __FMOD_EVENT_TOOL
    if (!m_eventi->get_original())
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
#endif

    if (m_def->m_velocity != velocity)
    {
        m_def->m_velocity = velocity;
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
FMOD_RESULT EventParameterI::getVelocity(float *velocity)
{
    if (!velocity)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *velocity = m_def->m_velocity;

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
FMOD_RESULT EventParameterI::setSeekSpeed(float seekspeed)
{
#ifndef __FMOD_EVENT_TOOL
    if (!m_eventi->get_original())
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
#endif

    if (m_def->m_seekspeed != seekspeed)
    {
        m_def->m_seekspeed = seekspeed;

        if (m_eventi)
        {
            return m_eventi->update();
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
FMOD_RESULT EventParameterI::getSeekSpeed(float *seekspeed)
{
    if (!seekspeed)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *seekspeed = m_def->m_seekspeed;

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
FMOD_RESULT EventParameterI::setUserData(void *userdata)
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
FMOD_RESULT EventParameterI::getUserData(void **userdata)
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
FMOD_RESULT EventParameterI::keyOff()
{
#ifndef __FMOD_EVENT_TOOL
    if (!m_eventi->get_original())
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
#endif

    m_keyoff++;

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
FMOD_RESULT EventParameterI::disableAutomation(bool disable)
{
#ifndef __FMOD_EVENT_TOOL
    if (!m_eventi->get_original())
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
#endif

    if (disable)
    {
        m_def->m_flags |= EVENTPARAMETERDEF_FLAGS_AUTOMATIONDISABLED;
    }
    else
    {
        m_def->m_flags &= ~EVENTPARAMETERDEF_FLAGS_AUTOMATIONDISABLED;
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
FMOD_RESULT EventParameterI::getRange(float *rangemin, float *rangemax)
{
    if (rangemin)
    {
        *rangemin = m_rangemin;
    }
    if (rangemax)
    {
        *rangemax = m_rangemax;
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
FMOD_RESULT EventParameterI::flagEnvelopesForUpdate()
{
    for (int i=0; i < m_def->m_numenvelopes; i++)
    {
        if (m_envelope && m_envelope[i])
        {
            m_envelope[i]->m_flags |= EVENTENVELOPE_FLAGS_UPDATE;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventParameterI::reset()
{
    m_userdata = 0;

    if(g_eventsystemi->m_initflags & FMOD_EVENT_INIT_RESETPARAMSTOMINIMUM)
    {
        /*
            Reset range min/max in case they were changed by a call to setPropertyByIndex w/distance param
        */
        m_rangemin = m_def->m_rangemin_original;
        m_rangemax = m_def->m_rangemax_original;

        // reset parameter value
        m_value = 0;
        m_oldvalue = 0;
    }
    else
    {
        EventImpl *impl_original = m_eventi->get_original()->get_impl();
        EventParameterI *param_original;
        CHECK_RESULT(impl_original->getParameterWithDef(m_def, &param_original));

        m_rangemin = param_original->m_rangemin;
        m_rangemax = param_original->m_rangemax;

        // reset parameter value
        m_value = param_original->m_value;
        m_oldvalue = param_original->m_oldvalue;
    }

    // turn seeking off
    m_seektarget = 0;
    m_flags &= ~EVENTPARAMETER_FLAGS_SEEKING;

    return FMOD_OK;
}


FMOD_RESULT EventParameterI::accept( EventDataVisitor* visitor )
{
    return visitor->visitEventParameterI( this );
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
FMOD_RESULT EventParameterI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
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

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventParameterI::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (!m_eventi)
    {
        return FMOD_ERR_INTERNAL;
    }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (m_eventi->get_mempool())
    {
        // This is an instance and will be pooled so don't count it
    }
    else
#endif
    {
        // This is a parent so count it all
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTPARAMETER, sizeof(*this));
    }

    if (m_def)
    {
        CHECK_RESULT(m_def->getMemoryUsed(tracker));
    }

    if (m_envelope)
    {
        if (!m_def)
        {
            return FMOD_ERR_INTERNAL;
        }

        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTPARAMETER, m_def->m_numenvelopes * sizeof(EventEnvelope *));
    }

    return FMOD_OK;
}

#endif


/*===================================================================*/


EventParameterDef::EventParameterDef()
{
    init(0);
}


FMOD_RESULT EventParameterDef::init(EventParameterDef *that)
{
    if (that)
    {
        m_refcnt           = 0;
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
        m_velocity          = that->m_velocity;
        m_seekspeed         = that->m_seekspeed;
        m_rangemin_original = that->m_rangemin_original;
        m_rangemax_original = that->m_rangemax_original;
        m_flags             = that->m_flags;
        m_numenvelopes      = that->m_numenvelopes;
        m_sustainpoint      = that->m_sustainpoint;
        m_numsustainpoints  = that->m_numsustainpoints;
        if (m_numsustainpoints)
        {
            m_sustainpoint = (float *)EventSystem_Memory_Alloc(sizeof(float) * m_numsustainpoints);
            if (!m_sustainpoint)
            {
                return FMOD_ERR_MEMORY;
            }
            FMOD_memcpy(m_sustainpoint, that->m_sustainpoint, sizeof(float) * m_numsustainpoints);
        }
        else
        {
            m_sustainpoint = 0;
        }
    }
    else
    {
        m_refcnt            = 0;
        m_name              = 0;
        m_velocity          = 0.0f;
        m_seekspeed         = 0.0f;
        m_rangemin_original = 0.0f;
        m_rangemax_original = 0.0f;
        m_flags             = 0;
        m_numenvelopes      = 0;
        m_numsustainpoints  = 0;
        m_sustainpoint      = 0;
    }

    return FMOD_OK;
}


FMOD_RESULT EventParameterDef::release(EventMemPool* pool, StringRepository* repository)
{
    if (m_sustainpoint)
    {
        EventSystem_Memory_Free(m_sustainpoint);
    }
    if (m_name)
    {
        if(repository)
        {
            repository->free(pool, m_name);
        }
        else
        {
            EventMemPool_free(pool, m_name);
        }
    }

    EventMemPool_free(pool, this);

    return FMOD_OK;
}

FMOD_RESULT EventParameterDef::accept( EventDataVisitor* visitor )
{
    return visitor->visitEventParameterDef( this );
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventParameterDef::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTPARAMETER, sizeof(*this));

    if (m_name)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_name) + 1);
    }

    if (m_sustainpoint)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTPARAMETER, m_numsustainpoints * sizeof(float));
    }

    return FMOD_OK;
}

#endif


/*===================================================================*/


FMOD_RESULT EventParameter::getInfo(int *index, char **name)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->getInfo(index, name);
    }
}


FMOD_RESULT EventParameter::getRange(float *rangemin, float *rangemax)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->getRange(rangemin, rangemax);
    }
}


FMOD_RESULT EventParameter::setValue(float value)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->setValue(value);
    }
}


FMOD_RESULT EventParameter::getValue(float *value)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->getValue(value);
    }
}


FMOD_RESULT EventParameter::setVelocity(float velocity)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->setVelocity(velocity);
    }
}


FMOD_RESULT EventParameter::getVelocity(float *velocity)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->getVelocity(velocity);
    }
}

FMOD_RESULT EventParameter::setSeekSpeed(float seekspeed)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->setSeekSpeed(seekspeed);
    }
}


FMOD_RESULT EventParameter::getSeekSpeed(float *seekspeed)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->getSeekSpeed(seekspeed);
    }
}


FMOD_RESULT EventParameter::setUserData(void *userdata)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->setUserData(userdata);
    }
}


FMOD_RESULT EventParameter::getUserData(void **userdata)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->getUserData(userdata);
    }
}


FMOD_RESULT EventParameter::keyOff()
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->keyOff();
    }
}

FMOD_RESULT EventParameter::disableAutomation(bool disable)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->disableAutomation(disable);
    }
}


FMOD_RESULT EventParameter::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD_RESULT result;
    EventParameterI *eventparameteri;

    result = EventParameterI::validate(this, &eventparameteri);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventparameteri->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
    }
}

}
