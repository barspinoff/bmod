/*
    fmod_eventlayer.cpp - Event layer class
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTLAYER_H__
#include "fmod_eventlayer.h"
#endif
#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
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
#ifndef _FMOD_CHANNELGROUPI_H
#include "fmod_channelgroupi.h"
#endif
#ifndef _FMOD_SYSTEMI_H
#include "fmod_systemi.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif

namespace FMOD
{

EventLayer::EventLayer()
{
    init();
}


FMOD_RESULT EventLayer::init()
{
    m_eventi                 = 0;
    m_flags                  = 0;
    m_priority               = -1;
    m_playcount              = 0;
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
    m_spawn_intensity        = 0.0f;
#endif
    m_controlparameter       = 0;
    m_channelgroup           = 0;
    m_channelgroup_mem       = 0;
    m_pendingsound           = 0;
    m_envelopememory         = 0;
    m_envelopedefmemory      = 0;

    return FMOD_OK;
}


FMOD_RESULT EventLayer::init(EventLayer *that)
{
    m_eventi                 = 0;
    m_flags                  = that->m_flags;
    m_priority               = that->m_priority;
    m_playcount              = 0;
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
    m_spawn_intensity        = 0.0f;
#endif
    m_controlparameter       = 0;
    m_channelgroup           = 0;
    m_envelopememory         = 0;
    m_envelopedefmemory      = 0;

    return FMOD_OK;
}


FMOD_RESULT EventLayer::release(EventMemPool* pool)
{
    LinkedListNode *node, *nextnode;

    releaseDSPNetwork();

    for (node = m_soundhead.getNext(); node != &m_soundhead; node = nextnode)
    {
        EventSound *eventsound;

        nextnode = node->getNext();
        
        eventsound = (EventSound *)node;
        eventsound->removeNode();
        eventsound->release(pool);
    }

    for (node = m_envelopehead.getNext(); node != &m_envelopehead; node = nextnode)
    {
        EventEnvelope *eventenvelope;

        nextnode = node->getNext();
        eventenvelope = (EventEnvelope *)node;
        eventenvelope->removeNode();
        eventenvelope->release(pool);
    }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (!m_eventi->get_mempool())
#endif
    {
        if (m_envelopememory)
        {
            EventMemPool_free(pool, m_envelopememory);
            m_envelopememory = 0;
        }
        if (m_envelopedefmemory)
        {
            EventMemPool_free(pool, m_envelopedefmemory);
            m_envelopedefmemory = 0;
        }
    }


#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (!m_eventi->get_mempool())
#endif
    {
        EventMemPool_free(pool, this);
    }

    return FMOD_OK;
}


FMOD_RESULT EventLayer::dereferenceParentEnvelopes()
{
    for (LinkedListNode *node = m_envelopehead.getNext(); node != &m_envelopehead; node = node->getNext())
    {
        EventEnvelope *envelope = (EventEnvelope *)node;

        if (envelope->m_def->m_parentindex == -1)
        {
            /*
                No parent
            */
            envelope->m_parent           = 0;
            envelope->m_def->m_parentdef = 0;
        }
        else
        {
            LinkedListNode *parentnode;
            int i;

            for (i=0, parentnode = m_envelopehead.getNext(); (parentnode != &m_envelopehead) && (i < envelope->m_def->m_parentindex); parentnode = parentnode->getNext(), i++) ;

            if (parentnode != &m_envelopehead)
            {
                EventEnvelope *parentenvelope = (EventEnvelope *)parentnode;
                envelope->m_parent            = parentenvelope;
                envelope->m_def->m_parentdef  = parentenvelope->m_def;
            }
            else
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventLayer::dereferenceParentEnvelopes", "not found\n"));
                return FMOD_ERR_FILE_BAD;
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventLayer::update()
{
    FMOD_RESULT result;

    for (LinkedListNode *envelopenode = m_envelopehead.getNext(); envelopenode != &m_envelopehead; envelopenode = envelopenode->getNext())
    {
        EventEnvelope *envelope = (EventEnvelope *)envelopenode;

        if (envelope->m_dsp_unit && m_flags & EVENTLAYER_FLAGS_USESSOFTWARE)
        {
            float v;

            result = envelope->m_def->getValue(envelope->m_parameteri->m_value, &v);
            if (result != FMOD_OK)
            {
                return result;
            }

            /*
                Handle mute/unmute of dsp units
            */
            if (!envelope->m_parent)
            {
                if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE)
                {
                    if (!(envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_LASTMUTE))
                    {
                        result = envelope->m_dsp_unit->setBypass(true);
                        if (result != FMOD_OK)
                        {
                            return result;
                        }

                        if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE)
                        {
                            envelope->m_def->m_flags |= EVENTENVELOPEDEF_FLAGS_LASTMUTE;
                        }
                        else
                        {
                            envelope->m_def->m_flags &= ~EVENTENVELOPEDEF_FLAGS_LASTMUTE;
                        }
                    }
                }
                else
                {
                    if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_LASTMUTE)
                    {
                        result = envelope->m_dsp_unit->setBypass(false);
                        if (result != FMOD_OK)
                        {
                            return result;
                        }

                        if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE)
                        {
                            envelope->m_def->m_flags |= EVENTENVELOPEDEF_FLAGS_LASTMUTE;
                        }
                        else
                        {
                            envelope->m_def->m_flags &= ~EVENTENVELOPEDEF_FLAGS_LASTMUTE;
                        }
                    }
                }
            }

            /*
                Update dsp unit parameters
            */
            if ((envelope->m_flags & EVENTENVELOPE_FLAGS_UPDATE) && (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_UPDATE))
            {
                float parammin, parammax;
                FMOD_DSP_TYPE dsptype;
                
                envelope->m_dsp_unit->getType(&dsptype);

                if (dsptype == FMOD_DSP_TYPE_SFXREVERB && envelope->m_def->m_dsp_paramindex > 12)
                {
                    envelope->m_flags &= ~EVENTENVELOPE_FLAGS_UPDATE;
                    continue;
                }

                result = envelope->m_dsp_unit->getParameterInfo(envelope->m_def->m_dsp_paramindex, 0, 0, 0, 0, &parammin, &parammax);
                if (result != FMOD_OK)
                {
                    return result;
                }

                float sival = 0;
                bool si_done = false;

                if (envelope->m_def->m_mappingmethod == MAPPING_SICENTRIC)
                {
                    if(dsptype == FMOD_DSP_TYPE_HIGHPASS)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_HIGHPASS_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_HIGHPASS_SIMPLE)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_HIGHPASS_SIMPLE_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_LOWPASS)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_LOWPASS_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_ITLOWPASS)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_ITLOWPASS_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_LOWPASS_SIMPLE)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_LOWPASS_SIMPLE_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_PARAMEQ)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_PARAMEQ_CENTER)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_SFXREVERB)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_SFXREVERB_HFREFERENCE)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                        else if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_SFXREVERB_LFREFERENCE)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_TIMEOFFSET)
                    {
                        if (envelope->m_def->m_dsp_paramindex == 0)
                        {
                            sival = std2si_timeoffset(v);
                            si_done = true;
                        }
                    }
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
                    else if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_SPAWNINTENSITY)
                    {
                        if (envelope->m_def->m_dsp_paramindex == 0)
                        {
                            sival = std2si_spawnintensity(v);
                            si_done = true;
                        }
                    }
