/*
    fmod_eventimpl_complex.cpp - Complex event implementation class
    Copyright (c), Firelight Technologies Pty, Ltd. 2008-2009.
*/

#ifndef __FMOD_EVENTIMPL_COMPLEX_H__
#include "fmod_eventimpl_complex.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef __FMOD_EVENTCATEGORYI_H__
#include "fmod_eventcategoryi.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTCATEGORYI_H__
#include "fmod_eventcategoryi.h"
#endif
#ifndef __FMOD_EVENTLAYER_H__
#include "fmod_eventlayer.h"
#endif
#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
#endif
#ifndef __FMOD_EVENTENVELOPE_H__
#include "fmod_eventenvelope.h"
#endif
#ifndef __FMOD_EVENTUSERPROPERTY_H__
#include "fmod_eventuserproperty.h"
#endif
#ifndef _FMOD_CHANNELI_H
#include "fmod_channeli.h"
#endif
#ifndef _FMOD_3D_H
#include "fmod_3d.h"
#endif
#ifndef _FMOD_REVERBI_H
#include "fmod_reverbi.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif
#ifndef _FMOD_AUTOCLEANUP_H
#include "fmod_autocleanup.h"
#endif
#ifndef _FMOD_SYSTEMI_H
#include "fmod_systemi.h"
#endif

#include <stdlib.h>
#include <string.h>

namespace FMOD
{

EventImplComplex::EventImplComplex() : EventImpl()
{
}


FMOD_RESULT EventImplComplex::release(EventMemPool* pool)
{
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (!m_eventi->get_mempool())
    {
#endif
        EventSystem_Memory_Free(this);
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    }
#endif

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::releaseData(EventMemPool* pool)
{
    LinkedListNode *node, *next;

    for (node = get_layerhead()->getNext(); node != get_layerhead(); node = next)
    {
        EventLayer *eventlayer;

        next = node->getNext();

        eventlayer = (EventLayer *)node;
        eventlayer->removeNode();
        eventlayer->release(pool);
    }

    for (node = get_parameterhead()->getNext(); node != get_parameterhead(); node = next)
    {
        EventParameterI *eventparameteri;

        next = node->getNext();
        
        eventparameteri = (EventParameterI *)node;
        eventparameteri->removeNode();
        eventparameteri->release(pool);
    }

    for (node = get_userpropertyhead()->getNext(); node != get_userpropertyhead(); node = next)
    {
        UserProperty *property;

        next = node->getNext();
        
        property = (UserProperty *)node;
        property->removeNode();
        property->release(pool);
    }

    return FMOD_OK;
}

FMOD_RESULT EventImplComplex::unloadAllSounds()
{
    LinkedListNode *layernode;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *eventlayer = (EventLayer *)layernode;
        LinkedListNode *soundnode;

        for (soundnode = eventlayer->m_soundhead.getNext(); soundnode != &eventlayer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound *eventsound = (EventSound *)soundnode;

            if (eventsound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF ||
                eventsound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
            {
                CHECK_RESULT(eventsound->unload());
            }
            else
            {
                // unload children
                for (LinkedListNode *oneshot = eventsound->m_oneshothead.getNext();
                     oneshot != &eventsound->m_oneshothead;
                     oneshot = oneshot->getNext())
                {
                    CHECK_RESULT(((EventSound *)oneshot)->unload());
                }
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::updateTimeParameters(unsigned int delta)
{
    if (m_eventi->get_flags() & EVENT_FLAGS_PAUSED)
    {
        delta = 0;  /* Could skip the whole update but it may affect something else.  */
    }

    if (m_eventi->get_flags() & EVENT_FLAGS_PLAYING)
    {
        FMOD_RESULT     result;
        LinkedListNode *node;

        for (node = get_parameterhead()->getNext(); node != get_parameterhead(); node = node->getNext())
        {
            EventParameterI *parameteri = (EventParameterI *)node;

            result = parameteri->update(delta);
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        result = m_eventi->update();
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::update(unsigned int elapsed_time, unsigned int updateflags)
{
    FMOD_RESULT         result;
    LinkedListNode     *layernode, *soundnode;
    bool                start_this_sound, oneshotsplaying = false, oneshotevent_stillplaying = false, allsoundsready = true;
    EventSound         *oneshotsound = 0;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;
        EventSound *sound;
        bool reschedule_sounds = false;

		if (layer->m_flags & EVENTLAYER_FLAGS_DISABLE)
		{
			continue;
		}

        /*
            These variables are used for "wait for previous" behaviour
        */
        FMOD_UINT64 layer_end = 0;
        EventSound *latest_sound = 0;
        if(m_eventi->isSampleAccurate())
        {
            CHECK_RESULT(layer->getLatestEndTime(&layer_end, &latest_sound));
        }

        /*
            Update all layer filters
        */
        result = layer->update();
        CHECK_RESULT(result);

        /*
            Catch play-to-end sounds that have just ended and update playcount for the layer. We need to do this in a seperate loop so 
            we catch _all_ sounds that have stopped for the layer and then in the next loop we see about starting new ones etc.
        */
        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            sound = (EventSound *)soundnode;            

            // TODO refactor playing check into EventSound::isStarted or similar (needs more research into PLAYING flag)
            // TODO refactor LOOP_PLAYTOEND check into EventSound::playMode or similar
            if ((sound->m_flags & (EVENTSOUND_MASK_PLAYING | EVENTSOUND_FLAGS_LOOP_PLAYTOEND)) == (EVENTSOUND_FLAGS_PLAYING | EVENTSOUND_FLAGS_LOOP_PLAYTOEND))
            {
                bool actuallyplaying = false;

                // TODO refactor this block into EventSound::isPlaying
                if (sound->m_channel)
                {
                    result = sound->m_channel->isPlaying(&actuallyplaying);
                    if ((result != FMOD_OK) && (result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN))
                    {
                        return result;
                    }
                }

                if (actuallyplaying)
                {
                    /*
                        We can't stop a oneshot event if any PLAYTOEND sounds are still playing
                    */
                    oneshotevent_stillplaying = true;
                }
                else
                // TODO refactor this block into EventSound::updatePlayingState or similar
                {
                    layer->m_playcount--;
                    sound->m_flags &= ~EVENTSOUND_MASK_PLAYING;
                }
            }

            if (sound->m_notreadysound)
            {
                /*
                    We can't stop a oneshot event if any PLAYTOEND sounds are still loading
                */
                allsoundsready = false;
            }
        }

        /*
            Start/stop sounds
        */
        // TODO rename to controlparameter
        EventParameterI *parameteri = layer->m_controlparameter;

        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            sound = (EventSound *)soundnode;

            bool software;
            CHECK_RESULT(useSoftware(sound, &software));

            // TODO this needs a better name
            start_this_sound = false;

            if (parameteri)
            {
                bool on_sound;

                result = parameteri->onInterval(sound->m_def->m_x,
                                                sound->m_def->m_width,
                                                &on_sound);
                if(result != FMOD_OK)
                {
                    return result;
                }

                if (on_sound)
                {
                    start_this_sound = true;
                }
                // TODO merge this else block with the next
                else if(sound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT)
                {
                    result = parameteri->passedInterval(sound->m_def->m_x,
                                                        sound->m_def->m_width,
                                                        &start_this_sound);
                    if(result != FMOD_OK)
                    {
                        return result;
                    }
                }
                else if((sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND) &&
                        !(sound->m_flags & EVENTSOUND_FLAGS_PLAYING))
                {
                    result = parameteri->passedInterval(sound->m_def->m_x,
                                                        sound->m_def->m_width,
                                                        &start_this_sound);
                    if(result != FMOD_OK)
                    {
                        return result;
                    }
                }

                if(!start_this_sound)
                {
                    sound->m_spawn_timer = 0;

                    /* only reset active and hasplayed flags if this is not a
                       oneshot or it still has spawn instances left
                     */
                    // sound->m_spawn_current is the number of currently playing instances
                    if(!(sound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT) ||
                        (sound->m_spawn_current < sound->m_def->m_sounddef->m_def->m_spawn_max))
                    {
                        // EVENTSOUND_FLAGS_ACTIVE is set when EventI::playSound
                        // has successfully been called on this sound
                        sound->m_flags &= ~EVENTSOUND_FLAGS_ACTIVE;
                        // this allows oneshots and looping sounds with a loop count to
                        // re-trigger if the parameter moves away and back to the sound
                        sound->m_flags &= ~EVENTSOUND_FLAGS_HASPLAYED;
                        // this allows sounds with a spawn limit to
                        // re-trigger if the parameter moves away and back to the sound
                        // TODO rename this variable
                        sound->m_spawncount_count = 0;
                    }

                    if (sound->m_def->m_sounddef->m_def->getPitchRecalculateMode() == RECALCULATE_ON_PARAMETER_TRIGGER)
                    {
                        sound->m_flags |= EVENTSOUND_FLAGS_RECALCULATE_PITCH;
                    }
                }
            }
            else
            {
                /*
                    If no control parameter exists just start the sound
                */
                start_this_sound = true;
            }

            // TODO this should just be !start_this_sound
            bool stop_this_sound = start_this_sound ? false : true;

            // this block implements "wait for previous" behaviour
            if(sound->isStartPending()) // Found a sound waiting to start
            {
                // sound was triggered in a previous frame, and is waiting to start

                if(!layer->otherSoundsPlaying(sound))   // Nothing else playing: start it
                {
                    start_this_sound = true;
                    stop_this_sound = false;
                }
                else if(software && layer_end != 0)
                {
                    // we know when the last sound on the layer will end,
                    // so we can schedule this sound
                    start_this_sound = true;
                    stop_this_sound = false;
                }
                else                                    // Something else playing: keep waiting
                {
                    start_this_sound = false;
                    stop_this_sound = false;
                }
            }
            else if (start_this_sound && !(layer->m_flags & EVENTLAYER_FLAGS_MUTE))
            {
                /*
                    Found a sound with WaitPrevious set and other sounds playing. Make it wait.
                */
                if(sound->isWaitPrevious() && layer->m_playcount )
                {
                    if(!sound->isSoundPlaying())
                    {
                        // none of the instances of sound is playing

                        if(software && layer_end != 0)
                        {
                            // we know when the last sound on the layer will end,
                            // so we can schedule this sound
                            start_this_sound = true;
                            stop_this_sound = false;
                        }
                        else
                        {
                            // layer_end == 0 means there are looping sounds;
                            // we have to wait until they're stopping
                            sound->setStartPending();
                            start_this_sound = false;
                            stop_this_sound = false;
                        }
                    }
                    else
                    {
                        // one of the instances of sound is playing
                        // this is probably so spawning works
                        start_this_sound = true;
                        stop_this_sound = false;
                    }
                }
            }

            if (start_this_sound && !(layer->m_flags & EVENTLAYER_FLAGS_MUTE))
            {
                bool isplaying = false;

                if (sound->m_channel)
                {
                    result = sound->m_channel->isPlaying(&isplaying);
                    if ((result == FMOD_ERR_CHANNEL_STOLEN) || (result == FMOD_ERR_INVALID_HANDLE))
                    {
                        result = sound->stopSound(true);
                        if (result != FMOD_OK)
                        {
                            return result;
                        }

                        /*
                            This is for looping sounds that have a loop count that has expired. We want to flag them as inactive and
                            also that they have played, so we don't try to play them again until the parameter re-enters the sound. This
                            was added because looping sounds with loop counts were not causing oneshot events to stop when their loop counts
                            expired (and they were the only sound playing). AJS 08/04/08
                        */
                        if ((sound->m_def->m_loopcount != -1) && ((sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF) || (sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)))
                        {
                            sound->m_flags &= ~EVENTSOUND_FLAGS_ACTIVE;
                            sound->m_flags |= EVENTSOUND_FLAGS_HASPLAYED;
                        }
                    }
                    else if (result != FMOD_OK)
                    {
                        return result;
                    }
                }

                if (sound->m_flags & EVENTSOUND_FLAGS_ACTIVE)
                {
                    // sound hasn't ended and the parameter hasn't moved away since
                    // the last time EventI::playSound was successfully called on it,
                    // so don't try to play it again
                    isplaying = true;
                }

                if (!isplaying)
                {
                    if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF || sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
                    {
                        // sound is looping

                        if (!(sound->m_flags & EVENTSOUND_FLAGS_HASPLAYED)) // See note about looping sounds with loop counts above AJS 08/04/08
                        {
                            oneshotevent_stillplaying = true;

                            result = m_eventi->playSound(sound, elapsed_time);
                            if (result == FMOD_ERR_NOTREADY || result == FMOD_ERR_FILE_DISKEJECTED) // Will keep trying
                            {
                                result = FMOD_OK;
                            }
                            if (result == FMOD_ERR_TOOMANYCHANNELS)
                            {
                                /*
                                    It's virtual
                                */
                                sound->m_stream_time += elapsed_time;

                                if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_FAIL_ON_MAXSTREAMS)
                                {
                                    m_eventi->set_flags(m_eventi->get_flags() | EVENT_FLAGS_FAILED_MAXSTREAMS);
                                }
                            }
                            else if (result != FMOD_OK)
                            {
                                return result;
                            }
                        }
                    }
                    else // Oneshot
                    {
                        int spawnmin = sound->m_def->m_sounddef->m_def->m_spawntime_min;
                        int spawnmax = sound->m_def->m_sounddef->m_def->m_spawntime_max;

                        if(spawnmax > 0 && spawnmin <= spawnmax && sound->m_spawn_timer > 0)
                        {
                            // spawning is enabled, and we're waiting to spawn

                            // update the spawn timer
                            float timer_delta = (float)elapsed_time;

#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
                            EventEnvelope *envelope_spawnintensity = layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_SPAWNINTENSITY);

                            if (envelope_spawnintensity && !(envelope_spawnintensity->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE))
                            {
                                timer_delta *= layer->m_spawn_intensity;
                            }

                            timer_delta *= m_eventi->get_spawn_intensity_final();
#endif

                            sound->m_spawn_timer -= timer_delta;
                        }

                        /*
                            If we are not exceeding maximum concurrent or spawn count
                        */
                        if ((sound->m_spawn_current < sound->m_def->m_sounddef->m_def->m_spawn_max) && // haven't reached max polyphony
                            ((sound->m_def->m_sounddef->m_def->m_spawncount == 0) || // spawn limit disabled
                            // TODO don't need the (sound->m_def->m_sounddef->m_def->m_spawncount != 0) clause below
                             ((sound->m_def->m_sounddef->m_def->m_spawncount != 0) && (sound->m_spawncount_count < sound->m_def->m_sounddef->m_def->m_spawncount)))) // haven't hit spawn limit
                        {
                            // try to spawn a sound

                            oneshotsound = 0;
                            bool  do_spawn = false;

                            if(spawnmax <= 0 || spawnmin > spawnmax)
                            {
                                // spawning is disabled
                                /*
                                    A true one-shot sound.
                                */
                                if(!(sound->m_flags & EVENTSOUND_FLAGS_HASPLAYED))
                                {
                                    do_spawn = true; 
                                    sound->m_flags |= EVENTSOUND_FLAGS_HASPLAYED ;
                                }
                                else
                                {
                                    do_spawn = false;
                                }
                            }
                            else
                            {
                                // spawning is enabled

                                if(sound->m_spawn_timer <= 0)
                                {
                                    do_spawn = true;

                                    /*
                                        Increment the spawn timer
                                    */
                                    if (spawnmin != spawnmax)
                                    {
                                        sound->m_spawn_timer += (float)(spawnmin + (rand() % (spawnmax - spawnmin)));
                                    }
                                    else
                                    {
                                        sound->m_spawn_timer += (float)(spawnmin);
                                    }

                                    if (sound->m_spawn_timer <= 0)
                                    {
                                        /*
                                            Reset the spawn timer
                                        */
                                        if (spawnmin != spawnmax)
                                        {
                                            sound->m_spawn_timer = (float)(spawnmin + (rand() % (spawnmax - spawnmin)));
                                        }
                                        else
                                        {
                                            sound->m_spawn_timer = (float)(spawnmin);
                                        }
                                    }
                                }
                            }

                            /*
                                If spawn try to find a free oneshot instance
                            */
                            if (do_spawn)
                            {
                                bool findoneshot = true;

                                if (sound->m_nextentryindex > -1)
                                {
#ifdef __FMOD_EVENT_TOOL
                                    SoundDefWaveformInternal *waveform = &((SoundDefWaveformInternal *)(sound->m_def->m_sounddef->m_entry))[sound->m_nextentryindex];
#else
                                    SoundDefWaveform *waveform = &((SoundDefWaveform *)(sound->m_def->m_sounddef->m_entry))[sound->m_nextentryindex];
#endif
                                    if (waveform->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
                                    {
                                        if (sound->m_stream_time >= (int)waveform->m_lengthms)
                                        {
                                            /*
                                                Sound ended while it was virtual
                                            */
                                            findoneshot = false;
                                        }
                                    }
                                    else if (waveform->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL)
                                    {
                                        findoneshot = false;
                                    }
                                }

                                if (findoneshot)
                                {
                                    /*
                                        Find a free oneshot instance to use
                                    */
                                    for (LinkedListNode *node = sound->m_oneshothead.getNext(); node != &sound->m_oneshothead; node = node->getNext())
                                    {
                                        if (!(((EventSound *)node)->m_flags & EVENTSOUND_FLAGS_ONESHOTINUSE))
                                        {
                                            oneshotsound = (EventSound *)node;
                                            break;
                                        }
                                    }
                                }
                            }

                            if (oneshotsound)
                            {
                                oneshotsound->m_stream_time = sound->m_stream_time;
                                oneshotevent_stillplaying = true;

                                /*
                                    Attempt to play the oneshot sound
                                */
                                // dontplay indicates that the sounddef is empty or
                                // the current entry is a "don't play" entry
                                bool dontplay = false;
                                result = m_eventi->playSound(oneshotsound, elapsed_time, &dontplay);
                                if (result == FMOD_OK)
                                {
                                    if (!dontplay)
                                    {
                                        sound = oneshotsound;
                                        oneshotsound->m_flags |= EVENTSOUND_FLAGS_ONESHOTINUSE;
                                        oneshotsound->m_parentsound->m_spawn_current++;
                                        oneshotsound->m_parentsound->m_spawncount_count++;
                                    }
                                }
                                else if (result == FMOD_ERR_NOTREADY || result == FMOD_ERR_FILE_DISKEJECTED)
                                {
                                    /*
                                        Sound is still loading - try to play it next frame.
                                    */
                                    sound->m_flags &= ~EVENTSOUND_FLAGS_HASPLAYED;
                                    sound->m_spawn_timer = 0; /* so we try again next frame */
                                }
                                else if (result == FMOD_ERR_TOOMANYCHANNELS)
                                {
                                    /*
                                        Sound is currently virtual
                                    */
                                    sound->m_nextentryindex  = oneshotsound->m_nextentryindex;
                                    sound->m_stream_time    += elapsed_time;
                                    sound->m_flags &= ~EVENTSOUND_FLAGS_HASPLAYED;
                                    sound->m_spawn_timer = 0; /* so we try again next frame */

                                    if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_FAIL_ON_MAXSTREAMS)
                                    {
                                        m_eventi->set_flags(m_eventi->get_flags() | EVENT_FLAGS_FAILED_MAXSTREAMS);
                                    }
                                }
                                else
                                {
                                    /*
                                        Error occurred
                                    */
                                    return result;
                                }
                            }
                            else
                            {
                                // we didn't find a free instance
                                sound = 0;
                            }
                        }
                        else
                        {
                            // we've hit max polyphony or spawn limit
                            sound = 0;
                        }
                    }
                }
                else
                {
                    // isplaying == true, so sound is considered to be "playing"
                    // Ben & Gino got to here

                    /* AJS 14/03/08
                        When sounds get stopped by EventSound::stopSound they actually have their volume set to 0 and then Channel::stop is called about 
                        20ms later. This is so the setVolume does a nice volume ramp to 0 and we stop the channel when it has 0 volume thereby avoiding
                        clicks when stopping sounds.

                        So, if this sound was told to stop previously it will have had its volume set to 0 and ramp time set in EventI::stopSound. But if we 
                        get here and the sound/channel is in this state then that means we actually want the sound to start again *before* it's *actually*
                        stopped playing the previous time.
                        
                        In this case we reset the ramp time and flag the channel's volume to be recalculated so we jump back up to the proper volume and the
                        sound/channel continues to play without ever *actually* stopping.
                        
                        This behaviour was observed with a car engine making the RPM jump around wildly combined with a slow (40ms) EventSystem::update
                        frequency.
                    */
                    sound->m_rampdowntime = 0xffffffff;
                    sound->m_last_volume  = 666.0f;

                    oneshotevent_stillplaying = true;
                }

                if (sound)
                {
                    if (sound->m_channel)
                    {
                        result = updateSound(sound, updateflags, &reschedule_sounds);
                        if (result != FMOD_OK)
                        {
                            return result;
                        }

                        bool paused;
                        result = sound->m_channel->getPaused(&paused);
                        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
                        {
                            return result;
                        }

                        if (paused)
                        {
                            bool unpause = false;

                            if(software)
                            {
                                unpause = true;

                                if(sound->isWaitPrevious() && layer_end != 0)
                                {
                                    FMOD_UINT64P tmp;
                                    tmp.mValue  = layer_end;
                                    tmp.mValue += sound->m_def->m_sounddef->m_def->calculateTriggerDelay();
                                    CHECK_RESULT(sound->m_channel->setDelay(
                                                            FMOD_DELAYTYPE_DSPCLOCK_START,
                                                            tmp.mHi, tmp.mLo));

                                    sound->m_previous_sound = latest_sound;
                                }
                                else if(m_eventi->isSampleAccurate())
                                {
                                    FMOD_UINT64P tmp;
                                    CHECK_RESULT(g_eventsystemi->m_system->getDSPClock(
                                                                        &tmp.mHi, &tmp.mLo));

                                    unsigned int blocksize;
                                    CHECK_RESULT(g_eventsystemi->m_system->getDSPBufferSize(
                                                                        &blocksize, 0));

                                    tmp.mValue += blocksize * 2;
                                    tmp.mValue += sound->m_def->m_sounddef->m_def->calculateTriggerDelay();

                                    CHECK_RESULT(sound->m_channel->setDelay(
                                                            FMOD_DELAYTYPE_DSPCLOCK_START,
                                                            tmp.mHi, tmp.mLo));
                                }
                            }
                            else // hardware
                            {
                                // oneshot sounds are handled further down
                                if (!(sound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT))
                                {
                                    if (sound->m_flags & EVENTSOUND_FLAGS_JUST_PLAYED)
                                    {
                                        sound->m_flags &= ~EVENTSOUND_FLAGS_JUST_PLAYED;
                                    }
                                    else
                                    {
                                        sound->m_triggerdelay_timer -= elapsed_time;
                                    }

                                    if (sound->m_triggerdelay_timer <= 0)
                                    {
                                        unpause = true;
                                    }
                                }
                            }

                            if (unpause)
                            {
                                result = sound->m_channel->setPaused(false);
                                if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
                                {
                                    return result;
                                }
                            }
                        }
                    }
                }
            }
            else if (sound->m_channel)
            {
                // update playing sounds that are no longer touched by the parameter
                // (e.g. "Loop and play to end" sounds)
                result = updateSound(sound, updateflags, &reschedule_sounds);
                if (result != FMOD_ERR_INVALID_HANDLE)
                {
                    CHECK_RESULT(result);
                }
            }

            if (stop_this_sound)
            {
                if (sound->m_rampdowntime == 0xffffffff && sound->m_channel && m_eventi->get_eventcallback())
                {
                    EventSound *s = sound->m_parentsound ? sound->m_parentsound : sound;
                    m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_END, s->m_def->m_sounddef->m_name, (void *)((FMOD_SINT_NATIVE)s->m_lastentryindex));
                }

                sound->m_stream_time = 0;

                result = sound->stopSound();
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }

        /*
            Update oneshot sounds
        */
        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            sound = (EventSound *)soundnode;

            bool software;
            CHECK_RESULT(useSoftware(sound, &software));

            if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT)
            {
                EventSound *earliest_sound;
                CHECK_RESULT(sound->getEarliestPlayingSound(&earliest_sound));

                for (LinkedListNode *oneshotsoundnode = sound->m_oneshothead.getNext(); oneshotsoundnode != &sound->m_oneshothead; oneshotsoundnode = oneshotsoundnode->getNext())
                {
                    oneshotsound = (EventSound *)oneshotsoundnode;

                    if (oneshotsound->m_flags & EVENTSOUND_FLAGS_ONESHOTINUSE)
                    {
                        bool deletesound = false;
                        bool isplaying;

                        /*
                            m_channel == 0 means the sound has not been successfully played yet so try to play it now
                            This is pretty much for FMOD_NONBLOCKING sounds only, they're the only ones that you can call
                            EventSound::playSound and it succeeds but has m_channel == 0.
                            Except for "don't play" sounds - they return FMOD_OK and m_sound == 0
                        */
                        if (!oneshotsound->m_channel)
                        {
                            result = m_eventi->playSound(oneshotsound, elapsed_time);
                            if (result == FMOD_ERR_NOTREADY || result == FMOD_ERR_FILE_DISKEJECTED)
                            {
                                result = FMOD_OK;
                            }
                            if ((result != FMOD_OK) && (result != FMOD_ERR_TOOMANYCHANNELS))
                            {
                                return result;
                            }

                            if (oneshotsound->m_channel)
                            {
                                bool paused;
                                result = oneshotsound->m_channel->getPaused(&paused);
                                if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
                                {
                                    return result;
                                }

                                if (paused)
                                {
                                    if(software)
                                    {
                                        if(sound->isWaitPrevious() && layer_end != 0)
                                        {
                                            FMOD_UINT64P tmp;
                                            tmp.mValue  = layer_end;
                                            tmp.mValue += sound->m_def->m_sounddef->m_def->calculateTriggerDelay();
                                            CHECK_RESULT(sound->m_channel->setDelay(
                                                                    FMOD_DELAYTYPE_DSPCLOCK_START,
                                                                    tmp.mHi, tmp.mLo));

                                            sound->m_previous_sound = latest_sound;
                                        }
                                        else if(m_eventi->isSampleAccurate())
                                        {
                                            FMOD_UINT64P tmp;
                                            CHECK_RESULT(g_eventsystemi->m_system->getDSPClock(
                                                                                &tmp.mHi, &tmp.mLo));

                                            unsigned int blocksize;
                                            CHECK_RESULT(g_eventsystemi->m_system->getDSPBufferSize(
                                                                                &blocksize, 0));

                                            tmp.mValue += blocksize * 2;
                                            tmp.mValue += sound->m_def->m_sounddef->m_def->calculateTriggerDelay();

                                            CHECK_RESULT(sound->m_channel->setDelay(
                                                                    FMOD_DELAYTYPE_DSPCLOCK_START,
                                                                    tmp.mHi, tmp.mLo));
                                        }
                                    }

                                    result = oneshotsound->m_channel->setPaused(false);
                                    if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
                                    {
                                        return result;
                                    }
                                }
                            }
                        }
                        else
                        {
                            result = updateSound(oneshotsound, updateflags, &reschedule_sounds);
                            if ((result == FMOD_ERR_INVALID_HANDLE) || (result == FMOD_ERR_CHANNEL_STOLEN) || (result == FMOD_ERR_INVALID_PARAM))
                            {
                                deletesound = true;
                            }
                            else if (result != FMOD_OK)
                            {
                                return result;
                            }

                            if (!deletesound)
                            {
                                result = oneshotsound->m_channel->isPlaying(&isplaying);
                                if ((result == FMOD_ERR_INVALID_HANDLE) || (result == FMOD_ERR_CHANNEL_STOLEN))
                                {
                                    isplaying = false;
                                }
                                else if (result != FMOD_OK)
                                {
                                    return result;
                                }
                                deletesound = !isplaying;
                            }

                            if (!deletesound && oneshotsound != earliest_sound)
                            {
                                // this is not the earliest playing sound, so we may need to cancel it
                                bool on_sound = true;

                                if (EventParameterI *parameteri = sound->m_layer->m_controlparameter)
                                {
                                    CHECK_RESULT(parameteri->onInterval(sound->m_def->m_x,
                                                                        sound->m_def->m_width,
                                                                        &on_sound));
                                }

                                if (!on_sound)
                                {
                                    // cancel sounds that are scheduled to start in the future
                                    FMOD_UINT64P tmp;
                                    result = oneshotsound->m_channel->getDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                                                               &tmp.mHi, &tmp.mLo);
                                    if (result == FMOD_OK)
                                    {
                                        FMOD_UINT64P current_time;
                                        CHECK_RESULT(g_eventsystemi->m_system->getDSPClock(&current_time.mHi,
                                                                                           &current_time.mLo));

                                        unsigned int blocksize;
                                        CHECK_RESULT(g_eventsystemi->m_system->getDSPBufferSize(
                                                                            &blocksize, 0));

                                        current_time.mValue += blocksize * 2;

                                        if(tmp.mValue > current_time.mValue)
                                        {
                                            // cancel this sound
                                            deletesound = true;
                                            reschedule_sounds = true;
                                        }
                                    }
                                }
                            }

                            if (!deletesound && !software)
                            {
                                bool paused = false;
                                CHECK_RESULT(oneshotsound->m_channel->getPaused(&paused));
                                if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
                                {
                                    return result;
                                }

                                if (paused)
                                {
                                    if (oneshotsound->m_flags & EVENTSOUND_FLAGS_JUST_PLAYED)
                                    {
                                        oneshotsound->m_flags &= ~EVENTSOUND_FLAGS_JUST_PLAYED;
                                    }
                                    else
                                    {
                                        oneshotsound->m_triggerdelay_timer -= elapsed_time;
                                    }

                                    if (oneshotsound->m_triggerdelay_timer <= 0)
                                    {
                                        result = oneshotsound->m_channel->setPaused(false);
                                        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
                                        {
                                            return result;
                                        }
                                    }
                                }
                            }

                            if (deletesound)
                            {
                                if (m_eventi->get_eventcallback())
                                {
                                    EventSound *s = oneshotsound->m_parentsound ? oneshotsound->m_parentsound : oneshotsound;
                                    m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_END, s->m_def->m_sounddef->m_name, (void *)((FMOD_SINT_NATIVE)s->m_lastentryindex));
                                }

                                oneshotsound->m_flags &= ~EVENTSOUND_FLAGS_ONESHOTINUSE;
                                oneshotsound->unload();
                                sound->m_spawn_current--;
                            }
                            else
                            {
                                oneshotsplaying = true;
                                oneshotevent_stillplaying = true;
                            }
                        }

                        oneshotevent_stillplaying = true;
                    }
                }
            }
        }

        if(reschedule_sounds && m_eventi->isSampleAccurate())
        {
            CHECK_RESULT(layer->rescheduleSounds());
        }
    }

