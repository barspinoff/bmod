/*
    fmod_eventimpl_simple.cpp - Simple event implementation class
    Copyright (c), Firelight Technologies Pty, Ltd. 2008-2009.
*/

#ifndef _FMOD_AUTOCLEANUP_H
#include "fmod_autocleanup.h"
#endif
#ifndef __FMOD_EVENTIMPL_SIMPLE_H__
#include "fmod_eventimpl_simple.h"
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
#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
#endif
#ifndef _FMOD_3D_H
#include "fmod_3d.h"
#endif
#ifndef _FMOD_SOUNDI_H
#include "fmod_soundi.h"
#endif
#ifndef _FMOD_REVERBI_H
#include "fmod_reverbi.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif
#ifndef _FMOD_SYSTEMI_H
#include "fmod_systemi.h"
#endif

#include <stdlib.h>
#include <string.h>

namespace FMOD
{


EventImplSimple::EventImplSimple() : EventImpl()
{
    m_sound = 0;
    m_flags = 0;
}


FMOD_RESULT EventImplSimple::release(EventMemPool* pool)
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


FMOD_RESULT EventImplSimple::releaseData(EventMemPool* pool)
{
    if (m_sound)
    {
        /*
            If this is a pooled instance, don't try to free it's EventSound's m_def - we don't really own it
        */
        m_sound->release(pool, !((m_eventi->get_exflags() & EVENT_EXFLAGS_POOLEDINSTANCE) != 0));
    }

    return FMOD_OK;
}

FMOD_RESULT EventImplSimple::unloadAllSounds()
{
    if (m_sound)
    {
        if (m_sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF ||
            m_sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
        {
            CHECK_RESULT(m_sound->unload());
        }
        else
        {
            // unload children
            for (LinkedListNode *oneshot = m_sound->m_oneshothead.getNext();
                 oneshot != &m_sound->m_oneshothead;
                 oneshot = oneshot->getNext())
            {
                CHECK_RESULT(((EventSound *)oneshot)->unload());
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::updateTimeParameters(unsigned int delta)
{
    //AJS need this?
    return (m_eventi->get_flags() & EVENT_FLAGS_PLAYING) ? m_eventi->update() : FMOD_OK;
}


FMOD_RESULT EventImplSimple::update(unsigned int elapsed_time, unsigned int updateflags)
{
    FMOD_RESULT         result;
    bool                oneshotsplaying = false, oneshotevent_stillplaying = false, allsoundsready = true;
    EventSound         *oneshotsound = 0;

    //AJS

    FMOD_UINT64 sound_end = 0;
    EventSound *latest_sound = 0;
    if(m_eventi->isSampleAccurate())
    {
        CHECK_RESULT(m_sound->getLatestEndTime(&sound_end, &latest_sound));
    }

    EventSound *sound = m_sound;

    if ((sound->m_flags & (EVENTSOUND_MASK_PLAYING | EVENTSOUND_FLAGS_LOOP_PLAYTOEND)) == (EVENTSOUND_FLAGS_PLAYING | EVENTSOUND_FLAGS_LOOP_PLAYTOEND))
    {
        bool actuallyplaying = false;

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
            oneshotevent_stillplaying = true;
        }
        else
        {
            sound->m_flags &= ~EVENTSOUND_MASK_PLAYING;
        }
    }

    if (sound->m_notreadysound)
    {
        allsoundsready = false;
    }


    //AJS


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
        isplaying = true;
    }


    //AJS
    bool software = false;
    if(sound)
    {
        CHECK_RESULT(useSoftware(sound, &software));
    }

    if (!isplaying)
    {
        if(!software && sound->isWaitPrevious() && sound->isSoundPlaying())
        {
            // don't play the sound
        }
        else if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF || sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
        {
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
                // update the spawn timer
                float timer_delta = (float)elapsed_time;

#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
                timer_delta *= m_eventi->get_spawn_intensity_final();
#endif

                sound->m_spawn_timer -= timer_delta;
            }

            /*
                If we are not exceeding maximum concurrent or spawn count
            */
            if ((sound->m_spawn_current < sound->m_def->m_sounddef->m_def->m_spawn_max) &&
                ((sound->m_def->m_sounddef->m_def->m_spawncount == 0) || ((sound->m_def->m_sounddef->m_def->m_spawncount != 0) && (sound->m_spawncount_count < sound->m_def->m_sounddef->m_def->m_spawncount))))
            {
                oneshotsound = 0;
                bool  do_spawn = false;

                if(spawnmax <= 0 || spawnmin > spawnmax)
                {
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
                    If spawn try to find a free oneshot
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
                    sound = 0;
                }
            }
            else
            {
                sound = 0;
            }
        }
    }
    else
    {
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
            result = updateSound(sound, updateflags);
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

                    if(sound->isWaitPrevious() && sound_end != 0)
                    {
                        FMOD_UINT64P tmp;
                        tmp.mValue  = sound_end;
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


    //AJS

/*AJS
    if (stop_this_sound)
    {
        if (sound->m_channel && m_eventi->get_eventcallback())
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
AJS*/

    //AJS
    sound = m_sound;


    if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT)
    {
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
                        result = sound->m_channel->getPaused(&paused);
                        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
                        {
                            return result;
                        }

                        if (paused)
                        {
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
                    result = updateSound(oneshotsound, updateflags);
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


    //AJS

    m_eventi->set_flags(m_eventi->get_flags() & ~EVENT_FLAGS_ONESHOTSPLAYING);
    m_eventi->set_flags(m_eventi->get_flags() | (oneshotsplaying ? EVENT_FLAGS_ONESHOTSPLAYING : 0));

    /*
        Reset only those update flags that were set at the start of this function (i.e. not ones that may have
        been set when we were halfway through it)
    */
    m_eventi->set_flags(m_eventi->get_flags() & ~updateflags);


    //AJS

    if ((m_eventi->get_flags() & EVENT_FLAGS_ONESHOT) && !oneshotevent_stillplaying && !(m_eventi->get_flags() & EVENT_FLAGS_LOADING) && allsoundsready)
    {
        m_eventi->stop(true);
    }
    else if (m_eventi->get_flags() & EVENT_FLAGS_FAILED_MAXSTREAMS)
    {
        m_eventi->stop();
        m_eventi->set_flags(m_eventi->get_flags() & ~EVENT_FLAGS_FAILED_MAXSTREAMS);
        return FMOD_ERR_EVENT_MAXSTREAMS;
    }


    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::updateSound(EventSound *sound, unsigned int updateflags)
{
    FMOD_RESULT     result;
    float           pan, speaker_spread, panlevel, distance_filter_center_freq;
    bool            auto_distance_filtering;
    float           final_freq, envelope_pitch, sounddef_pitch, sounddefault_freq;
    float           final_volume, sound_volume, envelope_volume, sounddef_volume, sounddefault_volume;
    bool            updatepan = false; 
    EventSoundDef  *def = sound->m_def;

    sound_volume    = def->m_volume;
    sounddef_volume = sound->m_sounddefvolume;
    envelope_volume = 1.0f;
    sounddef_pitch  = sound->m_sounddefpitch;
    envelope_pitch  = 1.0f;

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

#ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
    speaker_spread = m_eventi->get_speakerspread();
#else
    speaker_spread = 0.0f;
#endif

#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
    panlevel = m_eventi->get_3dpanlevel();
#else
    panlevel = 1.0f;
#endif

#ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
    auto_distance_filtering = m_eventi->get_auto_distance_filtering();
    distance_filter_center_freq = m_eventi->get_distance_filter_center_freq();
#else
    auto_distance_filtering = true;
    distance_filter_center_freq = 0;
#endif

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
    final_freq += def->m_finetune;

    if (sound->m_channel != sound->m_last_channel)
    {
        sound->m_last_volume  = -666.0f;
        sound->m_last_freq    = -666.0f;
        sound->m_last_pan     = -666.0f;
        sound->m_last_channel = sound->m_channel;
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

        result = sound->m_channel->set3DDistanceFilter(auto_distance_filtering, 0, distance_filter_center_freq);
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


FMOD_RESULT EventImplSimple::createDSPNetwork()
{
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::releaseDSPNetwork()
{
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::createStreams(FMOD_EVENT_MODE eventmode)
{
    EventI *parentevent = m_eventi->get_original() ? m_eventi->get_original() : m_eventi;

    for (int i=0; i < parentevent->get_numsoundbanks(); i++)
    {
        SoundBank *soundbank = parentevent->get_soundbank()[i];

        if ((soundbank->m_mode & FMOD_CREATESTREAM) && !m_eventi->getBankLoaded(i))
        {
            int numsoundbankrefs_sw = parentevent->get_numsoundbankrefs()[i] & 0xffff;
            int numsoundbankrefs_hw = (parentevent->get_numsoundbankrefs()[i] >> 16) & 0xffff;

            for (int j=0; j < (numsoundbankrefs_sw + numsoundbankrefs_hw); j++)
            {
                bool      usesoftware = (j < numsoundbankrefs_sw) || (m_eventi->get_flags() & EVENT_FLAGS_FORCESOFTWARE);
                FMOD_MODE mode        = (FMOD_MODE)(m_eventi->get_mode() | (usesoftware ? FMOD_SOFTWARE : FMOD_HARDWARE));

                CHECK_RESULT(soundbank->createStreamInstance(mode, eventmode, m_eventi, m_eventi->get_eventgroupi()));
            }

            m_eventi->setBankLoaded(i, true);
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::stop()
{
    FMOD_RESULT result;
    EventSound *sound = m_sound;

    if (m_eventi->get_flags() & EVENT_FLAGS_USESDSP && m_eventi->get_exflags() & EVENT_EXFLAGS_EFFECTS_AFFECT_REVERB)
    {
        FMOD::DSP *dsp;

        result = m_eventi->get_channelgroup()->getDSPHead(&dsp);
        if (result == FMOD_OK && dsp)
        {
            dsp->disconnectAll(false, true);
        }
    }
    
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

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::buildSoundBankList()
{
    int            i, j, bankindex, entryindex, num_unique_sounddefs = 0, num_unique_banks = 0, max_sounddefs = 0, max_banks;
    SoundBank    **bank_array;
    int           *bankrefcnt_array;
    SoundDef     **sounddef_array       = 0;
    int           *sounddefrefcnt_array = 0;
    int          **bankentry_array      = 0;
    EventProjectI *project;

    CHECK_RESULT(m_eventi->getProject(&project));
    max_banks        = project->m_soundbankhead.count();
    bank_array       = (SoundBank **)FMOD_alloca(sizeof(SoundBank *) * max_banks);
    bankrefcnt_array = (int *)FMOD_alloca(sizeof(int) * max_banks);

    FMOD_memset(bankrefcnt_array, 0, sizeof(int) * max_banks);
    FMOD_memset(bank_array, 0, sizeof(SoundBank *) * max_banks);

    max_sounddefs = 1;

    sounddef_array = (SoundDef **)FMOD_alloca(sizeof(SoundDef *) * max_sounddefs);
    FMOD_memset(sounddef_array, 0, sizeof(SoundDef *) * max_sounddefs);

    sounddefrefcnt_array = (int *)FMOD_alloca(sizeof(int) * max_sounddefs);
    FMOD_memset(sounddefrefcnt_array, 0, sizeof(int) * max_sounddefs);



    /*
        Make an array of unique SoundDefs and a count of how many references there are to them
    */
    SoundDef *sounddef = m_sound->m_def->m_sounddef;

    int sounddefref_sw = 0;
    int sounddefref_hw = 0;

    sounddef_array[0] = sounddef;

    if (m_flags & EVENTIMPLSIMPLE_FLAGS_SOFTWARE)
    {
        sounddefref_sw++;
    }
    else
    {
        sounddefref_hw++;
    }

    sounddefrefcnt_array[0] = (sounddefref_hw << 16) | (sounddefref_sw & 0xffff);

    num_unique_sounddefs++;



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

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::updateEnvelopes(void *param)
{
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getLengthMs(int *length)
{
    EventSound *sound      = m_sound;
	int         numentries = sound->m_def->m_sounddef->m_numentries;

    /*
        If any sounds at all are looping then we can't calculate the length
    */
    if (sound->m_def->m_loopcount == -1 && (sound->m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF || sound->m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND))
    {
        *length = -1;
        return FMOD_OK;
    }
    else if (!sound->m_def->m_sounddef->m_def->m_spawncount &&              /* This is a successive loop sound or granular sound with an infinite total grain count. */
              sound->m_def->m_sounddef->m_def->m_spawntime_min > 0 && 
              sound->m_def->m_sounddef->m_def->m_spawntime_max > 0)
    {
        *length = -1;
        return FMOD_OK;
    }

    /*
        Get longest waveform entry lengthms
    */

	for (int i = 0; i < numentries; ++i)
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

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getPositionMs(unsigned int *position)
{
#if 0
    /*
        Hm problem with this is that it resets to 0 with looping, and also random spawn sound defs?
    */
    m_sound->m_channel->getPosition(position, FMOD_TIMEUNIT_MS);

    for (LinkedListNode *oneshotnode = m_sound->m_oneshothead.getNext(); oneshotnode != &m_sound->m_oneshothead; oneshotnode = oneshotnode->getNext())
    {
        ((EventSound *)oneshotnode)->m_channel->getPosition(position, FMOD_TIMEUNIT_MS);
    }
#else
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
        FMOD_UINT64P dspclockMs;
        CHECK_RESULT(EventI::getDSPClockMs(&dspclockMs));

        if (systemi->mDSPClockTimeStamp)
        {
            *position += ((dspclockMs.mHi - m_eventi->get_lastdspclock().mHi) + (currenttime - systemi->mDSPClockTimeStamp));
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
    float timeoffset = .0f;
#endif
    *position += (int)(0.5f + 1000.0f * timeoffset);

#endif

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getChannelsPlaying(int *channelsplaying)
{
    EventI *event = m_eventi;
    int     ch    = 0;

    if (!channelsplaying)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *channelsplaying = 0;

    if (m_sound)
    {
        ch += m_sound->m_channel ? 1 : 0;

        for (LinkedListNode *oneshotnode = m_sound->m_oneshothead.getNext(); oneshotnode != &m_sound->m_oneshothead; oneshotnode = oneshotnode->getNext())
        {
            ch += ((EventSound *)oneshotnode)->m_channel ? 1 : 0;
        }

        *channelsplaying = ch;
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getAudibility(float *volume)
{
	if (!volume)
	{
		return FMOD_ERR_INVALID_PARAM;
	}

	float tmpVol = 0;

	ChannelGroup *channelgroup = m_eventi->get_channelgroup();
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

	*volume = tmpVol;

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::estimateAudibility(float *volume)
{
	if (!volume)
	{
		return FMOD_ERR_INVALID_PARAM;
	}

    *volume = m_sound->m_def->m_volume;

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::start()
{
    EventSound *sound = m_sound;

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

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getParameter(const char *name, EventParameter **parameter)
{
    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplSimple::getParameterByIndex(int index, EventParameter **parameter)
{
    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplSimple::getParameterWithDef(EventParameterDef *def,
                                                 EventParameterI **parameter)
{
    return FMOD_ERR_INTERNAL;
}


FMOD_RESULT EventImplSimple::getNumParameters(int *numparameters)
{
    *numparameters = 0;
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::setMode()
{
    return m_sound->setMode(m_eventi->get_mode());
}


FMOD_RESULT EventImplSimple::setMinMaxDistance()
{
    return m_sound->setMinMaxDistance(m_eventi->get_mindistance(), m_eventi->get_maxdistance());
}


#ifdef FMOD_EVENT_SUPPORT_CONES
FMOD_RESULT EventImplSimple::set3DConeSettings()
{
    return m_sound->set3DConeSettings(m_eventi->get_cone_inside_angle(), m_eventi->get_cone_outside_angle(), m_eventi->get_cone_outside_volume());
}
#endif


#ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
FMOD_RESULT EventImplSimple::set3DDopplerScale()
{
    return m_sound->set3DDopplerScale(m_eventi->get_doppler_factor());
}
#endif


#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
FMOD_RESULT EventImplSimple::setReverbWetLevelDB()
{
    return m_sound->setReverbWetLevelDB(m_eventi->get_reverbwetlevel_db());
}
#endif


#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
FMOD_RESULT EventImplSimple::setReverbDryLevelDB()
{
    return m_sound->setReverbDryLevelDB(m_eventi->get_reverbdrylevel_db());
}
#endif


FMOD_RESULT EventImplSimple::getProperty(const char *propertyname, void *value)
{
    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplSimple::getPropertyByIndex(int propertyindex, void *value)
{
    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplSimple::setProperty(const char *propertyname, void *value)
{
    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplSimple::setPropertyByIndex(int propertyindex, void *value)
{
    return FMOD_ERR_EVENT_NOTFOUND;
}


FMOD_RESULT EventImplSimple::getNumProperties(int *numproperties)
{
    *numproperties = 0;
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getPropertyInfo(int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type)
{
    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventImplSimple::set3DAttributes()
{
    FMOD_VECTOR pos;
    FMOD_Vector_Add(m_eventi->get_pos(), &m_sound->m_sounddefoffset, &pos);

    return m_sound->set3DAttributes(&pos, m_eventi->get_vel(), m_eventi->get_orientation());
}


FMOD_RESULT EventImplSimple::setReverbProperties()
{
    FMOD_REVERB_CHANNELPROPERTIES prop;
    int         reverbwetlevel_mb, reverbdrylevel_mb;
    FMOD_RESULT result;
    FMOD::DSP *dsp = 0;

#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
    reverbwetlevel_mb = dBToReverbLevel(m_eventi->get_reverbwetlevel_db());
    reverbdrylevel_mb = dBToReverbLevel(m_eventi->get_reverbdrylevel_db());
#else
    reverbwetlevel_mb = dBToReverbLevel(0.0f);
    reverbdrylevel_mb = dBToReverbLevel(0.0f);
#endif

    FMOD_memset(&prop, 0, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
    if (m_eventi->get_flags() & EVENT_FLAGS_USESDSP && m_eventi->get_exflags() & EVENT_EXFLAGS_EFFECTS_AFFECT_REVERB)
    {            
          m_eventi->get_channelgroup()->getDSPHead(&dsp);    
    }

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

            result = m_sound->m_channel->setReverbProperties(&prop);
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED && result != FMOD_ERR_REVERB_INSTANCE)
            {
                return result;
            }

            for (LinkedListNode *oneshotsoundnode = m_sound->m_oneshothead.getNext(); oneshotsoundnode != &m_sound->m_oneshothead; oneshotsoundnode = oneshotsoundnode->getNext())
            {
                EventSound *oneshotsound = (EventSound *)oneshotsoundnode;

                result = oneshotsound->m_channel->setReverbProperties(&prop);
                if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED && result != FMOD_ERR_REVERB_INSTANCE)
                {
                    return result;
                }
            }
        }
    }
    else
    {
        result = m_sound->m_channel->getReverbProperties(&prop);

        prop.Room   = reverbwetlevel_mb;
        prop.Direct = reverbdrylevel_mb;
        prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE0 |
                      FMOD_REVERB_CHANNELFLAGS_INSTANCE1 |
                      FMOD_REVERB_CHANNELFLAGS_INSTANCE2 |
                      FMOD_REVERB_CHANNELFLAGS_INSTANCE3; 

        result = m_sound->m_channel->setReverbProperties(&prop);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED)
        {
            return result;
        }

        for (LinkedListNode *oneshotsoundnode = m_sound->m_oneshothead.getNext(); oneshotsoundnode != &m_sound->m_oneshothead; oneshotsoundnode = oneshotsoundnode->getNext())
        {
            EventSound *oneshotsound = (EventSound *)oneshotsoundnode;

            result = oneshotsound->m_channel->setReverbProperties(&prop);
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED && result != FMOD_ERR_REVERB_INSTANCE)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::accept( EventDataVisitor* visitor )
{
    return visitor->visitEventImplSimple(this);
}


FMOD_RESULT EventImplSimple::getState(FMOD_EVENT_STATE *state)
{
    FMOD_RESULT result;
    EventSound *sound = m_sound;
    bool        isplaying;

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

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::willTerminate(int *will_terminate) const
{
    if(!will_terminate)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *will_terminate = m_eventi->get_flags() & EVENT_FLAGS_ONESHOT ? WILLTERMINATE_YES
                                                                  : WILLTERMINATE_NO;

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getParameterByIndexInternal(int index, EventParameterI **eventparameteri)
{
    *eventparameteri = 0;
    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventImplSimple::duplicateEvent(EventI *dstevent, SimpleMemPool *mempool)
{
    FMOD_RESULT      result;
    EventImplSimple *dstevent_impl = (EventImplSimple *)dstevent->get_impl();
    EventSound      *srcsound      = m_sound;

    dstevent_impl->m_flags = m_flags;

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    EventSound *dstsound = EventMemPool_new(mempool, EventSound);
#else
    EventSound *dstsound = EventSystem_Object_Alloc(EventSound);
#endif
    if (!dstsound)
    {
        return FMOD_ERR_MEMORY;
    }


//AJS====================================
//#if 0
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

    dstsound->m_flags  = srcsound->m_flags;
    dstsound->m_layer  = 0;
    dstsound->m_eventi = dstevent;
//#endif
//AJS====================================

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

    dstevent_impl->m_sound = dstsound;

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::copyProperties(EventI *dstevent)
{
    EventImplSimple *dstevent_impl = (EventImplSimple *)dstevent->get_impl();
    EventSound      *srcsound      = m_sound;
    EventSound      *dstsound      = dstevent_impl->m_sound;

    dstevent_impl->m_flags = m_flags;

//AJS    dstsound->init(srcsound->m_def);
//AJS    dstsound->m_def->m_refcnt++;            //AJS ???


    dstsound->m_def = srcsound->m_def;
//AJS    dstsound->m_def->m_refcnt++;

    //AJS any other properties/members need to be set here?

    /*
        Do for oneshot sounds too
    */
    for (LinkedListNode *oneshotsoundnode = dstsound->m_oneshothead.getNext(); oneshotsoundnode != &dstsound->m_oneshothead; oneshotsoundnode = oneshotsoundnode->getNext())
    {
        EventSound *oneshotsound = (EventSound *)oneshotsoundnode;
        oneshotsound->m_def      = srcsound->m_def;
//AJS
//AJS        oneshotsound->m_def->m_refcnt++;
    }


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
    dstsound->shuffle();

    dstsound->m_flags  = srcsound->m_flags;
    dstsound->m_layer  = 0;
    dstsound->m_eventi = dstevent;

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::setupInstance()
{
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::load(File *file, unsigned int fileversion)
{
    EventSoundDef *eventsounddef;
    EventSound    *eventsound;

    CHECK_RESULT(file->read(&m_flags, 4, 1));

    EventMemPool* pool = m_eventi->get_eventgroupi()->m_project->m_mempool;

    eventsounddef = EventMemPool_new(pool, EventSoundDef);
    if (!eventsounddef)
    {
        return FMOD_ERR_MEMORY;
    }

    AutoReleasePooled<EventSoundDef> eventsounddef_cleanup(pool, eventsounddef);

    eventsound = EventMemPool_new(pool, EventSound);
    if (!eventsound)
    {
        return FMOD_ERR_MEMORY;
    }

    AutoReleasePooled<EventSound> eventsound_cleanup(pool, eventsound);
    
    eventsounddef->init();
    eventsound->init(eventsounddef);
    eventsounddef_cleanup.releasePtr(); // EventSound::release will take care of it now
    eventsounddef->m_refcnt++;        

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    m_eventi->set_mempoolsize(m_eventi->get_mempoolsize() + SimpleMemPool_memsize(sizeof(EventSound)));
#endif
    
    eventsound->m_eventi = m_eventi;    // m_eventi is checked on release (required for auto cleanup)

    CHECK_RESULT(eventsound->loadFromFEV(file, fileversion));

    eventsound_cleanup.releasePtr();

    m_sound = eventsound;

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::dereferenceSoundnames(int fileversion)
{
    EventProjectI *project;
    CHECK_RESULT(m_eventi->getProject(&project));

    CHECK_RESULT(project->dereferenceSoundname(fileversion, m_sound));

    //AJS needs to be here so it's after the dereference
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (m_sound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT)
    {
        m_eventi->set_mempoolsize(m_eventi->get_mempoolsize() + (SimpleMemPool_memsize(sizeof(EventSound)) * m_sound->m_def->m_sounddef->m_def->m_spawn_max));
    }
#endif


    /*
        Set simple events' oneshot property to reflect the sound's loop mode
        This avoids dead events hanging around if the sound is oneshot
    */
    if (m_sound->willTerminate())
    {
        m_eventi->set_flags(m_eventi->get_flags() | EVENT_FLAGS_ONESHOT);
    }
    else
    {
        m_eventi->set_flags(m_eventi->get_flags() & ~EVENT_FLAGS_ONESHOT);
    }

    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::soundJustPlayed(EventSound *sound)
{
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::soundJustStopped(EventSound *sound)
{
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::useSoftware(EventSound *sound, bool *usesoftware)
{
    *usesoftware = ((m_flags & EVENTIMPLSIMPLE_FLAGS_SOFTWARE) != 0);
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getPriority(EventSound *sound, int *priority)
{
    *priority = m_eventi->get_priority();
    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
FMOD_RESULT EventImplSimple::getTimeOffset(EventSound *sound, float *timeoffset)
{
    *timeoffset = m_eventi->get_timeoffset();
    return FMOD_OK;
}
#endif


FMOD_RESULT EventImplSimple::getChannelGroup(EventSound *sound, ChannelGroup **channelgroup)
{
    *channelgroup = m_eventi->get_channelgroup();
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::hasPanEnvelope(EventSound *sound, bool *haspanenvelope)
{
    *haspanenvelope = false;
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::hasSpeakerLevelEnvelope(EventSound *sound, bool *hasenvelope)
{
    *hasenvelope = false;
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::getSound(int layerindex, int soundpos, EventSound **sound)
{
    *sound = m_sound;
    return FMOD_OK;
}


FMOD_RESULT EventImplSimple::rescheduleSounds()
{
    CHECK_RESULT(m_sound->setReschedulePending());
    CHECK_RESULT(m_sound->rescheduleAll());

    return FMOD_OK;
}

FMOD_RESULT EventImplSimple::replacePreviousSoundPointers(EventSound *oldsound, EventSound *newsound)
{
    CHECK_RESULT(oldsound->replacePreviousPointers(oldsound, newsound));

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventImplSimple::getMemoryUsedImpl(MemoryTracker *tracker)
{
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (m_eventi->get_mempool())
    {
        // It's an instance so it's all pooled
    }
    else
    {
        // It's a parent so it's not pooled
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE_SIMPLE, sizeof(*this));
    }
#else
    //AJS tool...
#endif

    if (m_sound)
    {
        CHECK_RESULT(m_sound->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif

}