#endif
                }
                if (!si_done)
                {
                    sival = std2si_lin(v, parammin, parammax);
                }

                result = envelope->m_dsp_unit->setParameter(envelope->m_def->m_dsp_paramindex, sival);
                if (result != FMOD_OK)
                {
                    return result;
                }

                envelope->m_flags &= ~EVENTENVELOPE_FLAGS_UPDATE;
            }
        }
        else
        {
            /*
                Update non-dsp unit effects
            */
            if (!(envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE))
            {
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
                if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_SPAWNINTENSITY)
                {
                    float v;

                    result = envelope->m_def->getValue(envelope->m_parameteri->m_value, &v);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    m_spawn_intensity = std2si_spawnintensity(v);
                }
#endif
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventLayer::getLatestEndTime(FMOD_UINT64 *end_time, EventSound **sound)
{
    FMOD_UINT64 max_delay = 0;
    EventSound *max_sound = 0;

    for(LinkedListNode *soundnode = m_soundhead.getNext();
        soundnode != &m_soundhead; soundnode = soundnode->getNext())
    {
        EventSound *eventsound = (EventSound *)soundnode;

        bool looping;
        CHECK_RESULT(eventsound->isCurrentlyLooping(&looping));

        if(looping)
        {
            *end_time = 0;
            *sound = 0;
            return FMOD_OK;
        }

        FMOD_UINT64 temp_end;
        EventSound *temp_sound;

        CHECK_RESULT(eventsound->getLatestEndTime(&temp_end, &temp_sound));

        if(temp_end > max_delay)
        {
            max_delay = temp_end;
            max_sound = temp_sound;
        }
    }

    *end_time = max_delay;
    *sound = max_sound;

    return FMOD_OK;
}


FMOD_RESULT EventLayer::rescheduleSounds()
{
    if(!(m_flags & EVENTLAYER_FLAGS_USESSOFTWARE))
    {
        return FMOD_OK;
    }

    LinkedListNode *soundnode;

    for(soundnode = m_soundhead.getNext();
        soundnode != &m_soundhead; soundnode = soundnode->getNext())
    {
        EventSound *eventsound = (EventSound *)soundnode;

        CHECK_RESULT(eventsound->setReschedulePending());
    }

    for(soundnode = m_soundhead.getNext();
        soundnode != &m_soundhead; soundnode = soundnode->getNext())
    {
        EventSound *eventsound = (EventSound *)soundnode;

        CHECK_RESULT(eventsound->rescheduleAll());
    }

    return FMOD_OK;
}


FMOD_RESULT EventLayer::replacePreviousPointers(EventSound *oldsound, EventSound *newsound)
{
    for(LinkedListNode *soundnode = m_soundhead.getNext();
        soundnode != &m_soundhead; soundnode = soundnode->getNext())
    {
        EventSound *eventsound = (EventSound *)soundnode;

        CHECK_RESULT(eventsound->replacePreviousPointers(oldsound, newsound));
    }

    return FMOD_OK;
}


bool EventLayer::otherSoundsPlaying(EventSound *sound)
{
    if(m_playcount == 0)
    {
        return false;
    }
    else if(m_playcount == 1)
    {
        if(sound->isSoundPlaying())
        {
            return false;
        }
        else
        {
            return true;
        }
    }
    return true;
}


bool EventLayer::willTerminate() const
{
    bool all_sounds_terminate = true;

    for(LinkedListNode *node = m_soundhead.getNext(); node != &m_soundhead;
        node = node->getNext())
    {
        EventSound *sound = (EventSound *)node;

        if(!sound->willTerminate())
        {
            all_sounds_terminate = false;
            break;
        }
    }

    return all_sounds_terminate;
}


EventEnvelope *EventLayer::getEnvelope(unsigned int envelopeflag)
{
    for (LinkedListNode *envelopenode = m_envelopehead.getNext(); envelopenode != &m_envelopehead; envelopenode = envelopenode->getNext())
    {
        EventEnvelope *eventenvelope = (EventEnvelope *)envelopenode;

        if (eventenvelope->m_def->m_flags & envelopeflag)
        {
            return eventenvelope;
        }
    }

    return 0;
}


FMOD_RESULT EventLayer::createDSPNetwork(ChannelGroup *parentchannelgroup)
{
    FMOD_RESULT     result;
    LinkedListNode *envelopenode;

    if(m_flags & EVENTLAYER_FLAGS_DISABLE)
    {
        return FMOD_OK;
    }

    if (m_channelgroup)
    {
        return FMOD_OK;
    }

#if 1
    if (!(m_flags & EVENTLAYER_FLAGS_USESDSP))
    {
        m_channelgroup = parentchannelgroup;

        return FMOD_OK;
    }
    else
#endif
    {
        result = g_eventsystemi->m_system->createChannelGroup(0, &m_channelgroup_mem);
        if (result != FMOD_OK)
        {
            return result;
        }
        m_channelgroup = m_channelgroup_mem;
    }

    result = parentchannelgroup->addGroup(m_channelgroup);
    if (result != FMOD_OK)
    {
        return result;
    }

    result = m_channelgroup->setVolume(1.0f);   /* Force recalculation of mRealVolume */
    if (result != FMOD_OK)
    {
        return result;
    }

    result = m_channelgroup->setPitch(1.0f);    /* Force recalculation of mRealPitch */
    if (result != FMOD_OK)
    {
        return result;
    }

    for (envelopenode = m_envelopehead.getNext(); envelopenode != &m_envelopehead; envelopenode = envelopenode->getNext())
    {
        EventEnvelope *envelope = (EventEnvelope *)envelopenode;
        bool skip_surroundpan = false;
        bool skip_reverblevel = false;
        bool skip_reverbbalance = false;

        skip_surroundpan   = getEnvelope(EVENTENVELOPEDEF_FLAGS_SURROUNDPAN)   ? (envelope->m_parent == getEnvelope(EVENTENVELOPEDEF_FLAGS_SURROUNDPAN))   : false;
        skip_reverblevel   = getEnvelope(EVENTENVELOPEDEF_FLAGS_REVERBLEVEL)   ? (envelope->m_parent == getEnvelope(EVENTENVELOPEDEF_FLAGS_REVERBLEVEL))   : false;
        skip_reverbbalance = getEnvelope(EVENTENVELOPEDEF_FLAGS_REVERBBALANCE) ? (envelope->m_parent == getEnvelope(EVENTENVELOPEDEF_FLAGS_REVERBBALANCE)) : false;

        if ((envelope->m_def->m_exflags & EVENTENVELOPEDEF_EXFLAGS_USESDSP) &&
            !skip_surroundpan &&
            !skip_reverblevel &&
            !skip_reverbbalance &&
            !envelope->m_dsp_unit)
        {
            if (envelope->m_def->m_dsp_paramindex == 0)
            {
                DSP *dsphead;

                result = m_channelgroup->getDSPHead(&dsphead);
                if (result != FMOD_OK)
                {
                    return result;
                }

                if (dsphead)
                {
                    if (envelope->m_def->m_dsp_name)
                    {
                        result = g_eventsystemi->createDSPByName(envelope->m_def->m_dsp_name, &envelope->m_dsp_unit);
                    }
                    else
                    {
                        result = FMOD_ERR_MEMORY;
                    }
                    
                    if (result != FMOD_OK)
                    {
                        envelope->m_dsp_unit = 0;
                        continue;
                    }

                    result = m_channelgroup->addDSP(envelope->m_dsp_unit, 0);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    result = envelope->m_dsp_unit->setActive(false);                /* ChannelGroup::addDSP sets the unit active */
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE)     /* Force transition otherwise no effect on startup */
                    {
                        envelope->m_def->m_flags &= ~EVENTENVELOPEDEF_FLAGS_LASTMUTE;
                    }
                    else
                    {
                        envelope->m_def->m_flags |= EVENTENVELOPEDEF_FLAGS_LASTMUTE;
                    }
                }
                else
                {
                    return FMOD_ERR_NEEDSSOFTWARE;
                }
            }
            else
            {
                envelope->m_dsp_unit = envelope->m_parent->m_dsp_unit;
            }

            if (envelope->m_dsp_unit)
            {
                float parammin, parammax, v;
                FMOD_DSP_TYPE dsptype;
                               
                envelope->m_dsp_unit->getType(&dsptype);

                if (dsptype == FMOD_DSP_TYPE_SFXREVERB && envelope->m_def->m_dsp_paramindex > 12)
                {
                    continue;
                }

                result = envelope->m_def->getValue(envelope->m_parameteri->m_value, &v);
                if (result != FMOD_OK)
                {
                    return result;
                }

                result = envelope->m_dsp_unit->getParameterInfo(envelope->m_def->m_dsp_paramindex, 0, 0, 0, 0, &parammin, &parammax);
                if (result != FMOD_OK)
                {
                    return result;
                }

                float sival = 0;
                bool si_done = false;
                if (envelope->m_def->m_mappingmethod == MAPPING_SICENTRIC)
                {
                    /*
                        Depends on the mapping type
                    */
                    if(dsptype == FMOD_DSP_TYPE_HIGHPASS)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_HIGHPASS_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_HIGHPASS_SIMPLE)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_HIGHPASS_SIMPLE_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_LOWPASS)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_LOWPASS_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_ITLOWPASS)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_ITLOWPASS_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_LOWPASS_SIMPLE)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_LOWPASS_SIMPLE_CUTOFF)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_PARAMEQ)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_PARAMEQ_CENTER)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if(dsptype == FMOD_DSP_TYPE_SFXREVERB)
                    {
                        if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_SFXREVERB_HFREFERENCE)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                        else if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_SFXREVERB_LFREFERENCE)
                        {
                            sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                            si_done = true;
                        }
                    }
                    else if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_TIMEOFFSET)
                    {
                        if (envelope->m_def->m_dsp_paramindex == 0)
                        {
                            sival = std2si_timeoffset(v);
                            si_done = true;
                        }
                    }
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
                    else if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_SPAWNINTENSITY)
                    {
                        if (envelope->m_def->m_dsp_paramindex == 0)
                        {
                            sival = std2si_spawnintensity(v);
                            si_done = true;
                        }
                    }