    m_eventi->set_flags(m_eventi->get_flags() & ~EVENT_FLAGS_ONESHOTSPLAYING);
    m_eventi->set_flags(m_eventi->get_flags() | (oneshotsplaying ? EVENT_FLAGS_ONESHOTSPLAYING : 0));

    /*
        Reset only those update flags that were set at the start of this function (i.e. not ones that may have
        been set when we were halfway through it)
    */
    m_eventi->set_flags(m_eventi->get_flags() & ~updateflags);

    if ((m_eventi->get_flags() & EVENT_FLAGS_ONESHOT) && !oneshotevent_stillplaying && !(m_eventi->get_flags() & EVENT_FLAGS_LOADING) && allsoundsready)
    {
        bool stopevent = true;

        for (LinkedListNode *node = get_parameterhead()->getNext(); node != get_parameterhead(); node = node->getNext())
        {
            EventParameterI *parameteri = (EventParameterI *)node;

            if (parameteri->m_def->m_flags & EVENTPARAMETERDEF_FLAGS_KEYOFF_ON_SILENCE)
            {
                /*
                    Call keyOff() if there are more sustainpoints we haven't hit yet
                */
                for (int i=0; i < parameteri->m_def->m_numsustainpoints; i++)
                {
                    if (parameteri->m_def->m_sustainpoint[i] > parameteri->m_value)
                    {
                        parameteri->keyOff();
                        stopevent = false;
                        break;
                    }
                }
            }
        }

        if (stopevent)
        {
            m_eventi->stop(true);
        }
    }
    else if ((m_eventi->get_flags() & EVENT_FLAGS_PARAMSTOP_PENDING) &&
             !(m_eventi->get_flags() & EVENT_FLAGS_ONESHOTSPLAYING) &&
             !(m_eventi->get_flags() & EVENT_FLAGS_FADINGOUT) && !oneshotevent_stillplaying)
    {
        m_eventi->stop();
        m_eventi->set_flags(m_eventi->get_flags() & ~EVENT_FLAGS_PARAMSTOP_PENDING);
    }
    else if (m_eventi->get_flags() & EVENT_FLAGS_FAILED_MAXSTREAMS)
    {
        m_eventi->stop();
        m_eventi->set_flags(m_eventi->get_flags() & ~EVENT_FLAGS_FAILED_MAXSTREAMS);
        return FMOD_ERR_EVENT_MAXSTREAMS;
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::updateSound(EventSound *sound, unsigned int updateflags, bool *freq_changed, bool forceupdatereverb)
{
    FMOD_RESULT result;
    float       v, pan, speaker_spread, panlevel, distance_filter_center_freq;
    bool        auto_distance_filtering;
    float       final_freq, envelope_pitch, sounddef_pitch, sounddefault_freq;
    float       final_volume, sound_volume, envelope_volume, sounddef_volume, sounddefault_volume;
	float       channel_levels[FMOD_CHANNEL_MAXINPUTCHANNELS];
	float		speaker_levels[FMOD_SPEAKER_MAX], surroundpan_levels[FMOD_SPEAKER_MAX];
    int         i;
#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
    int         reverbwetlevel_mb = dBToReverbLevel(m_eventi->get_reverbwetlevel_db());
    int         reverbdrylevel_mb = dBToReverbLevel(m_eventi->get_reverbdrylevel_db());
#else
    int         reverbwetlevel_mb = dBToReverbLevel(0.0f);
    int         reverbdrylevel_mb = dBToReverbLevel(0.0f);
#endif
    bool        updatepan = false, channel_levels_changed = false, updatereverb = forceupdatereverb;
	bool		speaker_levels_changed = false, surroundpan_levels_changed = false;
    float       envelope_occlusion_direct = 0.0f;
    float       envelope_occlusion_reverb = 0.0f;
    bool        occlusionchanged = false;
    LinkedListNode *node;
    EventSoundDef  *def = sound->m_def;

    sound_volume    = def->m_volume;
    sounddef_volume = sound->m_sounddefvolume;
    envelope_volume = 1.0f;
    sounddef_pitch  = sound->m_sounddefpitch;
    envelope_pitch  = 1.0f;

    for (i = 0; i < FMOD_CHANNEL_MAXINPUTCHANNELS; ++i)
    {
        channel_levels[i] = 1.0f;
    }
	for (i = 0; i < FMOD_SPEAKER_MAX; i++)
	{
		speaker_levels[i] = 1.0f;
	}

    if (sound->m_sound)
    {
        result = sound->m_sound->getDefaults(&sounddefault_freq, 0, 0, 0);

        /*
            These are screwed because of mixups in FSB FMOD3 -> FMOD4 translation so just set them to something
            sane here. They're never used anyway.
        */
        pan = 0.0f;
        sounddefault_volume = 1.0f;
    }
    else if (sound->m_dsp)
    {
        result = sound->m_dsp->getDefaults(&sounddefault_freq, &sounddefault_volume, &pan, 0);
    }
    else
    {
        /*
            It's virtual?
        */
        return FMOD_OK;
    }
    if (result != FMOD_OK)
    {
        return result;
    }

    for (node = sound->m_layer->m_envelopehead.getNext(); node != &sound->m_layer->m_envelopehead; node = node->getNext())
    {
        EventEnvelope *envelope = (EventEnvelope *)node;
        unsigned int flags = envelope->m_def->m_flags;
		unsigned int exflags = envelope->m_def->m_exflags;

        if (flags & EVENTENVELOPEDEF_FLAGS_VOLUME)
        {
            if (!(flags & EVENTENVELOPEDEF_FLAGS_MUTE))
            {
                CHECK_RESULT(envelope->m_def->getValue(envelope->m_parameteri->m_value, &v));
                float sival = std2si_lin(v, 0.0f, 1.0f);
                envelope_volume *= sival;
            }
        }
        else if (flags & EVENTENVELOPEDEF_FLAGS_PITCH)
        {
            if (!(flags & EVENTENVELOPEDEF_FLAGS_MUTE))
            {
                CHECK_RESULT(envelope->m_def->getValue(envelope->m_parameteri->m_value, &v));
                envelope_pitch *= FMOD_EXP2((v * (PITCH_ENVELOPE_OCTAVE_RANGE * 2.0f)) - PITCH_ENVELOPE_OCTAVE_RANGE);
            }
        }
        else if (flags & EVENTENVELOPEDEF_FLAGS_OCCLUSION)
        {
            if (!(flags & EVENTENVELOPEDEF_FLAGS_MUTE))
            {
                float v;

                CHECK_RESULT(envelope->m_def->getValue(envelope->m_parameteri->m_value, &v));

                if(envelope->m_def->m_dsp_paramindex == 0)
                {
                   envelope_occlusion_direct = v;
                   occlusionchanged = true;
                }
                else if(envelope->m_def->m_dsp_paramindex == 1)
                {
                   envelope_occlusion_reverb = v;
                   occlusionchanged = true;
                }
            }
        }
        else if (flags & EVENTENVELOPEDEF_FLAGS_CHANNELMIX_MASK)
        {
            if (!(flags & EVENTENVELOPEDEF_FLAGS_MUTE))
            {
                CHECK_RESULT(envelope->m_def->getValue(envelope->m_parameteri->m_value, &v));

                for(int i = 0; i < FMOD_CHANNEL_MAXINPUTCHANNELS; ++i)
                {
                    if(flags & (EVENTENVELOPEDEF_FLAGS_CHANNELMIX_CH0 << i))
                    {
                        channel_levels[i] *= v;
                    }
                }

                channel_levels_changed = true;
            }
        }
		if (exflags & EVENTENVELOPEDEF_EXFLAGS_SPEAKER_MASK)
		{
			if (!(flags & EVENTENVELOPEDEF_FLAGS_MUTE))
            {
				CHECK_RESULT(envelope->m_def->getValue(envelope->m_parameteri->m_value, &v));

				for(int i = 0; i < FMOD_SPEAKER_MAX; ++i)
                {
                    if(exflags & (EVENTENVELOPEDEF_EXFLAGS_SPEAKER_SP0 << i))
                    {
                        speaker_levels[i] *= v;
                    }
                }

                speaker_levels_changed = true;
			}
		}
	}

    if (occlusionchanged)
    {
        CHECK_RESULT(sound->m_channel->set3DOcclusion(envelope_occlusion_direct,
                                                      envelope_occlusion_reverb));
    }

    if(channel_levels_changed)
    {
        CHECK_RESULT(sound->m_channel->setInputChannelMix(channel_levels, FMOD_CHANNEL_MAXINPUTCHANNELS));
    }

    EventEnvelope *envelope_speakerspread = sound->m_layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_SPEAKERSPREAD);
    if (envelope_speakerspread && !(envelope_speakerspread->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE))
    {
        CHECK_RESULT(result = envelope_speakerspread->m_def->getValue(envelope_speakerspread->m_parameteri->m_value, &v));
        float sival = std2si_lin(v, 0.0f, 360.0f);
        speaker_spread = sival;
    }
    else
    {
#ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
        speaker_spread = m_eventi->get_speakerspread();
#else
        speaker_spread = 0.0f;
#endif
    }

    EventEnvelope *envelope_reverbbalance = sound->m_layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_REVERBBALANCE);
    EventEnvelope *envelope_reverblevel   = sound->m_layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_REVERBLEVEL);

    if (envelope_reverbbalance && !(envelope_reverbbalance->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE))
    {
        EventEnvelope *env;

        /*
            Wet envelope
        */
        env    = envelope_reverbbalance;
        //if (env->m_flags & EVENTPARAMETER_FLAGS_UPDATED)
        {
            env->m_flags &= ~EVENTPARAMETER_FLAGS_UPDATED;

            CHECK_RESULT(env->m_def->getValue(env->m_parameteri->m_value, &v));

            if(v > 0.0f)
            {
                reverbwetlevel_mb += (int)(2000.0f * FMOD_LOG10(v) + 0.5f); // std2si_lin(v, ...); unsuitable
            }
            else
            {
                reverbwetlevel_mb += -10000;
            }

            updatereverb = true;
        }

        /*
            Dry envelope
        */
        env  = (EventEnvelope *)env->getNext();
        //if (env->m_flags & EVENTPARAMETER_FLAGS_UPDATED)
        {
            env->m_flags &= ~EVENTPARAMETER_FLAGS_UPDATED;

            if(env != envelope_reverbbalance && env != 0)
            {
                CHECK_RESULT(env->m_def->getValue(env->m_parameteri->m_value, &v));

                if(v > 0.0f)
                {
                    reverbdrylevel_mb += (int)(2000.0f * FMOD_LOG10(v) + 0.5f); 
                }
                else
                {
                    reverbdrylevel_mb += -10000;
                }
            }

            updatereverb = true;
        }
    }

    if (envelope_reverblevel && !(envelope_reverblevel->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE))
    {
        EventEnvelope *env;

        /*
            Wet envelope
        */
        env = envelope_reverblevel;
        //if (env->m_flags & EVENTPARAMETER_FLAGS_UPDATED)
        {
            env->m_flags &= ~EVENTPARAMETER_FLAGS_UPDATED;

            result = env->m_def->getValue(env->m_parameteri->m_value, &v);
            if (result != FMOD_OK)
            {
                return result;
            }
            if(v > 0.0f)
            {
                reverbwetlevel_mb += (int)(2000.0f * FMOD_LOG10(v) + 0.5f); // std2si_lin(v, ...); unsuitable
            }
            else
            {
                reverbwetlevel_mb += -10000;
            }

            updatereverb = true;
        }
    }

#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
    panlevel = m_eventi->get_3dpanlevel();
#else
    panlevel = 1.0f;
#endif

    EventEnvelope *envelope_3dpanlevel = sound->m_layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_3DPANLEVEL);
    if (envelope_3dpanlevel && !(envelope_3dpanlevel->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE))
    {
        CHECK_RESULT(envelope_3dpanlevel->m_def->getValue(envelope_3dpanlevel->m_parameteri->m_value, &v));
        panlevel *= v;   //  std2si_lin(v, ...) unnecessary here
    }

    EventEnvelope *envelope_pan = sound->m_layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_PAN);
    if (envelope_pan && !(envelope_pan->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE))
    {
        CHECK_RESULT(envelope_pan->m_def->getValue(envelope_pan->m_parameteri->m_value, &v));
        float sival = std2si_lin(1.0f-v, -1.0f, 1.0f); // ((1.0f - v) * 2.0f) - 1.0f;
        pan =   sival; 
        updatepan = true;
    }

    EventEnvelope *envelope_surroundpan = sound->m_layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_SURROUNDPAN);
    if (envelope_surroundpan && !(envelope_surroundpan->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE) && (m_eventi->get_flags() & EVENT_FLAGS_PANMODE_SURROUND))
    {
        float lrpan, fbpan, lfe;
        EventEnvelope *env;
        FMOD_SPEAKERMODE speakermode;
        bool disablecenter;
        
        env = envelope_surroundpan;
        CHECK_RESULT(env->m_def->getValue(env->m_parameteri->m_value, &lrpan));

        float sival = std2si_lin(lrpan, -1.0f, 1.0f);  // (lrpan * 2.0f) - 1.0f;
        lrpan  = sival;

        env = (EventEnvelope *)env->getNext();
        CHECK_RESULT(env->m_def->getValue(env->m_parameteri->m_value, &fbpan));

        sival = std2si_lin(fbpan, -1.0f, 1.0f); // (fbpan * 2.0f) - 1.0f;
        fbpan  = sival; 

        env    = (EventEnvelope *)env->getNext();
        CHECK_RESULT(env->m_def->getValue(env->m_parameteri->m_value, &lfe));
        // lfe  = std2si_lin(lfe, 0.0f, 1.0f); unnecessary here

        CHECK_RESULT(g_eventsystemi->m_system->getSpeakerMode(&speakermode));
        
        disablecenter = envelope_surroundpan->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_SURROUNDPAN_DISABLECENTER ? true : false;
        
        SurroundMode surroundmode = (speakermode == FMOD_SPEAKERMODE_7POINT1) ? (disablecenter ? kPAN_MODE_6_1 : kPAN_MODE_7_1) : (disablecenter ? kPAN_MODE_4_1 : kPAN_MODE_5_1);

        FMOD_memcpy(surroundpan_levels, m_eventi->get_speakerlevels(), sizeof(float) * FMOD_SPEAKER_MAX);
        
        calculateSpeakerMixXY(lrpan, fbpan, lfe, surroundmode, surroundpan_levels);

        //AJS dirty flag?
		surroundpan_levels_changed = true;
    }

	if (speaker_levels_changed || surroundpan_levels_changed)
	{
		float final_levels[FMOD_SPEAKER_MAX];
		float *levels_ptr;
		if (speaker_levels_changed && surroundpan_levels_changed)
		{
			for (int i = 0; i < FMOD_SPEAKER_MAX; i++)
			{
				final_levels[i] = speaker_levels[i] * surroundpan_levels[i];
			}
			levels_ptr = (float*)final_levels;
		}
		else if (speaker_levels_changed)
		{
			levels_ptr = (float*)speaker_levels;
		}
		else
		{
			levels_ptr = (float*)surroundpan_levels;
		}

		result = sound->m_channel->setSpeakerMix(levels_ptr[FMOD_SPEAKER_FRONT_LEFT],
                                                 levels_ptr[FMOD_SPEAKER_FRONT_RIGHT],
                                                 levels_ptr[FMOD_SPEAKER_FRONT_CENTER],
                                                 levels_ptr[FMOD_SPEAKER_LOW_FREQUENCY],
                                                 levels_ptr[FMOD_SPEAKER_BACK_LEFT],
                                                 levels_ptr[FMOD_SPEAKER_BACK_RIGHT],
                                                 levels_ptr[FMOD_SPEAKER_SIDE_LEFT],
                                                 levels_ptr[FMOD_SPEAKER_SIDE_RIGHT]);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }
	}

#ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
    auto_distance_filtering = m_eventi->get_auto_distance_filtering();
    distance_filter_center_freq = m_eventi->get_distance_filter_center_freq();
#else
    auto_distance_filtering = true;
    distance_filter_center_freq = 0;
#endif

    /*
        Apply crossfade envelopes
    */
    if ((def->m_fadein > 0.0f) || (def->m_fadeout > 0.0f))
    {
        float t;
        FMOD_POINT point[4], dest;
        if (sound->m_layer->m_controlparameter && sound->m_layer->m_controlparameter->m_value < (def->m_x + (def->m_width * def->m_fadein)))
        {
            t = sound->m_layer->m_controlparameter->m_value - def->m_x;
            if (t < 0.0f)
            {
                t = 0.0f;
            }
            else
            {
                t /= (def->m_width * def->m_fadein);
            }

            unsigned int fadeintype = (def->m_flags & EVENTSOUNDDEF_MASK_FADEIN_TYPE) >> EVENTSOUNDDEF_SHIFT_FADEIN_TYPE;

            switch (fadeintype)
            {
                case CROSSFADE_LINEAR:
                    sound_volume = t * def->m_volume;
                    break;
                case CROSSFADE_RAISED:
                    sound_volume = (FMOD_SQRT(t)) * def->m_volume;
                    break;
                case CROSSFADE_POWER_N0_5_MID:
                    sound_volume = (1.0f - (FMOD_POW(361.0f, 1.0f-t) - 1.0f) / 360.0f) * def->m_volume;
                    break;
                case CROSSFADE_POWER_N3_MID:
                    sound_volume = (1.0f - (FMOD_POW(5.82843f, 1.0f-t) - 1.0f) / 4.82843f) * def->m_volume;
                    break;
                case CROSSFADE_POWER_N4_5_MID:
                    sound_volume = (1.0f - (FMOD_POW(2.15127f, 1.0f-t)-1.0f) / 1.15127f) * def->m_volume;
                    break;
                case CROSSFADE_POWER_LATEN3:
                    sound_volume = (1.0f - (FMOD_POW(1.4515f, 1.0f-t)-1.0f) / 0.4515f) * def->m_volume;
                    break;
                case CROSSFADE_POWER_EARLYN3:
                    sound_volume = (1.0f - (FMOD_POW(31.9961f, 1.0f-t)-1.0f) / 30.9961f) * def->m_volume;
                    break;

                case CROSSFADE_BEZIER:
                default:
                    point[0].x = 0.0f; point[0].y = 1.0f;
                    point[3].x = 1.0f; point[3].y = 1.0f - def->m_volume;
                    point[1].x = 1.0f; point[1].y = 1.0f;
                    point[2].x = 0.0f; point[2].y = 1.0f - def->m_volume;

                    FMOD_Bezier(&dest, point, t);
                    sound_volume = 1.0f - dest.y;
                    break;
            }

//AJS            _ASSERT(FMOD_CHECKFLOAT(sound_volume) == FMOD_OK);
        }
        else if (def->m_fadeout && sound->m_layer->m_controlparameter && (sound->m_layer->m_controlparameter->m_value > (def->m_x + def->m_width - (def->m_width * def->m_fadeout))))
        {
            t = sound->m_layer->m_controlparameter->m_value - ((def->m_x + def->m_width) - (def->m_width * def->m_fadeout));
            if (t > (def->m_width * def->m_fadeout))
            {
                t = 1.0f;
            }
            else
            {
                t /= (def->m_width * def->m_fadeout);
            }

            unsigned int fadeouttype = (def->m_flags & EVENTSOUNDDEF_MASK_FADEOUT_TYPE) >> EVENTSOUNDDEF_SHIFT_FADEOUT_TYPE;

            switch(fadeouttype)
            {
                case CROSSFADE_LINEAR:
                    sound_volume = (1.0f - t) * def->m_volume;
                    break;
                case CROSSFADE_RAISED:
                    sound_volume = (FMOD_SQRT(1.0f - t)) * def->m_volume;
                    break;
                case CROSSFADE_POWER_N0_5_MID:
                    sound_volume = (1.0f - (FMOD_POW(361.0f, t) - 1.0f) / 360.0f) * def->m_volume;
                    break;
                case CROSSFADE_POWER_N3_MID:
                    sound_volume = (1.0f - (FMOD_POW(5.82843f, t) - 1.0f) / 4.82843f) * def->m_volume;
                    break;
                case CROSSFADE_POWER_N4_5_MID:
                    sound_volume = (1.0f - (FMOD_POW(2.15127f, t) - 1.0f) / 1.15127f) * def->m_volume;
                    break;
                case CROSSFADE_POWER_LATEN3:
                    sound_volume = (1.0f - (FMOD_POW(31.9961f, t)-1.0f) / 30.9961f) * def->m_volume;
                    break;
                case CROSSFADE_POWER_EARLYN3:
                    sound_volume = (1.0f - (FMOD_POW(1.4515f, t)-1.0f) / 0.4515f) * def->m_volume;
                    break;
                case CROSSFADE_BEZIER:
                default:
                    point[0].x = 0.0f; point[0].y = 1.0f - def->m_volume;
                    point[3].x = 1.0f; point[3].y = 1.0f;
                    point[1].x = 1.0f; point[1].y = 1.0f - def->m_volume;
                    point[2].x = 0.0f; point[2].y = 1.0f;

                    FMOD_Bezier(&dest, point, t);
                    sound_volume = 1.0f - dest.y;
                    break;
            }

//AJS            _ASSERT(FMOD_CHECKFLOAT(sound_volume) == FMOD_OK);
        }
    }

    /*
        Apply all the volumes
    */
    final_volume = ((sound_volume * envelope_volume) * sounddef_volume) * sounddefault_volume;
    if (g_eventsystemi->getMute())
    {
        final_volume = 0.0f;
    }

    /*
        Apply all pitches
    */
    final_freq = sounddefault_freq * sounddef_pitch * envelope_pitch;
    if (def->m_flags & EVENTSOUNDDEF_FLAGS_AUTOPITCHENABLED)
    {
        float autopitchreference = def->m_autopitchreference;
        // default to no effect
        float param_val = autopitchreference;

        unsigned int pitch_param = def->m_flags & EVENTSOUNDDEF_MASK_AUTOPITCHPARAM;

        if ((pitch_param == EVENTSOUNDDEF_FLAGS_AUTOPITCHPARAM_PRIMARY) && m_eventi->get_primary_parameteri())
        {
            param_val = m_eventi->get_primary_parameteri()->m_value;
        }
        else if ((pitch_param == EVENTSOUNDDEF_FLAGS_AUTOPITCHPARAM_CONTROL) && sound->m_layer->m_controlparameter)
        {
            param_val = sound->m_layer->m_controlparameter->m_value;
        }

        if (autopitchreference == 0.0f)
        {
            autopitchreference = 0.00000001f;
        }

        final_freq *= (def->m_autopitchatzero + ((param_val / autopitchreference) * (1.0f - def->m_autopitchatzero)));
        if (final_freq < 0.0f)
        {
            final_freq = 0.0f;
        }
    }
    final_freq += def->m_finetune;