#endif
                }

                if (!si_done)
                {
                    sival = std2si_lin(v, parammin, parammax);
                }

                result = envelope->m_dsp_unit->setParameter(envelope->m_def->m_dsp_paramindex, sival);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventLayer::releaseDSPNetwork()
{
    FMOD_RESULT     result;
    LinkedListNode *envelopenode;

    if (!m_channelgroup)
    {
        return FMOD_OK;
    }

    for (envelopenode = m_envelopehead.getNext(); envelopenode != &m_envelopehead; envelopenode = envelopenode->getNext())
    {
        EventEnvelope *envelope = (EventEnvelope *)envelopenode;
        if (envelope->m_dsp_unit && !envelope->m_parent)
        {
            result = envelope->m_dsp_unit->release();
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        envelope->m_dsp_unit = 0;
    }

    if (m_channelgroup_mem)
    {
        result = m_channelgroup_mem->release();
        if (result != FMOD_OK)
        {
            return result;
        }

        m_channelgroup_mem = 0;
    }
    m_channelgroup = 0;

    return FMOD_OK;
}


FMOD_RESULT EventLayer::startEffects(bool start)
{
    FMOD_RESULT     result;
    LinkedListNode *node;

    if(m_flags & EVENTLAYER_FLAGS_DISABLE)
    {
        return FMOD_OK;
    }

    for (node = m_envelopehead.getNext(); node != &m_envelopehead; node = node->getNext())
    {
        EventEnvelope *envelope = (EventEnvelope *)node;

        if (start && envelope->m_dsp_unit)
        {
            float parammin, parammax, v;
            FMOD_DSP_TYPE dsptype;
            
            envelope->m_dsp_unit->getType(&dsptype);

            if (dsptype == FMOD_DSP_TYPE_SFXREVERB && envelope->m_def->m_dsp_paramindex > 12)
            {
                continue;
            }

            result = envelope->m_def->getValue(envelope->m_parameteri->m_value, &v);
            if (result != FMOD_OK)
            {
                return result;
            }

            result = envelope->m_dsp_unit->getParameterInfo(envelope->m_def->m_dsp_paramindex, 0, 0, 0, 0, &parammin, &parammax);
            if (result != FMOD_OK)
            {
                return result;
            }

            float sival = 0;
            bool si_done = false;
            if (envelope->m_def->m_mappingmethod == MAPPING_SICENTRIC)
            {
                /*
                    Depends on the mapping type
                */
                if(dsptype == FMOD_DSP_TYPE_HIGHPASS)
                {
                    if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_HIGHPASS_CUTOFF)
                    {
                        sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                        si_done = true;
                    }
                }
                else if(dsptype == FMOD_DSP_TYPE_HIGHPASS_SIMPLE)
                {
                    if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_HIGHPASS_SIMPLE_CUTOFF)
                    {
                        sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                        si_done = true;
                    }
                }
                else if(dsptype == FMOD_DSP_TYPE_LOWPASS)
                {
                    if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_LOWPASS_CUTOFF)
                    {
                        sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                        si_done = true;
                    }
                }
                else if(dsptype == FMOD_DSP_TYPE_ITLOWPASS)
                {
                    if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_ITLOWPASS_CUTOFF)
                    {
                        sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                        si_done = true;
                    }
                }
                else if(dsptype == FMOD_DSP_TYPE_LOWPASS_SIMPLE)
                {
                    if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_LOWPASS_SIMPLE_CUTOFF)
                    {
                        sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                        si_done = true;
                    }
                }
                else if(dsptype == FMOD_DSP_TYPE_PARAMEQ)
                {
                    if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_PARAMEQ_CENTER)
                    {
                        sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                        si_done = true;
                    }
                }
                else if(dsptype == FMOD_DSP_TYPE_SFXREVERB)
                {
                    if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_SFXREVERB_HFREFERENCE)
                    {
                        sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                        si_done = true;
                    }
                    else if(envelope->m_def->m_dsp_paramindex == FMOD_DSP_SFXREVERB_LFREFERENCE)
                    {
                        sival = std2si_exp(v, FMOD_LOG(parammin), FMOD_LOG(parammax));
                        si_done = true;
                    }
                }
                else if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_TIMEOFFSET)
                {
                    if (envelope->m_def->m_dsp_paramindex == 0)
                    {
                        sival = std2si_timeoffset(v);
                        si_done = true;
                    }
                }
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
                else if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_SPAWNINTENSITY)
                {
                    if (envelope->m_def->m_dsp_paramindex == 0)
                    {
                        sival = std2si_spawnintensity(v);
                        si_done = true;
                    }
                }