/*AJS
    _ASSERT(FMOD_CHECKFLOAT(final_volume) == FMOD_OK);
    _ASSERT(FMOD_CHECKFLOAT(final_freq) == FMOD_OK);
    _ASSERT(FMOD_CHECKFLOAT(pan) == FMOD_OK);
AJS*/

    if (sound->m_channel != sound->m_last_channel)
    {
        sound->m_last_volume  = -666.0f;
        sound->m_last_freq    = -666.0f;
        sound->m_last_pan     = -666.0f;
        sound->m_last_channel = sound->m_channel;
        freq_changed          = 0; // so we don't set it incorrectly below
    }

    if (final_volume != sound->m_last_volume)
    {
        result = sound->m_channel->setVolume(final_volume);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }
        sound->m_last_volume = final_volume;
    }

    if (final_freq != sound->m_last_freq)
    {
        result = sound->m_channel->setFrequency(final_freq);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }
        sound->m_last_freq = final_freq;
        if(freq_changed)
        {
            *freq_changed = true;
        }
    }

    if ((m_eventi->get_mode() & FMOD_2D) && updatepan)
    {
        result = sound->m_channel->setPan(pan);
        if ((result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_FORMAT) && (result != FMOD_ERR_NEEDS2D))
        {
            return result;
        }
        sound->m_last_pan = pan;
    }

    if (updatereverb)
    {
        FMOD_REVERB_CHANNELPROPERTIES prop;
        FMOD::DSP *dsp = 0;

        reverbwetlevel_mb = FMOD_MAX(-10000, reverbwetlevel_mb);
        reverbdrylevel_mb = FMOD_MAX(-10000, reverbdrylevel_mb);

        if (m_eventi->get_flags() & EVENT_FLAGS_USESDSP && m_eventi->get_exflags() & EVENT_EXFLAGS_EFFECTS_AFFECT_REVERB)
        {            
            sound->m_layer->m_channelgroup->getDSPHead(&dsp);    
        }

        FMOD_memset(&prop, 0, sizeof(FMOD_REVERB_CHANNELPROPERTIES));

        if (m_eventi->get_reverbproperties())
        {
            int instance;
            for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
            {         
                prop.Room            = reverbwetlevel_mb;
                prop.Direct          = reverbdrylevel_mb;
                prop.Room           += m_eventi->get_reverbproperties()[instance].Room;
                prop.Direct         += m_eventi->get_reverbproperties()[instance].Direct;
                prop.Flags           = m_eventi->get_reverbproperties()[instance].Flags;
                if (!m_eventi->get_reverbproperties()[instance].ConnectionPoint)
                {
                    m_eventi->get_reverbproperties()[instance].ConnectionPoint = (FMOD_DSP *)dsp;
                }
                prop.ConnectionPoint = m_eventi->get_reverbproperties()[instance].ConnectionPoint;

                result = sound->m_channel->setReverbProperties(&prop);
                if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED && result != FMOD_ERR_REVERB_INSTANCE)
                {
                    return result;
                }
            }
        }
        else
        {
            result = sound->m_channel->getReverbProperties(&prop);

            prop.Room   = reverbwetlevel_mb;
            prop.Direct = reverbdrylevel_mb;
            prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE0 |
                          FMOD_REVERB_CHANNELFLAGS_INSTANCE1 |
                          FMOD_REVERB_CHANNELFLAGS_INSTANCE2 |
                          FMOD_REVERB_CHANNELFLAGS_INSTANCE3; 
            prop.ConnectionPoint = (FMOD_DSP *)dsp;

            result = sound->m_channel->setReverbProperties(&prop);
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED && result != FMOD_ERR_REVERB_INSTANCE)
            {
                return result;
            }
        }
    }

    FMOD_MODE channelmode;
    result = sound->m_channel->getMode(&channelmode);
    if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
    {
        return result;
    }

    if (m_eventi->get_mode() & FMOD_3D)
    {
        result = sound->m_channel->set3DSpread(speaker_spread);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }

        result = sound->m_channel->set3DPanLevel(panlevel);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }

        result = sound->m_channel->set3DDistanceFilter(!auto_distance_filtering, 0, distance_filter_center_freq);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }
    }

#ifdef FMOD_EVENT_SUPPORT_CONES
    if ((m_eventi->get_mode() & FMOD_3D) && (updateflags & EVENT_FLAGS_UPDATE_CONES))
    {
        result = sound->m_channel->set3DConeSettings(m_eventi->get_cone_inside_angle(), m_eventi->get_cone_outside_angle(), m_eventi->get_cone_outside_volume());
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }
    }