#endif
            }
            if(!si_done)
            {
                sival = std2si_lin(v, parammin, parammax);
            }

            result = envelope->m_dsp_unit->setParameter(envelope->m_def->m_dsp_paramindex, sival);
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        if ((envelope->m_def->m_dsp_paramindex == 0) && envelope->m_dsp_unit)
        {
            result = envelope->m_dsp_unit->setActive(start);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventLayer::getMemoryUsedImpl(MemoryTracker *tracker)
{
    LinkedListNode *node;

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
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE_LAYER, sizeof(*this));
    }

    if (m_channelgroup_mem)
    {
        ChannelGroupI *channelgroupi = (ChannelGroupI *)m_channelgroup_mem;
        CHECK_RESULT(channelgroupi->getMemoryUsed(tracker));
    }

    for (node = m_soundhead.getNext(); node != &m_soundhead; node = node->getNext())
    {
        EventSound *eventsound = (EventSound *)node;
        CHECK_RESULT(eventsound->getMemoryUsed(tracker));
    }

    for (node = m_envelopehead.getNext(); node != &m_envelopehead; node = node->getNext())
    {
        EventEnvelope *eventenvelope = (EventEnvelope *)node;
        CHECK_RESULT(eventenvelope->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif


}





// Note: Contents of fmod_eventdatavisitor.cpp relocated to fix mysterious linker errors for Wii-U

#include "fmod_eventdatavisitor.h"

#include "fmod_eventimpl_simple.h"
#include "fmod_eventimpl_complex.h"
#include "fmod_eventlayer.h"
#include "fmod_eventsound.h"
#include "fmod_eventsystemi.h"
#include "fmod_eventuserproperty.h"


namespace FMOD
{    

FMOD_RESULT EventDataVisitor::visitEventLayer( EventLayer* data )
{
    CHECK_RESULT(visitEventLayerInternal(data));

    LinkedListNode* node;

    for (node = data->m_soundhead.getNext(); node != &data->m_soundhead;
         node = node->getNext())
    {
        EventSound* sound = static_cast<EventSound*>(node);
        CHECK_RESULT(sound->accept(this));
    }

    for (node = data->m_envelopehead.getNext(); node != &data->m_envelopehead;
         node = node->getNext())
    {
        EventEnvelope *envelope = static_cast<EventEnvelope*>(node);
        CHECK_RESULT(envelope->accept(this));
    }

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventProjectI( EventProjectI* data )
{
    CHECK_RESULT(visitEventProjectIInternal(data));

    LinkedListNode* node;
    for (node = data->m_eventgrouphead.getNext(); 
         node != &data->m_eventgrouphead; node = node->getNext())
    {
        EventGroupI* group = static_cast<EventGroupI*>(node);
        CHECK_RESULT(group->accept(this));
    }

    for (node = data->m_sounddefhead.getNext(); 
         node != &data->m_sounddefhead; node = node->getNext())
    {
        SoundDef* def = static_cast<SoundDef*>(node);
        CHECK_RESULT(def->accept(this));
    }

    for (node = data->m_soundbankhead.getNext(); 
         node != &data->m_soundbankhead; node = node->getNext())
    {
        SoundBank* bank = static_cast<SoundBank*>(node);
        CHECK_RESULT(bank->accept(this));
    }

    for (node = data->m_eventsystem->m_reverbdefhead.getNext(); 
         node != &data->m_eventsystem->m_reverbdefhead; node = node->getNext())
    {
        ReverbDef* reverb = static_cast<ReverbDef*>(node);

        if (reverb->m_eventproject == data)
        {
            CHECK_RESULT(reverb->accept(this));
        }
    }

    // TODO categories

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitSoundBank( SoundBank* data )
{
    CHECK_RESULT(visitSoundBankInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventGroupI( EventGroupI* data )
{
    CHECK_RESULT(visitEventGroupIInternal(data));

    LinkedListNode* node;
    if (data->m_eventgrouphead)
    {
        //data->m_eventgrouphead is not a real event group,
        //so no need to visit it.
        for (node = data->m_eventgrouphead->getNext();
             node != data->m_eventgrouphead; node = node->getNext())
        {
            EventGroupI *g = static_cast<EventGroupI*>(node);
            CHECK_RESULT(g->accept(this));
        }
    }

    for (node = data->m_eventhead.getNext();
         node != &data->m_eventhead; node = node->getNext())
    {
        EventI *eventi = static_cast<EventI*>(node);
        CHECK_RESULT(eventi->accept(this));
    }

    for (node = data->m_userpropertyhead.getNext(); 
         node != &data->m_userpropertyhead; node = node->getNext())
    {
        UserProperty* prop = static_cast<UserProperty*>(node);
        CHECK_RESULT(prop->accept(this));
    }

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventI( EventI* data )
{
    CHECK_RESULT(visitEventIInternal(data));

    CHECK_RESULT(data->get_impl()->accept(this));

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventImplSimple( EventImplSimple* data )
{
    CHECK_RESULT(visitEventImplSimpleInternal(data));

    CHECK_RESULT(data->m_sound->accept(this));

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventImplComplex( EventImplComplex* data )
{
    CHECK_RESULT(visitEventImplComplexInternal(data));

    LinkedListNode *node;

    for(node = data->m_layerhead.getNext();
        node != &data->m_layerhead; node = node->getNext())
    {
        EventLayer *layer = static_cast<EventLayer*>(node);
        CHECK_RESULT(layer->accept(this));
    }

    for(node = data->m_parameterhead.getNext();
        node != &data->m_parameterhead; node = node->getNext())
    {
        EventParameterI *param = static_cast<EventParameterI*>(node);
        CHECK_RESULT(param->accept(this));
    }

    for (node = data->m_userpropertyhead.getNext(); 
         node != &data->m_userpropertyhead; node = node->getNext())
    {
        UserProperty* prop = static_cast<UserProperty*>(node);
        CHECK_RESULT(prop->accept(this));
    }

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventCategory( EventCategory* data )
{
    CHECK_RESULT(visitEventCategoryInternal(data));

    // TODO
    // Categories are stored on an event system level.

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventParameterI( EventParameterI* data )
{
    CHECK_RESULT(visitEventParameterIInternal(data));

    CHECK_RESULT(data->m_def->accept(this));

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventParameterDef( EventParameterDef* data )
{
    CHECK_RESULT(visitEventParameterDefInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitUserProperty( UserProperty* data )
{
    CHECK_RESULT(visitUserPropertyInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventEnvelope( EventEnvelope* data )
{
    CHECK_RESULT(visitEventEnvelopeInternal(data));

    CHECK_RESULT(data->m_def->accept(this));

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventEnvelopeDef( EventEnvelopeDef* data )
{
    CHECK_RESULT(visitEventEnvelopeDefInternal(data));

    if(data->m_points)
    {
        for(int i=0; i<data->m_pointcount; ++i)
        {
            CHECK_RESULT(data->m_points[i]->accept(this));
        }
    }

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventEnvelopePoint( EventEnvelopePoint* data )
{
    CHECK_RESULT(visitEventEnvelopePointInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitReverbDef( ReverbDef* data )
{
    CHECK_RESULT(visitReverbDefInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitSoundDef( SoundDef* data )
{
    CHECK_RESULT(visitSoundDefInternal(data));

    CHECK_RESULT(data->m_def->accept(this));

    for(int i=0; i<data->m_numentries; ++i)
    {
        SoundDefEntry* entry = static_cast<SoundDefEntry*>(&data->m_entry[i]);
        CHECK_RESULT(entry->accept(this));
    }

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitSoundDefDef( SoundDefDef* data )
{
    CHECK_RESULT(visitSoundDefDefInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitSoundDefWaveform( SoundDefWaveform* data )
{
    CHECK_RESULT(visitSoundDefWaveformInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitSoundDefOscillator( SoundDefOscillator* data )
{
    CHECK_RESULT(visitSoundDefOscillatorInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitSoundDefNull( SoundDefNull* data )
{
    CHECK_RESULT(visitSoundDefNullInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitSoundDefProgrammer( SoundDefProgrammer* data )
{
    CHECK_RESULT(visitSoundDefProgrammerInternal(data));
    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventSound( EventSound* data )
{
    CHECK_RESULT(visitEventSoundInternal(data));

    CHECK_RESULT(data->m_def->accept(this));

    //FMOD::Sound?

    return FMOD_OK;
}

FMOD_RESULT EventDataVisitor::visitEventSoundDef( EventSoundDef* data )
{
    CHECK_RESULT(visitEventSoundDefInternal(data));
    return FMOD_OK;
}

}