#endif

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::createDSPNetwork()
{
    FMOD_RESULT result;

    for (LinkedListNode *node = get_layerhead()->getNext(); node != get_layerhead(); node = node->getNext())
    {
        EventLayer *layer = (EventLayer *)node;

        result = layer->createDSPNetwork(m_eventi->get_channelgroup());
        if (result != FMOD_OK)
        {
            return result;
        }

        if (layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_SURROUNDPAN))
        {
            m_eventi->set_flags(m_eventi->get_flags() | EVENT_FLAGS_PANMODE_SURROUND);
        } 
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::releaseDSPNetwork()
{
    FMOD_RESULT result;

    for (LinkedListNode *node = get_layerhead()->getNext(); node != get_layerhead(); node = node->getNext())
    {
        EventLayer *layer = (EventLayer *)node;

        result = layer->releaseDSPNetwork();
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::createStreams(FMOD_EVENT_MODE eventmode)
{
    FMOD_RESULT result;

    for (int i=0; i < m_eventi->get_original()->get_numsoundbanks(); i++)
    {
        SoundBank *soundbank = m_eventi->get_original()->get_soundbank()[i];

        if ((soundbank->m_mode & FMOD_CREATESTREAM) && !m_eventi->getBankLoaded(i))
        {
            int numsoundbankrefs_sw = m_eventi->get_original()->get_numsoundbankrefs()[i] & 0xffff;
            int numsoundbankrefs_hw = (m_eventi->get_original()->get_numsoundbankrefs()[i] >> 16) & 0xffff;

            for (int j=0; j < (numsoundbankrefs_sw + numsoundbankrefs_hw); j++)
            {
                bool      usesoftware = (j < numsoundbankrefs_sw) || (m_eventi->get_flags() & EVENT_FLAGS_FORCESOFTWARE);
                FMOD_MODE mode        = (FMOD_MODE)(m_eventi->get_mode() | (usesoftware ? FMOD_SOFTWARE : FMOD_HARDWARE));

                result = soundbank->createStreamInstance(mode, eventmode, m_eventi, m_eventi->get_eventgroupi());
                if (result != FMOD_OK)
                {
                    return result;
                }
            }

            m_eventi->setBankLoaded(i, true);
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::startEffects(bool start)
{
    FMOD_RESULT     result;
    LinkedListNode *node;
    FMOD::DSP      *dsp;

    for (node = get_layerhead()->getNext(); node != get_layerhead(); node = node->getNext())
    {
        EventLayer *layer = (EventLayer *)node;

        result = layer->startEffects(start);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    if (!start)
    {
        result = m_eventi->get_channelgroup()->getDSPHead(&dsp);
        if (result == FMOD_OK && dsp)
        {
            dsp->disconnectAll(false, true);
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::stop()
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode, *parameternode;

    result = startEffects(false);
    if (result != FMOD_OK)
    {
        return result;
    }

    /*
        Unload all sounds in the event
    */
    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound *sound = (EventSound *)soundnode;

            if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF || sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
            {
                if (sound->m_channel && m_eventi->get_eventcallback())
                {
                    m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_END, sound->m_def->m_sounddef->m_name, (void *)((FMOD_SINT_NATIVE)sound->m_lastentryindex));
                }

                result = sound->unload();
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
            else
            {
                for (LinkedListNode *oneshotsoundnode = sound->m_oneshothead.getNext(); oneshotsoundnode != &sound->m_oneshothead; oneshotsoundnode = oneshotsoundnode->getNext())
                {
                    EventSound *oneshotsound = (EventSound *)oneshotsoundnode;

                    result = oneshotsound->unload();
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    oneshotsound->m_flags &= ~EVENTSOUND_FLAGS_ONESHOTINUSE;
                }

                sound->m_spawn_current = 0;
            }
        }
    }

    /*
        Flag parameters to reset next start
    */
    for (parameternode = get_parameterhead()->getNext(); parameternode != get_parameterhead(); parameternode = parameternode->getNext())
    {
        ((EventParameterI *)parameternode)->m_flags &= ~EVENTPARAMETER_FLAGS_DONTRESET;
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::buildSoundBankList()
{
    int             i, j, bankindex, entryindex, num_unique_sounddefs = 0, num_unique_banks = 0, max_sounddefs = 0, max_banks;
    SoundBank     **bank_array;
    int            *bankrefcnt_array;
    SoundDef      **sounddef_array       = 0;
    int            *sounddefrefcnt_array = 0;
    int           **bankentry_array      = 0;
    LinkedListNode *layer_node, *sound_node;
    EventProjectI  *project;

    CHECK_RESULT(m_eventi->getProject(&project));
    max_banks        = project->m_soundbankhead.count();
    bank_array       = (SoundBank **)FMOD_alloca(sizeof(SoundBank *) * max_banks);
    bankrefcnt_array = (int *)FMOD_alloca(sizeof(int) * max_banks);

    FMOD_memset(bankrefcnt_array, 0, sizeof(int) * max_banks);
    FMOD_memset(bank_array, 0, sizeof(SoundBank *) * max_banks);

    /*
        Count how many SoundDefs there are
    */
    for (layer_node = get_layerhead()->getNext(); layer_node != get_layerhead(); layer_node = layer_node->getNext())
    {
        max_sounddefs += ((EventLayer *)layer_node)->m_soundhead.count();
    }

    sounddef_array = (SoundDef **)FMOD_alloca(sizeof(SoundDef *) * max_sounddefs);
    FMOD_memset(sounddef_array, 0, sizeof(SoundDef *) * max_sounddefs);

    sounddefrefcnt_array = (int *)FMOD_alloca(sizeof(int) * max_sounddefs);
    FMOD_memset(sounddefrefcnt_array, 0, sizeof(int) * max_sounddefs);

    /*
        Make an array of unique SoundDefs and a count of how many references there are to them
    */
    for (layer_node = get_layerhead()->getNext(); layer_node != get_layerhead(); layer_node = layer_node->getNext())
    {
        EventLayer *layer = (EventLayer *)layer_node;

        for (sound_node = layer->m_soundhead.getNext(); sound_node != &layer->m_soundhead; sound_node = sound_node->getNext())
        {
            SoundDef *sounddef = ((EventSound *)sound_node)->m_def->m_sounddef;

            for (i=0; i < max_sounddefs; i++)
            {
                if (sounddef_array[i] == sounddef)
                {
                    int sounddefref_sw = sounddefrefcnt_array[i] & 0xffff;
                    int sounddefref_hw = (sounddefrefcnt_array[i] >> 16) & 0xffff;

                    if (layer->m_flags & EVENTLAYER_FLAGS_USESSOFTWARE)
                    {
                        sounddefref_sw++;
                    }
                    else
                    {
                        sounddefref_hw++;
                    }

                    sounddefrefcnt_array[i] = (sounddefref_hw << 16) | (sounddefref_sw & 0xffff);

                    break;
                }
                else if (sounddef_array[i] == 0)
                {
                    int sounddefref_sw = 0;
                    int sounddefref_hw = 0;

                    sounddef_array[i] = sounddef;

                    if (layer->m_flags & EVENTLAYER_FLAGS_USESSOFTWARE)
                    {
                        sounddefref_sw++;
                    }
                    else
                    {
                        sounddefref_hw++;
                    }

                    sounddefrefcnt_array[i] = (sounddefref_hw << 16) | (sounddefref_sw & 0xffff);

                    num_unique_sounddefs++;
                    break;
                }
            }
        }
    }

    /*
        Make an array of unique source waveforms used by this event
    */
    if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER)
    {
        int numwaveforms = 0;

        /*
            Count how many waveforms in total
        */
        for (i=0; i < num_unique_sounddefs; i++)
        {
            SoundDef *sounddef = sounddef_array[i];

            for (entryindex = 0; entryindex < sounddef->m_numentries; entryindex++)
            {
                SoundDefEntry *entry = (SoundDefEntry *)(&sounddef->m_entry[entryindex]);

                if (entry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
                {
                    numwaveforms++;
                }
            }
        }

        /*
            Make an array of unique waveforms
        */
        int uniquewaveformcount = 0;
        char **waveformarray = (char **)FMOD_alloca(sizeof(char *) * numwaveforms);
        FMOD_memset(waveformarray, 0, sizeof(char *) * numwaveforms);

        for (i=0; i < num_unique_sounddefs; i++)
        {
            SoundDef *sounddef = sounddef_array[i];

            for (entryindex = 0; entryindex < sounddef->m_numentries; entryindex++)
            {
                SoundDefEntry *entry = (SoundDefEntry *)(&sounddef->m_entry[entryindex]);

                if (entry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
                {
                    SoundDefWaveform *waveform = (SoundDefWaveform *)entry;

                    for (int j=0; j < numwaveforms; j++)
                    {
                        if (!waveformarray[j])
                        {
                            waveformarray[j] = waveform->m_sourcefilename;
                            uniquewaveformcount++;
                            break;
                        }
                        else if (!FMOD_strcmp(waveformarray[j], waveform->m_sourcefilename))
                        {
                            break;
                        }
                    }
                }
            }
        }

        m_eventi->set_waveformcount(uniquewaveformcount);
        m_eventi->set_waveformarray((char **)EventSystem_Memory_Alloc(sizeof(char *) * (uniquewaveformcount + 1)));
        if (!m_eventi->get_waveformarray())
        {
            return FMOD_ERR_MEMORY;
        }
        FMOD_memcpy(m_eventi->get_waveformarray(), waveformarray, sizeof(char *) * uniquewaveformcount);
        m_eventi->get_waveformarray()[uniquewaveformcount] = 0;
    }


    /*
        Make an array of unique SoundBanks and a count of how many references there are to them
    */
    for (i=0; i < num_unique_sounddefs; i++)
    {
        SoundDef *sounddef = sounddef_array[i];

        for (entryindex = 0; entryindex < sounddef->m_numentries; entryindex++)
        {
            SoundDefEntry *entry = (SoundDefEntry *)(&sounddef->m_entry[entryindex]);

            if (entry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
            {
                SoundDefWaveform *waveform = (SoundDefWaveform *)entry;

                for (bankindex = 0; bankindex < max_banks; bankindex++)
                {
                    if (bank_array[bankindex] == waveform->m_soundbank)
                    {
                        int bankref_sw        = bankrefcnt_array[bankindex] & 0xffff;
                        int bankref_hw        = (bankrefcnt_array[bankindex] >> 16) & 0xffff;
                        int sounddefrefref_sw = sounddefrefcnt_array[i] & 0xffff;
                        int sounddefrefref_hw = (sounddefrefcnt_array[i] >> 16) & 0xffff;

                        bankrefcnt_array[bankindex] = ((bankref_hw + sounddefrefref_hw) << 16) | ((bankref_sw + sounddefrefref_sw) & 0xffff);

                        break;
                    }
                    else if (bank_array[bankindex] == 0)
                    {
                        bank_array[bankindex]       = waveform->m_soundbank;
                        bankrefcnt_array[bankindex] = sounddefrefcnt_array[i];
                        num_unique_banks++;
                        break;
                    }
                }
            }
        }
    }

    /*
        Make an array for each bank of what SoundDef entries are used
    */
    bankentry_array = (int **)FMOD_alloca(sizeof(int *) * num_unique_banks);
    FMOD_memset(bankentry_array, 0, sizeof(int *) * num_unique_banks);

    for (bankindex = 0; bankindex < num_unique_banks; bankindex++)
    {
        // +1 so we can terminate the array with a -1
        int numsoundbankrefs = ((bankrefcnt_array[bankindex] >> 16) & 0xffff) + (bankrefcnt_array[bankindex] & 0xffff);

        bankentry_array[bankindex] = (int *)FMOD_alloca(sizeof(int) * (numsoundbankrefs + 1));
        FMOD_memset(bankentry_array[bankindex], -1, sizeof(int) * (numsoundbankrefs + 1));

        int *ref_array = bankentry_array[bankindex];

        for (i=0; i < num_unique_sounddefs; i++)
        {
            SoundDef *sounddef = sounddef_array[i];

            for (entryindex = 0; entryindex < sounddef->m_numentries; entryindex++)
            {
                SoundDefEntry *entry = (SoundDefEntry *)(&sounddef->m_entry[entryindex]);

                if (entry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
                {
                    SoundDefWaveform *waveform = (SoundDefWaveform *)entry;

                    if (bank_array[bankindex] == waveform->m_soundbank)
                    {
                        for (j=0; j < numsoundbankrefs; j++)
                        {
                            if (ref_array[j] == (int)waveform->m_subsoundindex)
                            {
                                break;
                            }
                            else if (ref_array[j] == -1)
                            {
                                ref_array[j] = waveform->m_subsoundindex;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    /*
        Stash all this info for later in one big memory block
    */
    int bank_array_size       = sizeof(SoundBank *) * num_unique_banks;
    int bankrefcnt_array_size = sizeof(int) * num_unique_banks;
    int bankname_array_size   = sizeof(char *) * (num_unique_banks + 1);
    int bankentry_array_size  = sizeof(int *) * num_unique_banks;
    int bigbufsize            = bank_array_size + bankrefcnt_array_size + bankname_array_size + bankentry_array_size;

    for (bankindex = 0; bankindex < num_unique_banks; bankindex++)
    {
        int *ref_array = bankentry_array[bankindex];

        for (j=0; ref_array[j] != -1; j++) ;
        bigbufsize += (sizeof(int) * (j + 1));      // +1 so we can terminate it with -1
    }

    if (m_eventi->get_soundbank())
    {
        EventSystem_Memory_Free(m_eventi->get_soundbank());
    }

    char *bigbuf = (char *)EventSystem_Memory_Alloc(bigbufsize);
    if (!bigbuf)
    {
        return FMOD_ERR_MEMORY;
    }

    m_eventi->set_soundbank((SoundBank **)bigbuf);
    FMOD_memcpy(m_eventi->get_soundbank(), bank_array, bank_array_size);
    bigbuf += bank_array_size;

    m_eventi->set_numsoundbankrefs((int *)bigbuf);
    FMOD_memcpy(m_eventi->get_numsoundbankrefs(), bankrefcnt_array, bankrefcnt_array_size);
    bigbuf += bankrefcnt_array_size;

    m_eventi->set_soundbankname((char **)bigbuf);
    for (i=0; i < num_unique_banks; i++)
    {
        m_eventi->get_soundbankname()[i] = m_eventi->get_soundbank()[i]->m_name;
    }
    m_eventi->get_soundbankname()[i] = 0;
    bigbuf += bankname_array_size;

    m_eventi->set_bankentry_array((int **)bigbuf);
    bigbuf += bankentry_array_size;

    int *entry_array = (int *)bigbuf;

    for (bankindex = 0; bankindex < num_unique_banks; bankindex++)
    {
        int *ref_array = bankentry_array[bankindex];

        m_eventi->get_bankentry_array()[bankindex] = entry_array;

        for (j=0; ref_array[j] != -1; j++)
        {
            *entry_array++ = ref_array[j];
        }

        *entry_array++ = -1;
    }

    m_eventi->set_numsoundbanks(num_unique_banks);
    m_eventi->set_bankinfosize(bigbufsize);

/*
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventI::buildSoundBankList", "Event '%s'\n", m_name));

    for (bankindex = 0; bankindex < num_unique_banks; bankindex++)
    {
        SoundBank *soundbank = m_soundbank[bankindex];

        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventI::buildSoundBankList", "Bank '%s'\n", soundbank->m_name));

        int *ref_array = m_bankentry_array[bankindex];

        for (j=0; ref_array[j] != -1; j++)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventI::buildSoundBankList", "subsound %d\n", ref_array[j]));
        }
    }
*/

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::updateEnvelopes(void *param)
{
    FMOD_RESULT result;

    if (m_eventi->isParent())
    {
        if (m_eventi->get_numinstances() && m_eventi->get_instancearray() && m_eventi->get_instancearray()[0])
        {
            for (int i=0; i < m_eventi->get_numinstances(); i++)
            {
                if (m_eventi->get_instancearray()[i])
                {
                    result = m_eventi->get_instancearray()[i]->updateEnvelopes(param);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }
                }
            }
        }
    }

    LinkedListNode *node;
    char *p = (char *)param;

    // num envelopes to update
    //  layer index
    //  envelope index
    //  num points
    //   point...n

    int numenvelopes = *((int *)p);

    #ifdef PLATFORM_ENDIAN_BIG
    numenvelopes = FMOD_SWAPENDIAN_DWORD(numenvelopes);
    #endif

    p += sizeof(int);

    for (int i=0; i < numenvelopes; i++)
    {
        int nodeindex;
        char p_temp;
        int layerindex;
        int envelopeindex;
        int numpoints;

        p_temp = *p++;
        layerindex    = (int)(p_temp);
        p_temp = *p++;
        envelopeindex = (int)(p_temp);

        numpoints = *((int *)p);
        #ifdef PLATFORM_ENDIAN_BIG
        numpoints = FMOD_SWAPENDIAN_DWORD(numpoints);
        #endif
        p += sizeof(int);

        for (nodeindex=0, node = get_layerhead()->getNext(); (nodeindex < layerindex) && (node != get_layerhead()); nodeindex++, node = node->getNext()) ;
        if (node == get_layerhead())
        {
            /*
                Bad layer index - skip it
            */
            p += (sizeof(float) + sizeof(float) + sizeof(unsigned int));
            continue;
        }

        EventLayer *layer = (EventLayer *)node;

        for (nodeindex=0, node = layer->m_envelopehead.getNext(); (nodeindex < envelopeindex) && (node != &layer->m_envelopehead); nodeindex++, node = node->getNext()) ;
        if (node == &layer->m_envelopehead)
        {
            /*
                Bad envelope index - skip it
            */
            p += (sizeof(float) + sizeof(float) + sizeof(unsigned int));
            continue;
        }

        EventEnvelope *envelope = (EventEnvelope *)node;

        if (envelope->m_def->m_pointcount < numpoints
            || (envelope->m_def->m_exflags & EVENTENVELOPEDEF_EXFLAGS_USINGSHAREDPOINTS))
        {
            EventProjectI* project = layer->m_eventi->get_eventgroupi()->m_project;

            // reallocate
            CHECK_RESULT(project->pointRepository().grow(numpoints));
            IndexPointer<EventEnvelopePoint>* points = (IndexPointer<EventEnvelopePoint>*)EventSystem_Memory_Alloc(sizeof(*points) * numpoints);
            if (!points)
            {
                return FMOD_ERR_MEMORY;
            }
            AutoFree pointsCleanup(points);

            for (int i = 0; i < numpoints; ++i)
            {
                CHECK_RESULT(project->pointRepository().append(&points[i].pointer()));
            }

            envelope->m_def->releasePointMemory();

            envelope->m_def->m_points = points;
            envelope->m_def->m_exflags &= ~EVENTENVELOPEDEF_EXFLAGS_USINGPROJECTPOOL;
            envelope->m_def->m_exflags &= ~EVENTENVELOPEDEF_EXFLAGS_USINGSHAREDPOINTS;

            pointsCleanup.releasePtr();
        }

        envelope->m_def->m_pointcount = numpoints;

        for (int j=0; j < numpoints; j++)
        {
            EventEnvelopePoint *point = envelope->m_def->m_points[j];

            #ifdef PLATFORM_ENDIAN_BIG
              unsigned int t;               // xbox360 can't do unaligned float reads
              t = *((unsigned int *)p);
              t = FMOD_SWAPENDIAN_DWORD(t);
              point->m_x = *((float *)&t);
              p += sizeof(float);

              t = *((unsigned int *)p);
              t = FMOD_SWAPENDIAN_DWORD(t);
              point->m_y = *((float *)&t);
              p += sizeof(float);

              point->m_flags = *((unsigned int *)p);
              point->m_flags = FMOD_SWAPENDIAN_DWORD(point->m_flags);
              p += sizeof(unsigned int);

            #else

              point->m_x = *((float *)p);
              p += sizeof(float);

              point->m_y = *((float *)p);
              p += sizeof(float);

              point->m_flags = *((unsigned int *)p);
              p += sizeof(unsigned int);

            #endif

            node = node->getNext();
        }

        envelope->m_flags |= EVENTENVELOPE_FLAGS_UPDATE;
        envelope->m_def->m_flags &= ~EVENTENVELOPEDEF_FLAGS_CACHEVALID;
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::getLengthMs(int *length)
{
    EventI         *event = m_eventi;
    LinkedListNode *layernode;
    bool            gotsounds = false;

    if (!length)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *length = 0;

    /*
        If any sounds at all are looping then we can't calculate the length
    */
    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        for (LinkedListNode *soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound *sound = (EventSound *)soundnode;

            if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF || sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
            {
                *length = -1;
                return FMOD_OK;
            }

            gotsounds = true;
        }
    }

	*length = 0;

    /*
        If there are no sounds at all then return 0
    */
    if (!gotsounds)
    {
        return FMOD_OK;
    }

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        for (LinkedListNode *soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound *sound = (EventSound *)soundnode;
			int numentries = sound->m_def->m_sounddef->m_numentries;

            /*
                Get longest waveform entry lengthms
            */

			for(int i = 0; i < numentries; ++i)
			{
				SoundDefEntry *entry = &sound->m_def->m_sounddef->m_entry[i];

				if (entry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
				{
#ifdef __FMOD_EVENT_TOOL
					SoundDefWaveformInternal *waveform = (SoundDefWaveformInternal *)entry;
#else
					SoundDefWaveform *waveform = (SoundDefWaveform *)entry;
#endif
					if((int)waveform->m_lengthms > *length)
					{
						*length = waveform->m_lengthms;
					}
				}
				else if(entry->m_entrytype != FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL)
				{
					/* can't determine the length for any other entry type
					 */
					*length = -1;
					return FMOD_OK;
				}
			}
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::getPositionMs(unsigned int *position)
{
    FMOD_RESULT result;
    unsigned int currenttime;

    result = FMOD_OS_Time_GetMs(&currenttime);
    if (result != FMOD_OK)
    {
        return result;
    }

    /*
        How many mixer updates we've seen
    */
    *position = m_eventi->get_dspclockelapsed().mHi;

    /*
        Plus the time elapsed since the last mixer update we saw, only if we're currently playing
    */
    if ((m_eventi->get_flags() & EVENT_FLAGS_PLAYING) && !m_eventi->isReallyPaused())
    {
        SystemI* systemi = ((SystemI*)g_eventsystemi->m_system);
        unsigned int clockMs = (unsigned int)((systemi->mDSPClock.mValue * 1000U) / systemi->mOutputRate);

        if (systemi->mDSPClockTimeStamp)
        {
            *position += ((clockMs - m_eventi->get_lastdspclock().mHi) + (currenttime - systemi->mDSPClockTimeStamp));
        }
        else
        {
            /*
                Must have just started FMOD and the mixer hasn't mixed a block yet
            */
            *position = 0;
        }
    }

    /*
        Add in the event timeoffset. This doesn't take into account envelope timeoffset
    */
#ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
    float timeoffset = m_eventi->get_timeoffset();
#else
    float timeoffset = 0.0f;
#endif
    *position += (int)(0.5f + 1000.0f * timeoffset);

    return FMOD_OK;
}

FMOD_RESULT EventImplComplex::getChannelsPlaying(int *channelsplaying)
{
    EventI *event = m_eventi;
    int     ch    = 0;

    if (!channelsplaying)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *channelsplaying = 0;

    for (LinkedListNode *layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        for (LinkedListNode *soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound *sound = (EventSound *)soundnode;

            ch += sound->m_channel ? 1 : 0;

            for (LinkedListNode *oneshotnode = sound->m_oneshothead.getNext(); oneshotnode != &sound->m_oneshothead; oneshotnode = oneshotnode->getNext())
            {
                ch += ((EventSound *)oneshotnode)->m_channel ? 1 : 0;
            }
        }
    }

    *channelsplaying = ch;

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::getAudibility(float *volume)
{
	if (!volume)
	{
		return FMOD_ERR_INVALID_PARAM;
	}

	float tmpVol = 0;

	for (LinkedListNode *node = get_layerhead()->getNext(); node && (node != get_layerhead()); node = node->getNext())
	{
		ChannelGroup *channelgroup = ((EventLayer *)node)->m_channelgroup;
		int numchannels;

        if (channelgroup)
        {
            FMOD_RESULT result = channelgroup->getNumChannels(&numchannels);
            if (result != FMOD_OK)
            {
			    return result;
		    }

		    for (int count = 0; count < numchannels; count++)
		    {
			    Channel *channel;

			    result = channelgroup->getChannel(count, &channel);
			    if (result != FMOD_OK)
			    {
				    return result;
			    }
    		
			    float audibility;

			    result = channel->getAudibility(&audibility);
			    if (result != FMOD_OK)
			    {
				    return result;
			    }

			    tmpVol += audibility;
		    }
		}
	}

	*volume = tmpVol;

	return FMOD_OK;
}


FMOD_RESULT EventImplComplex::estimateAudibility(float *volume)
{
	float tmpVol = 0;
	FMOD_RESULT result;

    for (LinkedListNode *layernode = get_layerhead()->getNext(); layernode && (layernode != get_layerhead()); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;
        float layervolume = 0.0f;

        /*
            Find the sound that the cursor is over and will play in this layer
        */
        for (LinkedListNode *soundnode = layer->m_soundhead.getNext(); soundnode && (soundnode != &layer->m_soundhead); soundnode = soundnode->getNext())
        {
            EventSound *sound = (EventSound *)soundnode;
            bool on_sound;

            if(layer->m_controlparameter)
            {
                result = layer->m_controlparameter->onInterval(sound->m_def->m_x, sound->m_def->m_width, &on_sound);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
            else
            {
                /* no control parameter, so all sounds will play; use the first one
                 */
                on_sound = true;
            }

            if (on_sound)
            {
                layervolume = sound->m_def->m_volume;
                break;
            }
        }

        for (LinkedListNode *envelopenode = layer->m_envelopehead.getNext(); envelopenode && (envelopenode != &layer->m_envelopehead); envelopenode = envelopenode->getNext())
        {
            EventEnvelope *envelope = (EventEnvelope *)envelopenode;

            if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_VOLUME)
            {
                float v;

                result = envelope->m_def->getValue(envelope->m_parameteri->m_value, &v);
                if (result != FMOD_OK)
                {
                    return result;
                }

                float sival = std2si_lin(v, 0.0f, 1.0f);
                layervolume *= sival;
            }
            else if (envelope->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_OCCLUSION && 
                envelope->m_def->m_dsp_paramindex == 0)
            {
                // Direct occlusion
                float o;

                result = envelope->m_def->getValue(envelope->m_parameteri->m_value, &o);
                if (result != FMOD_OK)
                {
                    return result;
                }

                float sival = std2si_lin(o, 0.0f, 1.0f);
                layervolume *= (1.0f - sival);
            }
        }

        tmpVol += layervolume;
    }

    *volume = tmpVol;

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::start()
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode, *parameternode, *envelopenode;

    m_eventi->set_flags(m_eventi->get_flags() | EVENT_FLAGS_UPDATE_DISTANCEPARAM);

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        /*
            Reset spawn timer for all sounds
        */
        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound *sound = (EventSound *)soundnode;

            sound->m_spawn_timer = 0;
            sound->m_spawncount_count = 0;
            sound->m_stream_time = 0;
            sound->m_flags &= ~(EVENTSOUND_FLAGS_ONESHOTINUSE | 
                                EVENTSOUND_FLAGS_ACTIVE | 
                                EVENTSOUND_FLAGS_PLAYING | 
                                EVENTSOUND_FLAGS_HASPLAYED);
            sound->m_flags |= EVENTSOUND_MASK_RECALCULATE_ALL;

            if(sound->m_def->m_sounddef->m_def->playlistMode() == SoundDefPlaylistSettings::Sequential &&
                !sound->m_def->m_sounddef->m_def->sequentialRememberPosition())
            {
                sound->m_entryindex = -1;
            }
        }

        /*
            Flag all envelopes to update
        */
        for (envelopenode = layer->m_envelopehead.getNext(); envelopenode != &layer->m_envelopehead; envelopenode = envelopenode->getNext())
        {
            ((EventEnvelope *)envelopenode)->m_flags |= EVENTENVELOPE_FLAGS_UPDATE;
        }
    }

    result = startEffects(true);
    if (result != FMOD_OK)
    {
        return result;
    }

    for (parameternode = get_parameterhead()->getNext(); parameternode != get_parameterhead(); parameternode = parameternode->getNext())
    {
        EventParameterI *parameteri = (EventParameterI *)parameternode;

        /*
            Reset keyoff value for all parameters
        */
        parameteri->m_keyoff = 0;

        /*
            Reset parameters back to 0 if need be
        */
        if (parameteri->m_def->m_flags & (EVENTPARAMETERDEF_FLAGS_LOOP_OFF_TERMINATE | EVENTPARAMETERDEF_FLAGS_LOOP_OFF))
        {
            if ((parameteri->m_def->m_velocity != 0.0f) && ((parameteri->m_flags & EVENTPARAMETER_FLAGS_DONTRESET) == 0))
            {
                parameteri->setValue(parameteri->m_rangemin);
            }
        }

		/*
			Update any automatic parameters
		*/
		if (parameteri->m_def->m_flags & EVENTPARAMETERDEF_FLAGS_AUTO_MASK)
		{
			result = parameteri->update(0);
			if (result != FMOD_OK)
			{
				return result;
			}
		}

        parameteri->m_flags &= ~EVENTPARAMETER_FLAGS_DONTRESET;
        parameteri->m_flags &= ~EVENTPARAMETER_FLAGS_JUSTLOOPED;
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::getParameter(const char *name, EventParameter **parameter)
{
    LinkedListNode *parameternode;

    for (parameternode = get_parameterhead()->getNext(); parameternode != get_parameterhead(); parameternode = parameternode->getNext())
    {
        EventParameterI *p = (EventParameterI *)parameternode;

        if (p->m_def->m_name && !FMOD_stricmp(p->m_def->m_name, name))
        {
            *parameter = (EventParameter *)((FMOD_UINT_NATIVE)g_eventsystemi->createEventParameterHandle(p));

            if (!*parameter)
            {
                return FMOD_ERR_INVALID_HANDLE;
            }

            return FMOD_OK;
        }
    }

    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplComplex::getParameterByIndex(int index, EventParameter **parameter)
{
    EventParameterI *p = 0;

    if (index >= 0)
    {
        p = (EventParameterI *)get_parameterhead()->getNodeByIndex(index);
    }
    else if (index == -1)
    {
        for (LinkedListNode *node = get_parameterhead()->getNext(); node != get_parameterhead(); node = node->getNext())
        {
            if (((EventParameterI *)node)->m_def->m_flags & EVENTPARAMETERDEF_FLAGS_PRIMARY)
            {
                p = (EventParameterI *)node;
                break;
            }
        }
    }

    if (p)
    {
        *parameter = (EventParameter *)((FMOD_UINT_NATIVE)g_eventsystemi->createEventParameterHandle(p));
        return FMOD_OK;
    }
    else
    {
        return FMOD_ERR_INVALID_PARAM;
    }
}


FMOD_RESULT EventImplComplex::getParameterWithDef(EventParameterDef *def,
                                                  EventParameterI **parameter)
{
    for(LinkedListNode *node = m_parameterhead.getNext();
        node != &m_parameterhead; node = node->getNext())
    {
        if(((EventParameterI *)node)->m_def == def)
        {
            *parameter = (EventParameterI *)node;
            return FMOD_OK;
        }
    }

    return FMOD_ERR_INTERNAL;
}


FMOD_RESULT EventImplComplex::getNumParameters(int *numparameters)
{
    *numparameters = get_parameterhead()->count();

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::setMode()
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            result = ((EventSound *)soundnode)->setMode(m_eventi->get_mode());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::setMinMaxDistance()
{
    FMOD_RESULT       result;
    LinkedListNode   *origparameternode, *parameternode, *layernode, *soundnode;
    EventImplComplex *parent_impl = m_eventi->get_original() ? (EventImplComplex *)m_eventi->get_original()->get_impl() : (EventImplComplex *)m_eventi->get_impl();

    if (m_eventi->get_mode() & FMOD_3D_CUSTOMROLLOFF)
    {
        for (origparameternode = parent_impl->get_parameterhead()->getNext(), parameternode = get_parameterhead()->getNext();
             origparameternode != parent_impl->get_parameterhead();
             origparameternode = origparameternode->getNext(), parameternode = parameternode->getNext())
        {
            EventParameterI *origparameter = (EventParameterI *)origparameternode;
            EventParameterI *parameter     = (EventParameterI *)parameternode;
            unsigned int auto_type         = origparameter->m_def->m_flags & EVENTPARAMETERDEF_FLAGS_AUTO_MASK;

            if (auto_type == EVENTPARAMETERDEF_FLAGS_DISTANCE)
            {
                parameter->m_rangemax = m_eventi->get_maxdistance();
                m_eventi->set_flags(m_eventi->get_flags() | EVENT_FLAGS_UPDATE_DISTANCEPARAM);
            }
        }
    }

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            result = ((EventSound *)soundnode)->setMinMaxDistance(m_eventi->get_mindistance(), m_eventi->get_maxdistance());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_CONES
FMOD_RESULT EventImplComplex::set3DConeSettings()
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            result = ((EventSound *)soundnode)->set3DConeSettings(m_eventi->get_cone_inside_angle(), m_eventi->get_cone_outside_angle(), m_eventi->get_cone_outside_volume());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
FMOD_RESULT EventImplComplex::set3DDopplerScale()
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;
    
        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            result = ((EventSound *)soundnode)->set3DDopplerScale(m_eventi->get_doppler_factor());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
FMOD_RESULT EventImplComplex::setReverbWetLevelDB()
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;
    
        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            result = ((EventSound *)soundnode)->setReverbWetLevelDB(m_eventi->get_reverbwetlevel_db());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::setReverbDryLevelDB()
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;
    
        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            result = ((EventSound *)soundnode)->setReverbDryLevelDB(m_eventi->get_reverbdrylevel_db());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}
#endif


FMOD_RESULT EventImplComplex::getProperty(const char *propertyname, void *value)
{
    LinkedListNode *node;
    UserProperty   *property;

    for (node = get_userpropertyhead()->getNext(); node != get_userpropertyhead(); node = node->getNext())
    {
        property = (UserProperty *)node;

        if (!FMOD_stricmp(property->m_name, propertyname))
        {
            switch (property->m_type)
            {
                case FMOD_EVENTPROPERTY_TYPE_INT :
                    *((int *)value) = (int)((FMOD_SINT_NATIVE)property->m_value);
                    break;

                case FMOD_EVENTPROPERTY_TYPE_FLOAT :
                    *((float *)value) = *((float *)&property->m_value);
                    break;

                case FMOD_EVENTPROPERTY_TYPE_STRING :
                    *((char **)value) = (char *)property->m_value;
                    break;
            }

            return FMOD_OK;
        }
    }

    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplComplex::getPropertyByIndex(int propertyindex, void *value)
{
    UserProperty *property = (UserProperty *)get_userpropertyhead()->getNodeByIndex(propertyindex - FMOD_EVENTPROPERTY_USER_BASE);
    if (property)
    {
        switch (property->m_type)
        {
            case FMOD_EVENTPROPERTY_TYPE_INT :
                *((int *)value) = (int)((FMOD_SINT_NATIVE)property->m_value);
                break;

            case FMOD_EVENTPROPERTY_TYPE_FLOAT :
                *((float *)value) = *((float *)&property->m_value);
                break;

            case FMOD_EVENTPROPERTY_TYPE_STRING :
                *((char **)value) = (char *)property->m_value;
                break;
        }
    }
    else
    {
        return FMOD_ERR_EVENT_NOTFOUND;
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::setProperty(const char *propertyname, void *value)
{
    LinkedListNode *node;
    UserProperty   *property;

    for (node = get_userpropertyhead()->getNext(); node != get_userpropertyhead(); node = node->getNext())
    {
        property = (UserProperty *)node;

        if (!FMOD_stricmp(property->m_name, propertyname))
        {
            switch (property->m_type)
            {
                case FMOD_EVENTPROPERTY_TYPE_INT :
                    *((FMOD_SINT_NATIVE *)(&property->m_value)) = (FMOD_SINT_NATIVE)(*((int *)value));
                    break;

                case FMOD_EVENTPROPERTY_TYPE_FLOAT :
                    *((float *)(&property->m_value)) = *((float *)value);
                    break;

                case FMOD_EVENTPROPERTY_TYPE_STRING :
                    *((char **)(&property->m_value)) = *((char **)value);
                    break;
            }

            return FMOD_OK;
        }
    }

    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplComplex::setPropertyByIndex(int propertyindex, void *value)
{
    UserProperty *property = (UserProperty *)get_userpropertyhead()->getNodeByIndex(propertyindex - FMOD_EVENTPROPERTY_USER_BASE);
    if (property)
    {
        switch (property->m_type)
        {
            case FMOD_EVENTPROPERTY_TYPE_INT :
                *((FMOD_SINT_NATIVE *)(&property->m_value)) = (FMOD_SINT_NATIVE)(*((int *)value));
                break;

            case FMOD_EVENTPROPERTY_TYPE_FLOAT :
                *((float *)(&property->m_value)) = *((float *)value);
                break;

            case FMOD_EVENTPROPERTY_TYPE_STRING :
                *((char **)(&property->m_value)) = *((char **)value);
                break;
        }

        return FMOD_OK;
    }

    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplComplex::getNumProperties(int *numproperties)
{
    *numproperties = get_userpropertyhead()->count();
    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::getPropertyInfo(int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type)
{
    UserProperty *property = 0;

    if (*propertyname != 0)
    {
        /*
            Fill in index
        */

        int i = 0;

        for (LinkedListNode *node = get_userpropertyhead()->getNext(); node != get_userpropertyhead(); node = node->getNext())
        {
            property = (UserProperty *)node;

            if (!FMOD_stricmp(property->m_name, *propertyname))
            {
                *propertyindex = i + FMOD_EVENTPROPERTY_USER_BASE;

                if (type)
                {
                    *type = property->m_type;
                }

                return FMOD_OK;
            }

            i++;
        }

        return FMOD_ERR_INVALID_PARAM;
    }
    else
    {
        /*
            Fill in name
        */

        int i = *propertyindex - FMOD_EVENTPROPERTY_USER_BASE;

        if (i >= 0)
        {
            property = (UserProperty *)(get_userpropertyhead()->getNodeByIndex(i));
        }
        if (property)
        {
            *propertyname = property->m_name;

            if (type)
            {
                *type = property->m_type;
            }
        }
        else
        {
            return FMOD_ERR_INVALID_PARAM;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::set3DAttributes()
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;
        
        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound  *sound = (EventSound *)soundnode;

            FMOD_VECTOR  pos;
            FMOD_Vector_Add(m_eventi->get_pos(), &sound->m_sounddefoffset, &pos);

            result = sound->set3DAttributes(&pos, m_eventi->get_vel(), m_eventi->get_orientation());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
            {
                return result;
            }
        }
    }

    /*
        If there are any automatic parameters, update them now
    */
    if (!(m_eventi->get_flags() & EVENT_FLAGS_PLAYING))
    {
        for (LinkedListNode *node = get_parameterhead()->getNext(); node != get_parameterhead(); node = node->getNext())
        {
            EventParameterI *parameter = (EventParameterI *)node;

		    if (parameter->m_def->m_flags & EVENTPARAMETERDEF_FLAGS_AUTO_MASK)
            {
                result = parameter->update(0);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::setReverbProperties()
{
    FMOD_RESULT result;

    for (LinkedListNode *layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;
    
        for (LinkedListNode *soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound *sound = (EventSound *)soundnode;

            if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF || sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
            {
                if (sound->m_channel)
                {
                    result = updateSound(sound, 0, 0, true);
                    if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED)
                    {
                        return result;
                    }
                }
            }
            else
            {
                for (LinkedListNode *oneshotsoundnode = sound->m_oneshothead.getNext(); oneshotsoundnode != &sound->m_oneshothead; oneshotsoundnode = oneshotsoundnode->getNext())
                {
                    EventSound *oneshotsound = (EventSound *)oneshotsoundnode;

                    if (oneshotsound->m_channel)
                    {
                        result = updateSound(oneshotsound, 0, 0, true);
                        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED)
                        {
                            return result;
                        }
                    }
                }
            }

        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::accept( EventDataVisitor* visitor )
{
    return visitor->visitEventImplComplex(this);
}


FMOD_RESULT EventImplComplex::getState(FMOD_EVENT_STATE *state)
{
    FMOD_RESULT     result;
    LinkedListNode *layernode, *soundnode;
    bool            isplaying;

    for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
    {
        EventLayer *layer = (EventLayer *)layernode;

        for (soundnode = layer->m_soundhead.getNext(); soundnode != &layer->m_soundhead; soundnode = soundnode->getNext())
        {
            EventSound *sound = (EventSound *)soundnode;

            if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF || sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
            {
                result = sound->m_channel->isPlaying(&isplaying);
                if ((result == FMOD_ERR_INVALID_HANDLE) || (result == FMOD_ERR_CHANNEL_STOLEN))
                {
                    isplaying = false;
                }
                else if (result != FMOD_OK)
                {
                    return result;
                }

                if (sound->m_sound)
                {
                    bool           starving;
                    FMOD_OPENSTATE openstate;

                    result = sound->m_sound->getOpenState(&openstate, 0, &starving, 0);
                    if (result == FMOD_OK)
                    {
                        if (starving)
                        {
                            *state |= FMOD_EVENT_STATE_STARVING;
                        }

                        if ((openstate != FMOD_OPENSTATE_READY) && (openstate != FMOD_OPENSTATE_PLAYING))
                        {
                            *state = *state | FMOD_EVENT_STATE_LOADING;
                        }
                    }
                    else
                    {
                        *state = *state | FMOD_EVENT_STATE_ERROR;
                        return result;
                    }
                }

                if (isplaying)
                {
                    *state |= FMOD_EVENT_STATE_CHANNELSACTIVE;
                    break;
                }
            }
            else
            {
                for (LinkedListNode *oneshotsoundnode = sound->m_oneshothead.getNext(); oneshotsoundnode != &sound->m_oneshothead; oneshotsoundnode = oneshotsoundnode->getNext())
                {
                    EventSound *oneshotsound = (EventSound *)oneshotsoundnode;

                    result = oneshotsound->m_channel->isPlaying(&isplaying);
                    if ((result == FMOD_ERR_INVALID_HANDLE) || (result == FMOD_ERR_CHANNEL_STOLEN))
                    {
                        isplaying = false;
                    }
                    else if (result != FMOD_OK)
                    {
                        return result;
                    }

                    if (oneshotsound->m_sound)
                    {
                        bool           starving;
                        FMOD_OPENSTATE openstate;

                        result = oneshotsound->m_sound->getOpenState(&openstate, 0, &starving, 0);
                        if (result == FMOD_OK)
                        {
                            if (starving)
                            {
                                *state |= FMOD_EVENT_STATE_STARVING;
                            }

                            if ((openstate != FMOD_OPENSTATE_READY) && (openstate != FMOD_OPENSTATE_PLAYING))
                            {
                                *state = *state | FMOD_EVENT_STATE_LOADING;
                            }
                        }
                        else
                        {
                            *state = *state | FMOD_EVENT_STATE_ERROR;
                            return result;
                        }
                    }

                    if (isplaying)
                    {
                        *state |= FMOD_EVENT_STATE_CHANNELSACTIVE;
                        break;
                    }
                }
            }
        }
    }

    return FMOD_OK;
}


/*! \class GapList
 *  Maintains a list of gaps between non-terminating sounds in a parameter space.
 *  The list is maintained in a buffer that is allocated and freed outside of the
 *  GapList class.
*/
class GapList
{
public:
    class Node : public LinkedListNode
    {
    private:
        friend class GapList;

        Node() : m_start(0), m_end(0) { }

        Node *getNext() const { return (Node*)LinkedListNode::getNext(); }

        float m_start;
        float m_end;
    };

    /*! Creates a GapList in \a buffer, containing \a size nodes.
    */
    GapList(Node *buffer, int size);

    /*! Removes the space covered by each sound in \a sounds from the gap list
     *  if the sound will terminate.
    */
    void subtractSounds(const LinkedListNode *sounds);

    /*! Tests if any gaps in the list intersect the given range.
     *  If \a start > \a end, they are swapped.
    */
    bool intersectsRange(float start, float end) const;

    /*! Tests if there are any gaps in the list.
    */
    bool hasGaps() const { return m_used_head.count() > 0; }

private:
    void subtractSound(const EventSound *sound);

    Node *m_nodes;
    LinkedListNode m_used_head;
    LinkedListNode m_free_head;
};

GapList::GapList(GapList::Node *buffer, int size)
{
    for(int i = 0; i < size; ++i)
    {
        new (&buffer[i]) Node;
        buffer[i].addBefore(&m_free_head);
    }

    // add (0, 1) entry to gaplist
    buffer[0].removeNode();
    buffer[0].m_start = 0;
    buffer[0].m_end = 1;
    buffer[0].addBefore(&m_used_head);
}

void GapList::subtractSound(const EventSound *sound)
{
    if(sound->willTerminate())
    {
        // ignore sounds that terminate
        return;
    }

    float sound_start = sound->m_def->m_x;
    float sound_end = sound_start + sound->m_def->m_width;

    // find first and last gaps overlapping the sound
    Node *first_gap = 0;
    Node *last_gap = 0;

    for(LinkedListNode *node = m_used_head.getNext(); node != &m_used_head;
        node = node->getNext())
    {
        Node *gap = (Node*)node;

        if(!first_gap && gap->m_end > sound_start)
        {
            first_gap = gap;
        }

        // don't allow last_gap to be before first_gap
        if(first_gap && gap->m_start < sound_end)
        {
            last_gap = gap;
        }
    }

    if(!last_gap)
    {
        // no gaps overlap the sound
        return;
    }

    if(first_gap->m_start < sound_start && first_gap->m_end > sound_end)
    {
        // sound falls entirely within first_gap; split first_gap
        Node *new_gap = (Node*)m_free_head.getNext();
        new_gap->removeNode();

        new_gap->m_start = sound_end;
        new_gap->m_end = first_gap->m_end;

        first_gap->m_end = sound_start;

        new_gap->addAfter(first_gap);
    }
    else
    {
        Node *start = first_gap;

        // shrink first_gap if it overlaps the start of the sound
        if(first_gap->m_start < sound_start)
        {
            first_gap->m_end = sound_start;
            start = first_gap->getNext();
        }

        Node *stop = last_gap->getNext();

        // shrink last_gap if it overlaps the end of the sound
        if(last_gap->m_end > sound_end)
        {
            last_gap->m_start = sound_end;
            stop = last_gap;
        }

        // remove all gaps contained by sound
        while(start != stop)
        {
            Node *next = start->getNext();
            start->removeNode();
            start->addBefore(&m_free_head);
            start = next;
        }
    }

    return;
}

void GapList::subtractSounds(const LinkedListNode *sounds)
{
    for(LinkedListNode *node = sounds->getNext(); node != sounds;
        node = node->getNext())
    {
        subtractSound((const EventSound*)node);
    }
}

bool GapList::intersectsRange(float start, float end) const
{
    if(start > end)
    {
        float temp = start;
        start = end;
        end = temp;
    }

    for(LinkedListNode *node = m_used_head.getNext(); node != &m_used_head;
        node = node->getNext())
    {
        Node *gap = (Node*)node;
        if(start < gap->m_end && end > gap->m_start)
        {
            return true;
        }
    }

    return false;
}

int EventImplComplex::paramWillTerminate(const EventParameterI *param) const
{
    float range_start;
    float range_end;
    float final_value;
    
    param->predictMovement(&range_start, &range_end, &final_value);
    
    if(final_value >= 0)
    {
        bool all_layers_terminate = true;

        // check if final_value is on a non-oneshot sound
        for(LinkedListNode *layernode = m_layerhead.getNext();
            all_layers_terminate && layernode != &m_layerhead;
            layernode = layernode->getNext())
        {
            EventLayer *layer = (EventLayer*)layernode;
            if(layer->m_controlparameter == param)
            {
                for(LinkedListNode *node = layer->m_soundhead.getNext();
                    node != &layer->m_soundhead;
                    node = node->getNext())
                {
                    EventSound *sound = (EventSound *)node;

                    if(!sound->willTerminate() &&
                       EventParameterI::valueOnInterval(final_value,
                                                        sound->m_def->m_x,
                                                        sound->m_def->m_width))
                    {
                        all_layers_terminate = false;
                        break;
                    }
                }
            }
        }

        if(all_layers_terminate)
        {
            return WILLTERMINATE_YES;
        }
    }

    if(range_start == range_end)
    {
        // parameter won't move, and it's on a non-oneshot sound
        return WILLTERMINATE_NO;
    }
    else
    {
        // parameter will move; see if it will pass over a gap at some point

        // count all sounds controlled by this parameter
        int num_sounds = 0;
        LinkedListNode *layernode = 0;

        for(layernode = m_layerhead.getNext();
            layernode != &m_layerhead; layernode = layernode->getNext())
        {
            EventLayer *layer = (EventLayer*)layernode;
            if(layer->m_controlparameter == param)
            {
                num_sounds += layer->m_soundhead.count();
            }
        }

        if(num_sounds == 0)
        {
            return WILLTERMINATE_YES;
        }

        // check if the parameter will reach a gap between non-terminating sounds

        int max_gaps = num_sounds + 1;
        GapList::Node *gap_memory = (GapList::Node*)FMOD_alloca(sizeof(*gap_memory) * max_gaps);

        GapList gaplist(gap_memory, max_gaps);

        for(layernode = m_layerhead.getNext();
            layernode != &m_layerhead; layernode = layernode->getNext())
        {
            EventLayer *layer = (EventLayer*)layernode;
            if(layer->m_controlparameter == param)
            {
                gaplist.subtractSounds(&layer->m_soundhead);
            }
        }

        if(!gaplist.hasGaps())
        {
            // there are no gaps before the parameter stops
            return WILLTERMINATE_NO;
        }
        else if(final_value >= 0)
        {
            bool gaps = false;
            if(range_start > range_end)
            {
                gaps = gaplist.intersectsRange(range_start, kEVENTPARAMETER_MAX)
                       || gaplist.intersectsRange(kEVENTPARAMETER_MIN, range_end);
            }
            else
            {
                gaps = gaplist.intersectsRange(range_start, range_end);
            }

            if(!gaps)
            {
                // there are no gaps before the parameter stops
                return WILLTERMINATE_NO;
            }
        }

        // there are gaps before the parameter stops; the event may stop
        return WILLTERMINATE_UNKNOWN;
    }
}


FMOD_RESULT EventImplComplex::willTerminate(int *will_terminate) const
{
    if(!will_terminate)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *will_terminate = WILLTERMINATE_NO;

#if 0 // re-enable this when "Oneshot and stop event" parameters are fixed
    // check for "Oneshot and stop event" parameters
    for(LinkedListNode *node = m_parameterhead.getNext(); node != &m_parameterhead;
        node = node->getNext())
    {
        EventParameterI *param = (EventParameterI*)node;
        EventParameterDef *paramdef = param->m_def;

        if(paramdef->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_OFF_TERMINATE)
        {
            float final_value = param->getFinalValue();

            if((paramdef->m_velocity > 0 && final_value == kEVENTPARAMETER_MAX)
               || (paramdef->m_velocity < 0 && final_value == kEVENTPARAMETER_MIN))
            {
                *will_terminate = WILLTERMINATE_YES;
                return FMOD_OK;
            }
        }
    }

    // check for a oneshot event with all oneshot sounds
    if(m_eventi->get_flags() & EVENT_FLAGS_ONESHOT)
#else
    bool oneshot = (m_eventi->get_flags() & EVENT_FLAGS_ONESHOT) != 0;

    if(!oneshot)
    {
        // treat the event as oneshot if it has a "Oneshot and stop event"
        // parameter that reaches the end
        for(LinkedListNode *node = m_parameterhead.getNext(); node != &m_parameterhead;
            node = node->getNext())
        {
            EventParameterI *param = (EventParameterI*)node;
            EventParameterDef *paramdef = param->m_def;

            if(paramdef->m_flags & EVENTPARAMETERDEF_FLAGS_LOOP_OFF_TERMINATE)
            {
                float range_start, range_end, final_value;
                param->predictMovement(&range_start, &range_end, &final_value);

                if((paramdef->m_velocity > 0 && final_value == kEVENTPARAMETER_MAX)
                   || (paramdef->m_velocity < 0 && final_value == kEVENTPARAMETER_MIN))
                {
                    oneshot = true;
                    break;
                }
            }
        }
    }

    if(oneshot)
#endif
    {
        // check if all layers have only non-looping sounds
        {
            bool all_layers_terminate = true;

            for(LinkedListNode *node = m_layerhead.getNext(); node != &m_layerhead;
                node = node->getNext())
            {
                EventLayer *layer = (EventLayer*)node;

                if(!layer->willTerminate())
                {
                    all_layers_terminate = false;
                    break;
                }
            }

            if(all_layers_terminate)
            {
                *will_terminate = WILLTERMINATE_YES;
                return FMOD_OK;
            }
        }

        // check if all control parameters will reach a gap with no looping sounds
        if(!m_parameterhead.isEmpty())
        {
            bool all_params_terminate = true;

            for(LinkedListNode *paramnode = m_parameterhead.getNext();
                paramnode != &m_parameterhead; paramnode = paramnode->getNext())
            {
                switch(paramWillTerminate((EventParameterI*)paramnode))
                {
                case WILLTERMINATE_NO:
                    all_params_terminate = false;
                    break;
                case WILLTERMINATE_UNKNOWN:
                    *will_terminate = WILLTERMINATE_UNKNOWN;
                    return FMOD_OK;
                }
            }

            if(all_params_terminate)
            {
                *will_terminate = WILLTERMINATE_YES;
                return FMOD_OK;
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::getParameterByIndexInternal(int index, EventParameterI **eventparameteri)
{
    *eventparameteri = (EventParameterI *)get_parameterhead()->getNodeByIndex(index);

    if (!(*eventparameteri))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::duplicateEvent(EventI *dstevent, SimpleMemPool *mempool)
{
    FMOD_RESULT       result;
    int               numlayers, numparameters;
    EventImplComplex *dstevent_impl = (EventImplComplex *)dstevent->get_impl();

    numlayers = get_layerhead()->count();

    for (int layer_count=0; layer_count < numlayers; layer_count++)
    {
        int numsounds, numenvelopes;

        EventLayer *srclayer = (EventLayer *)get_layerhead()->getNodeByIndex(layer_count);
        EventLayer *dstlayer = 0;

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        dstlayer = EventMemPool_new(mempool, EventLayer);
#else
        dstlayer = EventSystem_Object_Alloc(EventLayer);
#endif
        if (!dstlayer)
        {
            return FMOD_ERR_MEMORY;
        }
        dstlayer->init();
        dstlayer->m_eventi = dstevent;

        dstlayer->m_flags                = srclayer->m_flags;
		dstlayer->m_priority             = srclayer->m_priority;
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
        dstlayer->m_spawn_intensity      = 0.0f;
#endif
        dstlayer->m_controlparameter     = srclayer->m_controlparameter;    // NOTE: Needs to be dereferenced later!
        dstlayer->m_channelgroup         = 0;
        dstlayer->m_playcount            = srclayer->m_playcount;           // Should always be zero

        numsounds = srclayer->m_soundhead.count();
        for (int sound_count=0; sound_count < numsounds; sound_count++)
        {
            EventSound *srcsound = (EventSound *)srclayer->m_soundhead.getNodeByIndex(sound_count);

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
            EventSound *dstsound = EventMemPool_new(mempool, EventSound);
#else
            EventSound *dstsound = EventSystem_Object_Alloc(EventSound);
#endif
            if (!dstsound)
            {
                return FMOD_ERR_MEMORY;
            }

            dstsound->init(srcsound->m_def);
            dstsound->m_def->m_refcnt++;

            /*
                Restore previous sequential entry - this allows "Sequential" play mode to survive a freeEventData
            */
            if(srcsound->m_def->m_sounddef->m_def->playlistMode() == SoundDefPlaylistSettings::Sequential &&
                srcsound->m_def->m_sounddef->m_def->sequentialRememberPosition() &&
                !srcsound->m_def->m_sounddef->m_def->sequentialGlobal())
            {
                dstsound->m_entryindex = srcsound->m_def->m_sounddef->m_lastentryindex;
            }

            CHECK_RESULT(dstsound->createShuffleTable());

            dstsound->m_flags  = srcsound->m_flags;
            dstsound->m_layer  = dstlayer;
            dstsound->m_eventi = dstevent;

            if (dstsound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT)
            {
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
                result = dstsound->createOneshotSounds(mempool);
#else
                result = dstsound->createOneshotSounds();
#endif
                if (result != FMOD_OK)
                {
                    return result;
                }
            }

            dstsound->addBefore(&dstlayer->m_soundhead);
        }

        numenvelopes = srclayer->m_envelopehead.count();
        for (int envelope_count=0; envelope_count < numenvelopes; envelope_count++)
        {
            EventEnvelope *srcenvelope = (EventEnvelope *)srclayer->m_envelopehead.getNodeByIndex(envelope_count);

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
            EventEnvelope *dstenvelope = EventMemPool_new(mempool, EventEnvelope);
#else
            EventEnvelope *dstenvelope = EventSystem_Object_Alloc(EventEnvelope);
#endif
            if (!dstenvelope)
            {
                return FMOD_ERR_MEMORY;
            }

            dstenvelope->init(srcenvelope->m_def);
            dstenvelope->m_def->m_refcnt++;

            dstenvelope->addBefore(&dstlayer->m_envelopehead);
        }

        result = dstlayer->dereferenceParentEnvelopes();
        if (result != FMOD_OK)
        {
            return result;
        }

        dstlayer->addBefore(dstevent_impl->get_layerhead());
    }

    numparameters = get_parameterhead()->count();
    for (int parameter_count=0; parameter_count < numparameters; parameter_count++)
    {
        EventParameterI *srcparameter = (EventParameterI *)get_parameterhead()->getNodeByIndex(parameter_count);

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        EventParameterI *dstparameter = EventMemPool_new(mempool, EventParameterI);
#else
        EventParameterI *dstparameter = EventSystem_Object_Alloc(EventParameterI);
#endif
        if (!dstparameter)
        {
            return FMOD_ERR_MEMORY;
        }

        result = dstparameter->init(srcparameter->m_def);
        if (result != FMOD_OK)
        {
            return result;
        }

        dstparameter->m_def->m_refcnt++;

        dstparameter->m_eventi = dstevent;

        if (dstparameter->m_def->m_flags & EVENTPARAMETERDEF_FLAGS_PRIMARY)
        {
            dstevent->set_primary_parameteri(dstparameter);
        }

        LinkedListNode *layernode;
        int nextenv = 0;

        for (layernode = dstevent_impl->get_layerhead()->getNext(); layernode != dstevent_impl->get_layerhead(); layernode = layernode->getNext())
        {
            EventLayer *layer = (EventLayer *)layernode;
            LinkedListNode *envnode;

            for (envnode = layer->m_envelopehead.getNext(); envnode != &layer->m_envelopehead; envnode = envnode->getNext())
            {
                EventEnvelope *envelope = (EventEnvelope *)envnode;

                if (!FMOD_strcmp(envelope->m_def->m_parameterdef->m_name, dstparameter->m_def->m_name))
                {
                    envelope->m_parameteri = dstparameter;
                    if (!dstparameter->m_envelope)
                    {
                        return FMOD_ERR_MEMORY;
                    }
                    
                    dstparameter->m_envelope[nextenv++] = envelope;
                }
            }

//AJS same for above?
            if (layer->m_controlparameter == srcparameter)
            {
                layer->m_controlparameter = dstparameter;
            }
        }

        dstparameter->addBefore(dstevent_impl->get_parameterhead());
    }

    int numproperties = get_userpropertyhead()->count();
    for (int property_count=0; property_count < numproperties; property_count++)
    {
        UserProperty *srcproperty = (UserProperty *)get_userpropertyhead()->getNodeByIndex(property_count);
        UserProperty *dstproperty = EventSystem_Object_Alloc(UserProperty);
        if (!dstproperty)
        {
            return FMOD_ERR_MEMORY;
        }

        result = dstproperty->init(srcproperty);
        if (result != FMOD_OK)
        {
            return result;
        }

        dstproperty->addBefore(dstevent_impl->get_userpropertyhead());
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::copyProperties(EventI *dstevent)
{
    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::setupInstance()
{
    for (LinkedListNode *parameternode = get_parameterhead()->getNext(); parameternode != get_parameterhead(); parameternode = parameternode->getNext())
    {
        CHECK_RESULT(((EventParameterI *)parameternode)->reset());
    }

    //AJS all user properties too?

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::load(File *file, unsigned int fileversion)
{
    FMOD_RESULT  result;
    unsigned int num_layers, num_parameters, num_properties, layer_count, parameter_count, property_count, name_len;
    unsigned short tmpshort;

    EventMemPool* projectpool = m_eventi->get_eventgroupi()->m_project->m_mempool;

    CHECK_RESULT(file->read(&num_layers, 4, 1));

    for (layer_count=0; layer_count < num_layers; layer_count++)
    {
        unsigned int  num_sounds, num_envelopes, sound_count, usessoftware;
        EventLayer   *eventlayer = EventMemPool_new(projectpool, EventLayer);
        if (!eventlayer)
        {
            return FMOD_ERR_MEMORY;
        }
        eventlayer->init();

        eventlayer->m_eventi = m_eventi;

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        m_eventi->set_mempoolsize(m_eventi->get_mempoolsize() + SimpleMemPool_memsize(sizeof(EventLayer)));
#endif
        if (fileversion >= 0x00270000)
        {
            // New files have no layer name in them
        }
        else
        {
            // Old files still have layer name so skip over it
            CHECK_RESULT(file->read(&name_len, 4, 1));
            CHECK_RESULT(file->seek(name_len, SEEK_CUR));
        }

        if (fileversion >= 0x001d0000)
        {
            unsigned short flags;
            CHECK_RESULT(file->read(&flags, 2, 1));
            eventlayer->m_flags = (unsigned int)flags;
        }
        else
        {
            CHECK_RESULT(file->read(&usessoftware, 4, 1));
            if (usessoftware)
            {
                eventlayer->m_flags |= EVENTLAYER_FLAGS_USESSOFTWARE;
            }
        }

		if (fileversion >= 0x00250000)
		{
			short priority;
			CHECK_RESULT(file->read(&priority, 2, 1));
			eventlayer->m_priority = (int)priority;
		}
		else
		{
			eventlayer->m_priority = -1;
		}

        if (fileversion >= 0x00270000)
        {
            /*
                Parameter index
            */
            CHECK_RESULT(file->read(&tmpshort, 2, 1));
            eventlayer->m_controlparameter = (EventParameterI *)((unsigned int)tmpshort);
        }
        else
        {
            /*
                Parameter name
            */
            CHECK_RESULT(file->read(&name_len, 4, 1));
            if (name_len > 1)
            {
                /*
                    This'll be dereferenced and freed later on
                */
                eventlayer->m_controlparameter = (EventParameterI *)EventSystem_Memory_Calloc(name_len);
                if (!eventlayer->m_controlparameter)
                {
                    return FMOD_ERR_MEMORY;
                }
                CHECK_RESULT(file->read(eventlayer->m_controlparameter, 1, name_len));
            }
            else
            {
                /*
                    No control parameter name 
                */
                eventlayer->m_controlparameter = 0;
                if (name_len == 1)
                {
                    CHECK_RESULT(file->seek(1, SEEK_CUR));
                }
            }
        }

        if (fileversion >= 0x001d0000)
        {
            CHECK_RESULT(file->read(&tmpshort, 2, 1));
            num_sounds = (unsigned int)tmpshort;
            CHECK_RESULT(file->read(&tmpshort, 2, 1));
            num_envelopes = (unsigned int)tmpshort;
        }
        else
        {
            CHECK_RESULT(file->read(&num_sounds, 4, 1));
            CHECK_RESULT(file->read(&num_envelopes, 4, 1));
        }

        for (sound_count=0; sound_count < num_sounds; sound_count++)
        {
            EventSoundDef *eventsounddef;
            EventSound    *eventsound;

            eventsounddef = EventMemPool_new(projectpool, EventSoundDef);
            if (!eventsounddef)
            {
                return FMOD_ERR_MEMORY;
            }

            eventsound = EventMemPool_new(projectpool, EventSound);
            if (!eventsound)
            {
                return FMOD_ERR_MEMORY;
            }

            eventsounddef->init();
            eventsound->init(eventsounddef);
            eventsounddef->m_refcnt++;

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
            m_eventi->set_mempoolsize(m_eventi->get_mempoolsize() + SimpleMemPool_memsize(sizeof(EventSound)));
#endif

            CHECK_RESULT(eventsound->loadFromFEV(file, fileversion));

            eventsound->m_layer  = eventlayer;
            eventsound->m_eventi = m_eventi;
            eventsound->addBefore(&eventlayer->m_soundhead);
        }

        if (num_envelopes)
        {
            CHECK_RESULT(loadEnvelopes(file, fileversion, eventlayer, num_envelopes));
        }
        CHECK_RESULT(eventlayer->dereferenceParentEnvelopes());

        eventlayer->addBefore(get_layerhead());
    }

    result = file->read(&num_parameters, 4, 1);
    if (result != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 46\n"));
        return result;
    }

    for (parameter_count=0; parameter_count < num_parameters; parameter_count++)
    {
        EventParameterDef *eventparameterdef;

        eventparameterdef = EventMemPool_new(projectpool, EventParameterDef);
        if (!eventparameterdef)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "eventparameterdef\n"));
            return FMOD_ERR_MEMORY;
        }

        eventparameterdef->init(0);

        if(fileversion >= 0x00410000)
        {
            // read name index; it will be looked up in the repository later
            CHECK_RESULT(file->read(&eventparameterdef->m_name.index(), 4, 1));
        }
        else
        {
            result = file->read(&name_len, 4, 1);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 47\n"));
                return result;
            }

            eventparameterdef->m_name = EventMemPool_newArray(projectpool, char, name_len);
            if (!eventparameterdef->m_name)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "eventparameterdef->m_name %d\n", name_len));
                return FMOD_ERR_MEMORY;
            }
            result = file->read(eventparameterdef->m_name, 1, name_len);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 48\n"));
                return result;
            }
        }

        if (fileversion < 0x00120000)
        {
            /*
                Read removed min/max values and ignore them
            */
            float dummy;
            result = file->read(&dummy, 4, 1);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 49 [dummy]\n"));
                return result;
            }
            result = file->read(&dummy, 4, 1);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 50 [dummy]\n"));
                return result;
            }
        }

        CHECK_RESULT(file->read(&eventparameterdef->m_velocity, 4, 1));
        CHECK_RESULT(file->read(&eventparameterdef->m_rangemin_original, 4, 1));
        CHECK_RESULT(file->read(&eventparameterdef->m_rangemax_original, 4, 1));

        if (fileversion >= 0x00100000)
        {
            result = file->read(&eventparameterdef->m_flags, 4, 1);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 54\n"));
                return result;
            }
        }
        else
        {
            unsigned int primary;
            result = file->read(&primary, 4, 1);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 54\n"));
                return result;
            }
            if (primary)
            {
                eventparameterdef->m_flags |= EVENTPARAMETERDEF_FLAGS_PRIMARY;
            }

            if (fileversion >= 0x000b0000)
            {
                int loopmode;

                result = file->read(&loopmode, 4, 1);
                if (result != FMOD_OK)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 54\n"));
                    return result;
                }
            
                if (loopmode == EVENTPARAMETER_LOOP_OFF)
                {
                    eventparameterdef->m_flags |= EVENTPARAMETERDEF_FLAGS_LOOP_OFF;
                }
                else if (loopmode == EVENTPARAMETER_LOOP_OFF_TERMINATE)
                {
                    eventparameterdef->m_flags |= EVENTPARAMETERDEF_FLAGS_LOOP_OFF_TERMINATE;
                }
                else if (loopmode == EVENTPARAMETER_LOOP_ON)
                {
                    eventparameterdef->m_flags |= EVENTPARAMETERDEF_FLAGS_LOOP_ON;
                }
            }
        }

        if (fileversion >= 0x00120000)
        {
            result = file->read(&eventparameterdef->m_seekspeed, 4, 1);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 54a\n"));
                return result;
            }
        }
        else
        {
            eventparameterdef->m_seekspeed = 0.0f;
        }

        result = file->read(&eventparameterdef->m_numenvelopes, 4, 1);
        if (result != FMOD_OK)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 55\n"));
            return result;
        }

        /*
            Sustain points
        */
        if (fileversion >= 0x000c0000)
        {
            result = file->read(&eventparameterdef->m_numsustainpoints, 4, 1);
            if (result != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 54a\n"));
                return result;
            }

            if (eventparameterdef->m_numsustainpoints)
            {
                eventparameterdef->m_sustainpoint = (float *)EventSystem_Memory_Alloc(sizeof(float) * eventparameterdef->m_numsustainpoints);
                if (!eventparameterdef->m_sustainpoint)
                {
                    return FMOD_ERR_MEMORY;
                }

                for (int sp_count=0; sp_count < eventparameterdef->m_numsustainpoints; sp_count++)
                {
                    result = file->read(&eventparameterdef->m_sustainpoint[sp_count], 4, 1);
                    if (result != FMOD_OK)
                    {
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 54b\n"));
                        return result;
                    }

                    if (eventparameterdef->m_sustainpoint[sp_count] > kEVENTPARAMETER_MAX)
                    {
                        eventparameterdef->m_sustainpoint[sp_count] = kEVENTPARAMETER_MAX;
                    }
                    if (eventparameterdef->m_sustainpoint[sp_count] < kEVENTPARAMETER_MIN)
                    {
                        eventparameterdef->m_sustainpoint[sp_count] = kEVENTPARAMETER_MIN;
                    }
                }
            }
            else
            {
                eventparameterdef->m_sustainpoint = 0;
            }
        }
        else
        {
            eventparameterdef->m_numsustainpoints = 0;
            eventparameterdef->m_sustainpoint     = 0;
        }

        EventParameterI   *eventparameteri;
        eventparameteri = EventMemPool_new(projectpool, EventParameterI);
        if (!eventparameteri)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "eventparameteri\n"));
            return FMOD_ERR_MEMORY;
        }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        m_eventi->set_mempoolsize(m_eventi->get_mempoolsize() + SimpleMemPool_memsize(sizeof(EventParameterI)));
#endif

        eventparameteri->init(eventparameterdef);
        eventparameterdef->m_refcnt++;

        eventparameteri->m_eventi = m_eventi;
        eventparameteri->addBefore(get_parameterhead());

        if (eventparameteri->m_def->m_flags & EVENTPARAMETERDEF_FLAGS_PRIMARY)
        {
            m_eventi->set_primary_parameteri(eventparameteri);
        }

        /*
            Construct the parameter's envelope array and backlink envelopes to this parameter
        */

        LinkedListNode *layernode;
        int             nextenv = 0;

        for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
        {
            EventLayer *layer = (EventLayer *)layernode;
            LinkedListNode *envnode;

            for (envnode = layer->m_envelopehead.getNext(); envnode != &layer->m_envelopehead; envnode = envnode->getNext())
            {
                EventEnvelope *envelope = (EventEnvelope *)envnode;

                if ((FMOD_UINT_NATIVE)envelope->m_def->m_parameterdef == parameter_count)
                {
                    envelope->m_def->m_parameterdef = eventparameteri->m_def;
                    envelope->m_parameteri = eventparameteri;
                    if (!eventparameteri->m_envelope)
                    {
                        return FMOD_ERR_MEMORY;
                    }
                    
                    eventparameteri->m_envelope[nextenv++] = envelope;
                }
            }

            if (fileversion >= 0x00270000)
            {
                if ((FMOD_UINT_NATIVE)layer->m_controlparameter == parameter_count)
                {
                    layer->m_controlparameter = eventparameteri;
                }
            }
            else
            {
                if (layer->m_controlparameter && !FMOD_strcmp((char *)layer->m_controlparameter, eventparameteri->m_def->m_name))
                {
                    EventSystem_Memory_Free(layer->m_controlparameter);
                    layer->m_controlparameter = eventparameteri;
                }
            }
        }
    }

    /*
        If any layer's controlparameter is still -1 then that means that either there's no parameters or the dereference failed.
        Either way we null out layer->m_controlparameter
    */
    {
        LinkedListNode *layernode;

        for (layernode = get_layerhead()->getNext(); layernode != get_layerhead(); layernode = layernode->getNext())
        {
            EventLayer *layer = (EventLayer *)layernode;

            if ((FMOD_UINT_NATIVE)layer->m_controlparameter == 0x0000ffff)
            {
                layer->m_controlparameter = 0;
            }
        }
    }

    result = file->read(&num_properties, 4, 1);
    if (result != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "file->read 56\n"));
        return result;
    }

    for (property_count=0; property_count < num_properties; property_count++)
    {
        UserProperty *property = EventSystem_Object_Alloc(UserProperty);
        if (!property)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "property 2\n"));
            return FMOD_ERR_MEMORY;
        }

        result = property->load(file, fileversion, projectpool);
        if (result != FMOD_OK)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::load", "property->load 2\n"));
            return result;
        }

        property->addBefore(get_userpropertyhead());
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::loadEnvelopes(File *file, unsigned int fileversion, EventLayer *eventlayer, int num_envelopes)
{
    int           envelope_count;
    unsigned int  name_len, num_points;
    char        **envelopename;     // Names of all the envelopes in this layer

    envelopename = (char **)FMOD_alloca(sizeof(char *) * num_envelopes);
    FMOD_memset(envelopename, 0, sizeof(char *) * num_envelopes);

    EventMemPool* projectpool = eventlayer->m_eventi->get_eventgroupi()->m_project->m_mempool;
    EventProjectI* project = eventlayer->m_eventi->get_eventgroupi()->m_project;

    eventlayer->m_envelopememory = EventMemPool_newArray(projectpool, EventEnvelope, num_envelopes);
    if (!eventlayer->m_envelopememory)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEnvelopes", "eventlayer->m_envelopememory\n"));
        return FMOD_ERR_MEMORY;
    }

    eventlayer->m_envelopedefmemory = EventMemPool_newArray(projectpool, EventEnvelopeDef, num_envelopes);
    if (!eventlayer->m_envelopedefmemory)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEnvelopes", "eventlayer->m_envelopedefmemory\n"));
        return FMOD_ERR_MEMORY;
    }

    for (envelope_count=0; envelope_count < num_envelopes; envelope_count++)
    {
        EventEnvelopeDef *eventenvelopedef = eventlayer->m_envelopedefmemory + envelope_count;

        eventenvelopedef->init();

        if (fileversion >= 0x00270000)
        {
            /*
                Read parent envelope index directly from file
            */
            CHECK_RESULT(file->read(&eventenvelopedef->m_parentindex, 4, 1));
        }
        else
        {
            /*
                Envelope name
            */
            CHECK_RESULT(file->read(&name_len, 4, 1));
            envelopename[envelope_count] = (char *)FMOD_alloca(name_len);
            if (!envelopename[envelope_count])
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEnvelopes", "envelopename[envelope_count] %d\n", name_len));
                return FMOD_ERR_MEMORY;
            }
            CHECK_RESULT(file->read(envelopename[envelope_count], 1, name_len));

            /*
                Parent envelope name
            */
            CHECK_RESULT(file->read(&name_len, 4, 1));
            if (name_len)
            {
                char *parentname = (char *)FMOD_alloca(name_len);
                if (!parentname)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEnvelopes", "parentname\n"));
                    return FMOD_ERR_MEMORY;
                }
                CHECK_RESULT(file->read(parentname, 1, name_len));

                /*
                    Find the parent envelope index by looking through already-loaded envelope names. Parent envelopes will always 
                    come before their children in an fev
                */
                bool found = false;

                for (int i=0; i < envelope_count; i++)
                {
                    if (!FMOD_strcmp(parentname, envelopename[i]))
                    {
                        eventenvelopedef->m_parentindex = (short)i;
                        found = true;
                        break;
                    }
                }

                if (!found)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEnvelopes", "eventenvelope->m_parentindex == -1\n"));
                    return FMOD_ERR_INTERNAL;
                }
            }
            else
            {
                /*
                    No parent envelope
                */
                eventenvelopedef->m_parentindex = -1;
            }
        }

        /*
            DSP unit name
        */
        CHECK_RESULT(file->read(&name_len, 4, 1));
        if (name_len)
        {
            eventenvelopedef->m_dsp_name = (char *)EventSystem_Memory_Calloc(name_len);
            if (!eventenvelopedef->m_dsp_name)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEnvelopes", "eventenvelopedef->m_dsp_name\n"));
                return FMOD_ERR_MEMORY;
            }
            CHECK_RESULT(file->read(eventenvelopedef->m_dsp_name, 1, name_len));

            if (fileversion >= 0x00270000)
            {
                /*
                    No need for this stuff, Designer writes out flags now
                */
            }
            else
            {
                /*
                    Translate old dsp name to new so old fev's still work
                */
                if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_SPEAKERSPREAD_OLDNAME))
                {
                    EventSystem_Memory_Free(eventenvelopedef->m_dsp_name);

                    eventenvelopedef->m_dsp_name = EventSystem_strdup(DSPUNIT_SPEAKERSPREAD_NAME);
                    if (!eventenvelopedef->m_dsp_name)
                    {
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEnvelopes", "eventenvelopedef->m_dsp_name DSPUNIT_SPEAKERSPREAD_NAME\n"));
                        return FMOD_ERR_MEMORY;
                    }
                }

                /*
                    Translate names to flags so we can throw the name string away
                */
                unsigned int oldflags = eventenvelopedef->m_flags;

                if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_VOLUME_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_VOLUME;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_PITCH_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_PITCH;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_PAN_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_PAN;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_TIMEOFFSET_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_TIMEOFFSET;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_SURROUNDPAN_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_SURROUNDPAN;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_SPEAKERSPREAD_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_SPEAKERSPREAD;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_REVERBLEVEL_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_REVERBLEVEL;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_REVERBBALANCE_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_REVERBBALANCE;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_3DPANLEVEL_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_3DPANLEVEL;
                }
                else if (!FMOD_strcmp(eventenvelopedef->m_dsp_name, DSPUNIT_SPAWNINTENSITY_NAME))
                {
                    eventenvelopedef->m_flags |= EVENTENVELOPEDEF_FLAGS_SPAWNINTENSITY;
                }

                /*
                    Only throw the string away if we successfully translated the name into a flag, 
                    otherwise keep the string around
                */
                if (oldflags != eventenvelopedef->m_flags)
                {
                    EventSystem_Memory_Free(eventenvelopedef->m_dsp_name);
                    eventenvelopedef->m_dsp_name = 0;
                }
            }
        }

        CHECK_RESULT(file->read(&eventenvelopedef->m_dsp_paramindex, 4, 1));

        if (fileversion >= 0x00260000)
        {
            unsigned int flags;
            CHECK_RESULT(file->read(&flags, 4, 1));
            flags &= ~EVENTENVELOPEDEF_FLAGS_CACHEVALID;
            eventenvelopedef->m_flags |= flags;
        }

		if (fileversion >= 0x00390000)
		{
			unsigned int exflags;
			CHECK_RESULT(file->read(&exflags, 4, 1));
            exflags &= ~EVENTENVELOPEDEF_EXFLAGS_USESDSP;
            eventenvelopedef->m_exflags |= exflags;

		}

        CHECK_RESULT(file->read(&num_points, 4, 1));

        eventenvelopedef->m_points = EventMemPool_newArray(projectpool, IndexPointer<EventEnvelopePoint>, num_points);
        if (!eventenvelopedef->m_points)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventGroupI::loadEnvelopes", "eventenvelopedef->m_points\n"));
            return FMOD_ERR_MEMORY;
        }

        if (projectpool->supportsType(TypeInfo<IndexPointer<EventEnvelopePoint> >::ID))
        {
            // memory came from project pool
            eventenvelopedef->m_exflags |= EVENTENVELOPEDEF_EXFLAGS_USINGPROJECTPOOL;
        }

        eventenvelopedef->m_pointcount = num_points;

        if(fileversion >= 0x00410000)
        {
            // read the point indices; these will be hooked up later
            for (unsigned int i = 0; i < num_points; i++)
            {
                CHECK_RESULT(file->read(&eventenvelopedef->m_points[i].index(), 4, 1));
            }

            eventenvelopedef->m_exflags |= EVENTENVELOPEDEF_EXFLAGS_USINGSHAREDPOINTS;
        }
        else
        {
            CHECK_RESULT(project->pointRepository().grow(num_points));

            for (unsigned int i = 0; i < num_points; i++)
            {
                EventEnvelopePoint* point;
                CHECK_RESULT(project->pointRepository().append(&point));

                eventenvelopedef->m_points[i] = point;

                CHECK_RESULT(file->read(&point->m_x, 4, 1));
                CHECK_RESULT(file->read(&point->m_y, 4, 1));

                if (fileversion >= 0x000d0000)
                {
                    CHECK_RESULT(file->read(&point->m_flags, 4, 1));
                }
                else
                {
                    point->m_flags = EVENTENVELOPEPOINT_FLAGS_BEZIER;
                }
            }
        }

        /*
            Parameter index - needs to be dereferenced to parameter pointer later on
        */
        int parameter;  

        // Can't read straight into eventenvelope->m_parameter because pointer could be 64 bit
        CHECK_RESULT(file->read(&parameter, 1, 4));
        eventenvelopedef->m_parameterdef = (EventParameterDef *)((FMOD_SINT_NATIVE)parameter);

        #ifdef PLATFORM_ENDIAN_BIG
        eventenvelopedef->m_parameterdef = (EventParameterDef *)((FMOD_UINT_NATIVE)FMOD_SWAPENDIAN_DWORD((FMOD_UINT_NATIVE)eventenvelopedef->m_parameterdef));
        #endif

        /*
            Read mapping method for the envelope, if present
        */
        if (fileversion >= 0x001a0000)     
        {
            CHECK_RESULT(file->read(&parameter, 1, 4));
            eventenvelopedef->m_mappingmethod = (parameter==0) ? MAPPING_VANILLA : MAPPING_SICENTRIC;
        }
        else
        {
            eventenvelopedef->m_mappingmethod = MAPPING_VANILLA; // legacy
        }

        EventEnvelope    *eventenvelope = eventlayer->m_envelopememory + envelope_count;

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        eventlayer->m_eventi->set_mempoolsize(eventlayer->m_eventi->get_mempoolsize() + SimpleMemPool_memsize(sizeof(EventEnvelope)));
#endif

        eventenvelope->init(eventenvelopedef);
        eventenvelopedef->m_refcnt++;

        /*
            If it's not one of these built-in effects then it must use a dsp unit
        */
        if (!((eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_VOLUME) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_PITCH) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_PAN) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_TIMEOFFSET) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_SURROUNDPAN) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_SPEAKERSPREAD) ||
              (eventenvelopedef->m_exflags & EVENTENVELOPEDEF_EXFLAGS_SPEAKER_MASK) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_REVERBLEVEL) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_REVERBBALANCE) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_SPAWNINTENSITY) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_OCCLUSION) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_3DPANLEVEL) ||
              (eventenvelopedef->m_flags & EVENTENVELOPEDEF_FLAGS_CHANNELMIX_MASK)))
        {
            eventenvelopedef->m_exflags |= EVENTENVELOPEDEF_EXFLAGS_USESDSP;
            eventlayer->m_flags         |= EVENTLAYER_FLAGS_USESDSP;
            
            m_eventi->set_flags(m_eventi->get_flags() | EVENT_FLAGS_USESDSP);
        }

        eventenvelope->addBefore(&eventlayer->m_envelopehead);
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::dereferenceSoundnames(int fileversion)
{
    LinkedListNode *layer_node, *sound_node;
    EventProjectI  *project;

    CHECK_RESULT(m_eventi->getProject(&project));

    for (layer_node = get_layerhead()->getNext(); layer_node != get_layerhead(); layer_node = layer_node->getNext())
    {
        EventLayer *eventlayer = (EventLayer *)layer_node;

        for (sound_node = eventlayer->m_soundhead.getNext(); sound_node != &eventlayer->m_soundhead; sound_node = sound_node->getNext())
        {
            EventSound *eventsound = (EventSound *)sound_node;

            CHECK_RESULT(project->dereferenceSoundname(fileversion, eventsound));

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
            if (eventsound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT)
            {
                m_eventi->set_mempoolsize(m_eventi->get_mempoolsize() + (SimpleMemPool_memsize(sizeof(EventSound)) * eventsound->m_def->m_sounddef->m_def->m_spawn_max));
            }
#endif
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::soundJustPlayed(EventSound *sound)
{
    sound->clearPending();
    if (sound->m_layer)
    {
        sound->m_layer->m_playcount++;
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::soundJustStopped(EventSound *sound)
{
    if (sound->m_layer)
    {
        sound->m_layer->m_playcount--;
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::useSoftware(EventSound *sound, bool *usesoftware)
{
    *usesoftware = (sound->m_layer ? ((sound->m_layer->m_flags & EVENTLAYER_FLAGS_USESSOFTWARE) != 0) : false);
    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::getPriority(EventSound *sound, int *priority)
{
    *priority = ((sound->m_layer->m_priority >= 0) ? sound->m_layer->m_priority : m_eventi->get_priority());
    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
FMOD_RESULT EventImplComplex::getTimeOffset(EventSound *sound, float *timeoffset)
{
    EventEnvelope *envelope_timeoffset = sound->m_layer ? sound->m_layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_TIMEOFFSET) : 0;

    if (envelope_timeoffset && !(envelope_timeoffset->m_def->m_flags & EVENTENVELOPEDEF_FLAGS_MUTE))
    {
        float v;
        CHECK_RESULT(envelope_timeoffset->m_def->getValue(envelope_timeoffset->m_parameteri->m_value, &v));
        *timeoffset = (std2si_timeoffset(v) + m_eventi->get_timeoffset());
    }
    else
    {
        *timeoffset = m_eventi->get_timeoffset();
    }

    return FMOD_OK;
}
#endif


FMOD_RESULT EventImplComplex::getChannelGroup(EventSound *sound, ChannelGroup **channelgroup)
{
    *channelgroup = sound->m_layer->m_channelgroup;
    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::hasPanEnvelope(EventSound *sound, bool *haspanenvelope)
{
    *haspanenvelope = (sound->m_layer->getEnvelope(EVENTENVELOPEDEF_FLAGS_PAN) != 0);
    return FMOD_OK;
}

FMOD_RESULT EventImplComplex::hasSpeakerLevelEnvelope(EventSound *sound, bool *hasenvelope)
{
    if (!hasenvelope)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *hasenvelope = false;

    for (LinkedListNode *envelopenode = sound->m_layer->m_envelopehead.getNext(); envelopenode != &sound->m_layer->m_envelopehead; envelopenode = envelopenode->getNext())
    {
        EventEnvelope *eventenvelope = (EventEnvelope *)envelopenode;

        if (eventenvelope->m_def->m_dsp_name)
        {
            if (!FMOD_strcmp(eventenvelope->m_def->m_dsp_name, DSPUNIT_SPEAKERLEVEL_NAME))
            {
                *hasenvelope = true;
                break;
            }
        }
    }

    return FMOD_OK;
}

FMOD_RESULT EventImplComplex::getSound(int layerindex, int soundpos, EventSound **sound)
{
    bool            found = false;
    EventLayer     *layer = 0;
    EventSound     *s     = 0;
    LinkedListNode *node;

    *sound = 0;

    layer = (EventLayer *)get_layerhead()->getNodeByIndex(layerindex);
    if (!layer)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    found = false;

    for (node = layer->m_soundhead.getNext(); node != &layer->m_soundhead; node = node->getNext())
    {
        if (g_eventsystemi->getSoundPosInLayer((EventSound *)node, layer) == soundpos)
        {
            found = true;
            break;
        }
    }

    if (!found)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *sound = (EventSound *)node;

    return FMOD_OK;
}


FMOD_RESULT EventImplComplex::rescheduleSounds()
{
    for(LinkedListNode *node = get_layerhead()->getNext(); node != get_layerhead();
        node = node->getNext())
    {
        EventLayer *layer = (EventLayer *)node;

        CHECK_RESULT(layer->rescheduleSounds());
    }

    return FMOD_OK;
}

FMOD_RESULT EventImplComplex::replacePreviousSoundPointers(EventSound *oldsound, EventSound *newsound)
{
    CHECK_RESULT(oldsound->m_layer->replacePreviousPointers(oldsound, newsound));

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventImplComplex::getMemoryUsedImpl(MemoryTracker *tracker)
{
    LinkedListNode *node;

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (m_eventi->get_mempool())
    {
        // It's an instance so it's all pooled
    }
    else
    {
        // It's a parent so it's not pooled
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE_COMPLEX, sizeof(*this));
    }
#else
    //AJS tool...
#endif

    for (node = m_layerhead.getNext(); node != &m_layerhead; node = node->getNext())
    {
        EventLayer *eventlayer = (EventLayer *)node;
        CHECK_RESULT(eventlayer->getMemoryUsed(tracker));
    }

    for (node = m_parameterhead.getNext(); node != &m_parameterhead; node = node->getNext())
    {
        EventParameterI *eventparameter = (EventParameterI *)node;
        CHECK_RESULT(eventparameter->getMemoryUsed(tracker));
    }

    for (node = m_userpropertyhead.getNext(); node != &m_userpropertyhead; node = node->getNext())
    {
        UserProperty *userproperty = (UserProperty *)node;
        CHECK_RESULT(userproperty->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif

}
