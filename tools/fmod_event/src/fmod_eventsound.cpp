/*
    fmod_eventsound.cpp - Event sound classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
#endif
#ifndef _FMOD_3D_H
#include "fmod_3d.h"
#endif
#ifndef _FMOD_SOUNDI_H
#include "fmod_soundi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef __FMOD_EVENTLAYER_H__
#include "fmod_eventlayer.h"
#endif
#ifndef _FMOD_DSPI_H
#include "fmod_dspi.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif

namespace FMOD
{

EventSound::EventSound()
{
    init(0);
}


FMOD_RESULT EventSound::init(EventSoundDef *that)
{
    m_def              = that;
    m_layer            = 0;
    m_previous_sound   = 0;
    m_eventi           = 0;
    m_flags            = EVENTSOUND_FLAGS_LOOP_ONESHOT;
    m_sound            = 0;
    m_notreadysound    = false;
    m_dsp              = 0;
    m_channel          = 0;
    m_last_channel     = (Channel *)666;
    m_nextentryindex   = -1;
    m_lastentryindex   = -1;
    m_entryindex       = -1;
    m_shuffletable     = 0;
    m_shuffleindex     = -1;
    m_shufflesize      = 0;
    m_spawn_timer      = 0;
    m_spawn_current    = 0;
    m_parentsound      = 0;
    m_sounddefvolume   = 1.0f;
    m_sounddefpitch    = 0.0f;
    FMOD_Vector_Set(&  m_sounddefoffset, 0.0f, 0.0f, 0.0f);
    m_last_volume      = -666.0f;
    m_last_freq        = -666.0f;
    m_last_pan         = -666.0f;
    m_stream_time      = 0;
    m_rampdowntime     = 0xffffffff;
    m_spawncount_count = 0;
    m_triggerdelay_timer = 0;

    return FMOD_OK;
}


FMOD_RESULT EventSound::release(EventMemPool* pool, bool releasedef)
{
    FMOD_RESULT     result;
    LinkedListNode *node, *nextnode;

    result = unload();
    if (result != FMOD_OK)
    {
        return result;
    }

    if (m_def && releasedef)
    {
        if (--m_def->m_refcnt == 0)
        {
            CHECK_RESULT(m_def->release(pool));
        }
    }

    for (node = m_oneshothead.getNext(); node != &m_oneshothead; node = nextnode)
    {
        nextnode = node->getNext();

        result = ((EventSound *)node)->release(pool, releasedef);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    if (m_shuffletable)
    {
        EventSystem_Memory_Free(m_shuffletable);
    }

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (!m_eventi->get_mempool())
#endif
    {
        EventMemPool_free(pool, this);
    }

    return FMOD_OK;
}


FMOD_RESULT EventSound::getProgrammerSelectedIndex(int *index)
{
    FMOD_RESULT result;

    *index = 0;

    if (m_eventi->get_eventcallback())
    {
        int temp = m_def->m_sounddef->m_numentries;

        if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DETAILED_SOUNDDEF_INFO)
        {
            FMOD_EVENT_SOUNDDEFINFO info;
            info.name = m_def->m_sounddef->m_name;
            info.numentries = m_def->m_sounddef->m_numentries;
            info.entrynames = (const char **)FMOD_alloca(sizeof(*info.entrynames) * info.numentries);
            info.entrytypes = (FMOD_EVENT_SOUNDDEF_ENTRYTYPE *)FMOD_alloca(sizeof(*info.entrytypes) * info.numentries);

            for(int i = 0; i < info.numentries; ++i)
            {
                info.entrytypes[i] = (FMOD_EVENT_SOUNDDEF_ENTRYTYPE)m_def->m_sounddef->m_entry[i].m_entrytype;
                if (info.entrytypes[i] == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
                {
                    info.entrynames[i] = m_def->m_sounddef->m_entry[i].m_sourcefilename;
                }
                else
                {
                    info.entrynames[i] = 0;
                }
            }

            result = m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_SELECTINDEX, &info, (void *)&temp);
        }
        else
        {
            result = m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_SELECTINDEX, m_def->m_sounddef->m_name, (void *)&temp);
        }

        if (result != FMOD_OK)
        {
            *index = -1;
        }
        else if ((temp >= 0) && (temp < m_def->m_sounddef->m_numentries))
        {
            *index = temp;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventSound::load(FMOD_MODE mode, bool *dontplay)
{
    FMOD_RESULT  result;
    EventSound  *parentsound = m_parentsound ? m_parentsound : this;

    if (m_def->m_sounddef->m_numentries == 0)
    {
        // this sounddef is empty
        m_sound = 0;

        if (dontplay)
        {
            *dontplay = true;
        }

        return FMOD_OK;
    }

    mode &= (FMOD_2D | FMOD_3D | FMOD_HARDWARE | FMOD_SOFTWARE);

    /*
        If there is no hardware, don't ask for it. Change it to software
    */
#if 1
    if (mode & FMOD_HARDWARE)
    {
        int num;
        
        result = g_eventsystemi->m_system->getHardwareChannels(&num);
        if (result != FMOD_OK)
        {
            return result;
        }

        if (!num)
        {
            mode &= ~FMOD_HARDWARE;
            mode |= FMOD_SOFTWARE;
        }
    }
#endif    

    /*
        Get a SoundDefEntry if one hasn't already been chosen
    */
    if (parentsound->m_nextentryindex == -1)
    {
        if (m_def->m_sounddef->m_def->playlistMode() == SoundDefPlaylistSettings::ProgrammerSelected)
        {
            int nextentryindex;
            CHECK_RESULT(getProgrammerSelectedIndex(&nextentryindex));
            parentsound->m_nextentryindex = (short)nextentryindex;

            if(nextentryindex == -1)
            {
                // user callback returned an error
                m_sound = 0;

                if (dontplay)
                {
                    *dontplay = true;
                }

                return FMOD_OK;
            }
        }
        else
        {
            int nextentryindex;
            result = m_def->m_sounddef->getEntry(parentsound, &nextentryindex);
            if (result != FMOD_OK)
            {
                return result;
            }
            parentsound->m_nextentryindex = (short)nextentryindex;
        }
    }

#ifndef __FMOD_EVENT_TOOL
    /*
        Don't reload the same sound, except if it's a stream - in that case we need to getSoundInstance again
    */
/*AJS
    if (m_nextentry && (m_nextentry == m_lastentry))
    {
        if (m_nextentry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
        {
            SoundDefWaveform *waveform = (SoundDefWaveform *)m_nextentry;
            SoundBank        *soundbank;

            result = m_eventsystemi->getSoundbank(waveform->m_soundbankname, &soundbank);
            if (result != FMOD_OK)
            {
                return result;
            }

            if (!(soundbank->m_mode & FMOD_CREATESTREAM))
            {
                return FMOD_OK;
            }
        }
    }
AJS*/
#endif

    if (!m_notreadysound)
    {
        result = unload();
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    if (parentsound->m_nextentryindex == -1)
    {
        parentsound->m_lastentryindex = -1;
        return FMOD_OK;
    }

#ifdef __FMOD_EVENT_TOOL
    SoundDefWaveformInternal *nextentry = (SoundDefWaveformInternal *)m_def->m_sounddef->m_entry;
    nextentry = &nextentry[parentsound->m_nextentryindex];
#else
    SoundDefEntry *nextentry = (SoundDefEntry *)(&((SoundDefWaveform *)(m_def->m_sounddef->m_entry))[parentsound->m_nextentryindex]);
#endif

    if (dontplay)
    {
        *dontplay = false;
    }

    if (nextentry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
    {
        SoundDefWaveform *waveform = (SoundDefWaveform *)nextentry;

#ifdef __FMOD_EVENT_TOOL

        SoundDefWaveformInternal *waveforminternal = (SoundDefWaveformInternal *)nextentry;

        result = g_eventsystemi->loadSound(waveforminternal->m_filename,
                                           waveforminternal->m_soundbankname,
                                           mode, waveforminternal->m_soundbankwaveform,
                                           &m_sound);
        if (result != FMOD_OK)
        {
            /*
                Reset things - user's probably playing with audio source directory or something and getting file not found errors
            */
            parentsound->m_lastentryindex = -1;
            parentsound->m_nextentryindex = -1;
            return result;
        }

#else

        if (!waveform->m_soundbank &&
            (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER))
        {
            m_sound = 0;

            if (m_eventi->get_eventcallback())
            {
                Sound *s = (Sound*)-1;

                result = m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_CREATE, waveform->m_sourcefilename, (void *)&s);
                if (result != FMOD_OK)
                {
                    s = 0;
                }

                if (s)
                {
                    result = s->setMode(mode & (FMOD_2D | FMOD_3D));
                    if (result != FMOD_OK)
                    {
                        return result;
                    }
                }
                
                m_sound = s;
            }
        }
        else
        {
            FMOD_OPENSTATE openstate;

            if (m_notreadysound)
            {           
                result = m_sound->getOpenState(&openstate, 0, 0, 0);
                if (result != FMOD_OK)
                {
                    return result;
                }

                if ((openstate == FMOD_OPENSTATE_READY) || (openstate == FMOD_OPENSTATE_PLAYING))
                {               
                    m_notreadysound = false;
                }
                else
                {
                    return FMOD_OK;
                }
            }
            else
            {
                result = waveform->m_soundbank->getSoundInstance(mode, &m_sound);
                if (result == FMOD_ERR_TOOMANYCHANNELS)
                {
                    /*
                        We'll bomb out here if we wanted a stream instance but there were none available
                    */
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSound::load", "NO STREAM INSTANCES AVAILABLE!\n"));
                    return result;
                }
                else if (result == FMOD_ERR_NOTREADY)
                {
                    return result;
                }
                else if (result != FMOD_OK)
                {
                    return result;
                }

                /*
                    Sound hasn't finished loading yet
                */
                if (!m_sound)
                {
                    return FMOD_ERR_NOTREADY;
                }

                {
                    SoundI *soundi    = (SoundI *)m_sound;
                    SoundI *subsoundi;
                    FMOD_MODE m;

                    if ((int)waveform->m_subsoundindex >= soundi->mNumSubSounds)
                    {
                        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "EventSound::load", "ERROR! FSB and FEV do not match!!\n"));
                        return FMOD_ERR_EVENT_MISMATCH;
                    }

                    subsoundi = (SoundI *)soundi->mSubSound[waveform->m_subsoundindex];

                    /*
                        Subsound might not even be loaded
                    */
                    if (!subsoundi)
                    {
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSound::load", "null subsound\n"));
                        return FMOD_ERR_NOTREADY;
                    }

                    result = subsoundi->getMode(&m);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    if (((m & FMOD_SOFTWARE) && (mode & FMOD_SOFTWARE)) || 
                        ((m & FMOD_HARDWARE) && (mode & FMOD_HARDWARE)))
                    {
                        /*
                            Make stream buffer flush correctly if it is a small sound.  Set the loop mode of the parent before getting the subsound.
                            If FMOD_ERR_NOTREADY, could be due to disk eject, so let it drop down to getSubSound for another disk access in case it was
                            re-inserted.
                        */
                        if (soundi->isStream())
                        {
                            result = m_sound->setMode(m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT ? FMOD_LOOP_OFF : FMOD_LOOP_NORMAL);
                            if (result != FMOD_OK && result != FMOD_ERR_NOTREADY)
                            {
                                return result;
                            }
                        }

                        /*
                            Do a real getSubSound so it flushes etc.
                        */
                        result = m_sound->getSubSound(waveform->m_subsoundindex, &m_sound);
                        if (result != FMOD_OK)
                        {
                            return result;
                        }

                        result = m_sound->getOpenState(&openstate, 0, 0, 0);
                        if (result != FMOD_OK)
                        {
                            return result;
                        }

                        if ((openstate != FMOD_OPENSTATE_READY) && (openstate != FMOD_OPENSTATE_PLAYING))
                        {
                            m_notreadysound = true;
                            return FMOD_OK;
                        }
                    }
                    else
                    {
                        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "EventSound::load", "Mode mismatch, Event is FMOD_HARDWARE and Sound is FMOD_SOFTWARE or vice verse.\n"));
                        return FMOD_ERR_INTERNAL;
                    }
                }
            }
        }
#endif

#ifdef PLATFORM_XENON
        result = m_sound->setMode(((m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT) ? FMOD_LOOP_OFF : FMOD_LOOP_NORMAL) | (mode & (FMOD_2D | FMOD_3D)));
#else
        result = m_sound->setMode((m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT) ? FMOD_LOOP_OFF : FMOD_LOOP_NORMAL);
#endif
        if (result != FMOD_OK)
        {
            return result;
        }
    }
    else if (nextentry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_OSCILLATOR)
    {
        SoundDefOscillator *osc = (SoundDefOscillator *)nextentry;

        result = g_eventsystemi->m_system->createDSPByType(FMOD_DSP_TYPE_OSCILLATOR, &m_dsp);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = m_dsp->setParameter(FMOD_DSP_OSCILLATOR_TYPE, (float)osc->m_osctype);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = m_dsp->setParameter(FMOD_DSP_OSCILLATOR_RATE, (float)osc->m_frequency);
        if (result != FMOD_OK)
        {
            return result;
        }
    }
    else if (nextentry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL)
    {
        m_sound = 0;

        if (dontplay)
        {
            *dontplay = true;
        }
    }
    else if (nextentry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_PROGRAMMER)
    {
		FMOD_OPENSTATE openstate;

		if (m_notreadysound)
		{           
			result = m_sound->getOpenState(&openstate, 0, 0, 0);
			if (result != FMOD_OK)
			{
				return result;
			}

			if ((openstate == FMOD_OPENSTATE_READY) || (openstate == FMOD_OPENSTATE_PLAYING))
			{               
				m_notreadysound = false;
			}
			else
			{
				return FMOD_ERR_NOTREADY;
			}
		}
		else
		{
			m_sound = 0;
   
            if (m_eventi->get_eventcallback())
            {
                Sound *s;

                s = (Sound*)parentsound->m_nextentryindex;

                result = m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_CREATE, m_def->m_sounddef->m_name, (void *)&s);
                if (result != FMOD_OK)
                {
                    s = 0;
                    
                    if (result != FMOD_ERR_NOTREADY)
                    {
                        return result;
                    }                
                }

                m_sound = s;

                if (m_sound)
                {
                    ((SoundI*)m_sound)->mFlags |= FMOD_SOUND_FLAG_PROGRAMMERSOUND;

                    result = m_sound->getOpenState(&openstate, 0, 0, 0);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    if ((openstate != FMOD_OPENSTATE_READY) && (openstate != FMOD_OPENSTATE_PLAYING))
                    {
                        m_notreadysound = true;
                        return FMOD_ERR_NOTREADY;
                    }
                }
            }
            else
            {
                if(m_eventi->get_name())
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSound::load",
                          "Event '%s' has a programmer sound but no callback!\n",
                          m_eventi->get_name()));
                }
                else
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSound::load",
                          "Event with system ID %d has a programmer sound but no callback!\n",
                          m_eventi->get_systemid()));
                }
            }
        }
    }
    else
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (m_sound && m_eventi->get_eventcallback())
    {
        m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_INFO, m_def->m_sounddef->m_name, (void *)m_sound);
    }

    parentsound->m_lastentryindex = parentsound->m_nextentryindex;  /* Remember what SoundDefEntry we just used */
    parentsound->m_nextentryindex = -1;                             /* And signify that we want to choose a new SoundDefEntry next time. */

    return FMOD_OK;
}


FMOD_RESULT EventSound::unload()
{
    FMOD_RESULT  result;
    EventSound  *parentsound = m_parentsound ? m_parentsound : this;
    Sound       *sound = m_sound;

    result = stopSound(true);
    if (result != FMOD_OK)
    {
        return result;
    }
 
#ifndef __FMOD_EVENT_TOOL

    if (sound)
    {
        ((SoundI*)sound)->mFlags &= ~FMOD_SOUND_FLAG_PROGRAMMERSOUND;

        /*
            Careful, this is not __FMOD_EVENT_TOOL here
        */
        SoundDefEntry *lastentry = (SoundDefEntry *)(&((SoundDefWaveform *)(m_def->m_sounddef->m_entry))[parentsound->m_lastentryindex]);

        if (lastentry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_PROGRAMMER)
        {
            if (m_eventi->get_eventcallback())
            {
                m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_RELEASE, m_def->m_sounddef->m_name, (void *)sound);
            }
        }
        else if (lastentry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
        {
            SoundDefWaveform *waveform = (SoundDefWaveform *)lastentry;

            if (!waveform->m_soundbank &&
                (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER))
            {
                if (m_eventi->get_eventcallback())
                {
                    /*
                        May need to differentiate between real programmer sound and user asset manager sound here if we go to per-project user asset manager
                    */
                    m_eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_RELEASE, waveform->m_sourcefilename, (void *)sound);
                }
            }
        }
    }

    m_sound = 0;
    m_notreadysound = false;

#endif

    if (m_dsp)
    {
        m_dsp->release();
        m_dsp = 0;
    }

    return FMOD_OK;
}


FMOD_RESULT EventSound::stopSound(bool immediate)
{
    if (m_channel)
    {
        FMOD_RESULT result;
        bool killsound = true;

        if (immediate)
        {
            result = m_channel->stop();
            if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
            {
                return result;
            }
        }
        else
        {
            if (m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
            {
                bool isplaying = false;

                m_channel->isPlaying(&isplaying);

                if (isplaying)
                {
                    FMOD_MODE mode;

                    result = m_channel->getMode(&mode);
                    if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
                    {
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSound::stopSound", "m_channel->getMode() returned %d\n"));
                        return result;
                    }

                    if (!(mode & FMOD_LOOP_OFF))
                    {
                        result = m_channel->setMode(FMOD_LOOP_OFF);
                        if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
                        {
                            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSound::stopSound", "m_channel->setMode() returned %d\n"));
                            return result;
                        }
                    }
        
                    killsound = false;
                }
            }
            else
            {
                if (m_rampdowntime == 0xffffffff)
                {
                    result = m_channel->setVolume(0.0f);
                    if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
                    {
                        return result;
                    }

                    FMOD_OS_Time_GetMs(&m_rampdowntime);
                }
                else if (m_rampdowntime)
                {
                    unsigned int t;
                    FMOD_OS_Time_GetMs(&t);
                    if ((t - m_rampdowntime) >= EVENTSOUND_RAMPDOWNTIME)
                    {
                        m_rampdowntime = 0;
                    }
                }

                if (m_rampdowntime)
                {
                    killsound = false;
                }
                else
                {
                    result = m_channel->stop();
                    if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
                    {
                        return result;
                    }
                    killsound = true;
                }
            }
        }

        if (killsound)
        {
            m_channel = 0;

            CHECK_RESULT(m_eventi->get_impl()->replacePreviousSoundPointers(this, m_previous_sound));

            /*
                Only set the flags and decrement count if it changes state from playing to not playing
            */
            if ((m_flags & EVENTSOUND_MASK_PLAYING) == EVENTSOUND_FLAGS_PLAYING)
            {   
                m_flags &= ~EVENTSOUND_MASK_PLAYING;

                result = m_eventi->get_impl()->soundJustStopped(this);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
            
            if (m_sound && !(((SoundI*)m_sound)->mFlags & FMOD_SOUND_FLAG_PROGRAMMERSOUND))
            {
                SoundBank *soundbank;
                
                result = ((SoundI *)m_sound)->getUserDataInternal((void **)&soundbank);
                if (result != FMOD_OK)
                {
                    return result;
                }

                if (soundbank)
                {
                    result = soundbank->releaseSoundInstance(m_sound);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }
                }
                
                #ifdef __FMOD_EVENT_TOOL
                m_sound->release();
                #endif

                m_sound = 0;
            }
    	    m_notreadysound = false;
            m_previous_sound = 0;
        }
    }
    else
    {       
        if (m_sound && !(((SoundI*)m_sound)->mFlags & FMOD_SOUND_FLAG_PROGRAMMERSOUND))
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventSound::stopSound", "freeing notreadysound\n"));

            FMOD_RESULT result;
            SoundBank  *soundbank;

            result = ((SoundI *)m_sound)->getUserDataInternal((void **)&soundbank);
            if (result != FMOD_OK)
            {
                return result;
            }

            if (soundbank)
            {
                result = soundbank->releaseSoundInstance(m_sound);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        	m_sound = 0;
        }

    	m_notreadysound = false;
        m_previous_sound = 0;
    }

    return FMOD_OK;
}


#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
FMOD_RESULT EventSound::createOneshotSounds(SimpleMemPool *mempool)
#else
FMOD_RESULT EventSound::createOneshotSounds()
#endif
{
    FMOD_RESULT result;

    if (m_oneshothead.getNext() != &m_oneshothead)
    {
        /*
            If the oneshot list is not empty then assume they're all created
        */
        return FMOD_OK;
    }

    int numsounds = m_def ? m_def->m_sounddef->m_def->m_spawn_max : 1;

    for (int i=0; i < numsounds; i++)
    {
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        EventSound *oneshotsound = EventMemPool_new(mempool, EventSound);
#else
        EventSound *oneshotsound = EventSystem_Object_Alloc(EventSound);
#endif
        if (!oneshotsound)
        {
            return FMOD_ERR_MEMORY;
        }

        result = oneshotsound->init(m_def);
        if (result != FMOD_OK)
        {
            return result;
        }

        if (m_def)
        {
            m_def->m_refcnt++;
        }

        oneshotsound->m_layer  = m_layer;
        oneshotsound->m_eventi = m_eventi;
        oneshotsound->m_flags  = EVENTSOUND_FLAGS_LOOP_ONESHOT;
        if(m_flags & EVENTSOUND_MASK_START_WAITPREVIOUS)
        {
            oneshotsound->m_flags   |= EVENTSOUND_FLAGS_START_WAITPREVIOUS;
        }
        oneshotsound->m_parentsound = this;

        oneshotsound->addBefore(&m_oneshothead);
    }

    return FMOD_OK;
}


FMOD_RESULT EventSound::releaseOneshotSounds(EventMemPool* pool)
{
    LinkedListNode *node, *nextnode;

    for (node = m_oneshothead.getNext(); node != &m_oneshothead; node = nextnode)
    {
        nextnode = node->getNext();

        node->removeNode();
        ((EventSound *)node)->unload();
        ((EventSound *)node)->release(pool);
    }

    return FMOD_OK;
}

FMOD_RESULT EventSound::createShuffleTable()
{
    if(m_def->m_sounddef->m_def->playlistMode() != SoundDefPlaylistSettings::Shuffle)
    {
        return FMOD_OK;
    }

    if (m_shuffletable && (m_shufflesize == m_def->m_sounddef->m_numentries))
    {
        return FMOD_OK;
    }

    if (m_shuffletable)
    {
        EventSystem_Memory_Free(m_shuffletable);
    }

    m_shuffleindex = 0;
    m_shufflesize = (short)m_def->m_sounddef->m_numentries;

    if (m_shufflesize == 0)
    {
        return FMOD_OK;
    }

    m_shuffletable = (short *)EventSystem_Memory_Calloc(m_shufflesize * sizeof(short));
    if (!m_shuffletable)
    {
        return FMOD_ERR_MEMORY;
    }

    for (short i = 0; i < m_shufflesize; i++)
    {
        m_shuffletable[i] = i;
    }

    shuffle();

    return FMOD_OK;
}

void EventSound::shuffle()
{
    if(m_def->m_sounddef->m_def->playlistMode() != SoundDefPlaylistSettings::Shuffle)
    {
        return;
    }

    if (m_shufflesize <= 1)
    {
        return;
    }

    int last = m_shuffletable[m_shufflesize - 1];

    for (int i = 0; i < m_shufflesize; i++)
    {
        int j = i + (rand() % (m_shufflesize - i));
        short e = m_shuffletable[j];
        m_shuffletable[j] = m_shuffletable[i];
        m_shuffletable[i] = e;
    }

    if (m_shuffletable[0] == last)
    {
        int j = 1 + (rand() % (m_shufflesize - 1));
        short e = m_shuffletable[j];
        m_shuffletable[j] = m_shuffletable[0];
        m_shuffletable[0] = e;
    }
}

bool EventSound::isWaitPrevious() const
{
    return ((m_flags & EVENTSOUND_MASK_START_WAITPREVIOUS) == EVENTSOUND_FLAGS_START_WAITPREVIOUS);
}

bool EventSound::isSoundPlaying()
{
    EventSound *toplevel = getTopLevelSound();

    if((toplevel->m_flags & EVENTSOUND_MASK_PLAYING) == EVENTSOUND_FLAGS_PLAYING)
    {
        return true;
    }
    LinkedListNode *oneshotnode;
    for (oneshotnode =toplevel->m_oneshothead.getNext(); oneshotnode != &toplevel->m_oneshothead; oneshotnode = oneshotnode->getNext())
    {
        EventSound *oneshotsound = (EventSound *)oneshotnode;
        if((oneshotsound->m_flags & EVENTSOUND_MASK_PLAYING) == EVENTSOUND_FLAGS_PLAYING)
        {
            return true;
        }
    }
    return false;
}

bool EventSound::willTerminate() const
{
    int spawnmin = m_def->m_sounddef->m_def->m_spawntime_min;
    int spawnmax = m_def->m_sounddef->m_def->m_spawntime_max;

    if (m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT && !spawnmin && !spawnmax)
    {
        return true;
    }
    else
    {
        return false;
    }
}

FMOD_RESULT EventSound::clearPending()
{
    EventSound *topsound = getTopLevelSound();

//AJS shouldn't even be called for simple events
    if (topsound->m_layer)
    {
        if(topsound->m_layer->m_pendingsound == topsound)
        {
            topsound->m_layer->m_pendingsound = 0;
        }
    }

    return FMOD_OK;
}

bool EventSound::isStartPending()
{
    EventSound *topsound = getTopLevelSound();
//AJS shouldn't even be called for simple events
    if (topsound->m_layer)
    {
        return (topsound->m_layer->m_pendingsound == topsound);
    }
    else
    {
        return false;
    }
}

FMOD_RESULT EventSound::setStartPending()
{
//AJS shouldn't even be called for simple events
    if (m_layer)
    {
        m_layer->m_pendingsound = this;
    }

    return FMOD_OK;
}

EventSound* EventSound::getTopLevelSound()
{
    /*
        Seek the sound at the top of the heirarchy
    */
    if(!m_parentsound)
    {
        return this;
    }
    else
    {
        EventSound *topsound = m_parentsound;
        while(topsound->m_parentsound != 0)
        {
            topsound = topsound->m_parentsound;
        }
        return topsound;
    }
}


FMOD_RESULT EventSound::getEarliestPlayingSound(EventSound **sound)
{
    EventSound *earliest_sound = 0;
    FMOD_UINT64 earliest_time = 0;

    EventSound *toplevel = getTopLevelSound();

    FMOD_UINT64 tmp;

    CHECK_RESULT(toplevel->getStartTime(&tmp));
    if(tmp != 0)
    {
        earliest_sound = toplevel;
        earliest_time = tmp;
    }

    for(LinkedListNode *node = toplevel->m_oneshothead.getNext();
        node != &toplevel->m_oneshothead; node = node->getNext())
    {
        EventSound *oneshotsound = (EventSound *)node;

        CHECK_RESULT(oneshotsound->getStartTime(&tmp));
        if(tmp != 0 && (tmp < earliest_time || earliest_sound == 0))
        {
            earliest_sound = oneshotsound;
            earliest_time = tmp;
        }
    }

    *sound = earliest_sound;

    return FMOD_OK;
}


FMOD_RESULT EventSound::isCurrentlyLooping(bool *looping)
{
    bool tmp = false;

    if(m_flags & EVENTSOUND_FLAGS_LOOP_CUTOFF ||
       m_flags & EVENTSOUND_FLAGS_LOOP_PLAYTOEND)
    {
        FMOD_RESULT result;
        bool playing = false;

        result = m_channel->isPlaying(&playing);
        if (result == FMOD_ERR_INVALID_HANDLE ||
            result == FMOD_ERR_CHANNEL_STOLEN)
        {
            result = FMOD_OK;
        }
        CHECK_RESULT(result);

        if (playing)
        {
            FMOD_MODE mode;

            CHECK_RESULT(m_channel->getMode(&mode));

            if(!(mode & FMOD_LOOP_OFF))
            {
                tmp = true;
            }
        }
    }

    *looping = tmp;

    return FMOD_OK;
}


FMOD_RESULT EventSound::getStartTime(FMOD_UINT64 *start_time)
{
    FMOD_UINT64P tmp = {0};

    if(m_channel)
    {
        FMOD_RESULT result;
        bool playing = false;

        result = m_channel->isPlaying(&playing);
        if(result == FMOD_ERR_INVALID_HANDLE || result == FMOD_ERR_CHANNEL_STOLEN)
        {
            result = FMOD_OK;
        }
        CHECK_RESULT(result);

        if(playing)
        {
            CHECK_RESULT(m_channel->getDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                             &tmp.mHi, &tmp.mLo));
        }
    }

    *start_time = tmp.mValue;

    return FMOD_OK;
}


FMOD_RESULT EventSound::getEndTime(FMOD_UINT64 *end_time)
{
    FMOD_UINT64 tmp = 0;

    if(m_channel)
    {
        FMOD_RESULT result;
        bool playing = false;

        result = m_channel->isPlaying(&playing);
        if(result == FMOD_ERR_INVALID_HANDLE || result == FMOD_ERR_CHANNEL_STOLEN)
        {
            result = FMOD_OK;
        }
        CHECK_RESULT(result);

        if (playing && m_sound)
        {
            unsigned int length;

            CHECK_RESULT(m_sound->getLength(&length, FMOD_TIMEUNIT_PCM));

            ChannelI *channeli;
            CHECK_RESULT(ChannelI::validate(m_channel, &channeli));

            float freq;
            CHECK_RESULT(channeli->getFinalFrequency(&freq));

            int samplerate;
            CHECK_RESULT(g_eventsystemi->m_system->getSoftwareFormat(&samplerate,
                                                                     0, 0, 0, 0, 0));

            FMOD_UINT64P start_time;
            CHECK_RESULT(m_channel->getDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                             &start_time.mHi, &start_time.mLo));

            FMOD_UINT64P system_time;
            CHECK_RESULT(g_eventsystemi->m_system->getDSPClock(
                                            &system_time.mHi, &system_time.mLo));

            if(system_time.mValue < start_time.mValue)
            {
                // hasn't started playing yet
                float length_samples = (length / freq) * samplerate;

                FMOD_UINT64 length_pcm = FMOD_UINT64(length_samples + 0.5f);

                tmp = start_time.mValue + length_pcm;
            }
            else
            {
                // has started playing
                // FIXME sometimes has 1-sample clicks due to the end being in the
                // middle of a source sample
                unsigned int position;
                CHECK_RESULT(m_channel->getPosition(&position, FMOD_TIMEUNIT_PCM));

                if(length > position)
                {
                    length -= position;
                }
                else
                {
                    length = 0;
                }

                float length_samples = (length / freq) * samplerate;

                FMOD_UINT64 length_pcm = FMOD_UINT64(length_samples + 0.5f);

                tmp = system_time.mValue + length_pcm;
            }
        }
    }

    *end_time = tmp;

    return FMOD_OK;
}


FMOD_RESULT EventSound::getLatestEndTime(FMOD_UINT64 *end_time, EventSound **sound)
{
    FMOD_UINT64 max = 0, tmp;
    EventSound *max_sound = 0;

    EventSound *toplevel = getTopLevelSound();

    CHECK_RESULT(toplevel->getEndTime(&tmp));
    if(tmp > max)
    {
        max = tmp;
        max_sound = toplevel;
    }

    for(LinkedListNode *node = toplevel->m_oneshothead.getNext();
        node != &toplevel->m_oneshothead; node = node->getNext())
    {
        EventSound *oneshotsound = (EventSound *)node;

        CHECK_RESULT(oneshotsound->getEndTime(&tmp));
        if(tmp > max)
        {
            max = tmp;
            max_sound = oneshotsound;
        }
    }

    *end_time = max;
    *sound = max_sound;

    return FMOD_OK;
}


FMOD_RESULT EventSound::reschedule()
{
    if(!(m_flags & EVENTSOUND_FLAGS_RESCHEDULE))
    {
        // already done
        return FMOD_OK;
    }

    m_flags &= ~EVENTSOUND_FLAGS_RESCHEDULE;

    if(m_channel && m_previous_sound)
    {
        bool playing;
        FMOD_RESULT result;

        result = m_channel->isPlaying(&playing);
        if(result == FMOD_ERR_INVALID_HANDLE || result == FMOD_ERR_CHANNEL_STOLEN)
        {
            result = FMOD_OK;
        }
        CHECK_RESULT(result);

        if(playing)
        {
            CHECK_RESULT(m_previous_sound->reschedule());

            FMOD_UINT64P end_time;
            
            CHECK_RESULT(m_previous_sound->getEndTime(&end_time.mValue));

            end_time.mValue += m_def->m_sounddef->m_def->calculateTriggerDelay();

            /* If getEndTime returned 0, the previous sound has finished.
               Don't set start time to 0, as this will make getEarliestPlayingSound
               skip over this sound, and return a later sound.
            */
            if(end_time.mValue != 0)
            {
                CHECK_RESULT(m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                                 end_time.mHi, end_time.mLo));
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventSound::rescheduleAll()
{
    EventSound *toplevel = getTopLevelSound();

    CHECK_RESULT(toplevel->reschedule());

    for(LinkedListNode *node = toplevel->m_oneshothead.getNext();
        node != &toplevel->m_oneshothead; node = node->getNext())
    {
        EventSound *oneshotsound = (EventSound *)node;

        CHECK_RESULT(oneshotsound->reschedule());
    }

    return FMOD_OK;
}


FMOD_RESULT EventSound::setReschedulePending()
{
    EventSound *toplevel = getTopLevelSound();

    toplevel->m_flags |= EVENTSOUND_FLAGS_RESCHEDULE;

    for(LinkedListNode *node = toplevel->m_oneshothead.getNext();
        node != &toplevel->m_oneshothead; node = node->getNext())
    {
        EventSound *oneshotsound = (EventSound *)node;

        oneshotsound->m_flags |= EVENTSOUND_FLAGS_RESCHEDULE;
    }

    return FMOD_OK;
}


FMOD_RESULT EventSound::replacePreviousPointers(EventSound *oldsound, EventSound *newsound)
{
    EventSound *toplevel = getTopLevelSound();

    if(toplevel->m_previous_sound == oldsound)
    {
        toplevel->m_previous_sound = newsound;
    }

    for(LinkedListNode *node = toplevel->m_oneshothead.getNext();
        node != &toplevel->m_oneshothead; node = node->getNext())
    {
        EventSound *oneshotsound = (EventSound *)node;

        if(oneshotsound->m_previous_sound == oldsound)
        {
            oneshotsound->m_previous_sound = newsound;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventSound::loadFromFEV(File *file, unsigned int fileversion)
{
    unsigned short tmpshort;
    unsigned int   name_len;

    if (fileversion >= 0x00270000)
    {
        /*
            Sounddef index
        */
        CHECK_RESULT(file->read(&tmpshort, 2, 1));
        m_def->m_sounddef = (SoundDef *)((unsigned int)tmpshort);
    }
    else
    {
        /*
            Sounddef name
        */
        CHECK_RESULT(file->read(&name_len, 4, 1));

        m_def->m_sounddef = (SoundDef *)EventSystem_Memory_Calloc(name_len);
        if (!m_def->m_sounddef)
        {
            return FMOD_ERR_MEMORY;
        }
        CHECK_RESULT(file->read(m_def->m_sounddef, 1, name_len));
    }

    CHECK_RESULT(file->read(&m_def->m_x, 4, 1));
    CHECK_RESULT(file->read(&m_def->m_width, 4, 1));

    unsigned int flags;
    m_flags = 0x0;
    if (fileversion >= 0x001e0000)
    {
        CHECK_RESULT(file->read(&flags, 4, 1));
        m_flags &= ~EVENTSOUND_MASK_START_WAITPREVIOUS;
        m_flags |= flags ? EVENTSOUND_FLAGS_START_WAITPREVIOUS : 0x0;
    }

    CHECK_RESULT(file->read(&flags, 4, 1));
    if(flags & 0x02)
    {
        m_flags |= EVENTSOUND_FLAGS_LOOP_PLAYTOEND;
    }
    else if(flags & 0x01)
    {
        m_flags |= EVENTSOUND_FLAGS_LOOP_ONESHOT;
    }
    else
    {
        m_flags |= EVENTSOUND_FLAGS_LOOP_CUTOFF;
    }

    if (fileversion >= 0x00310000)
    {
        m_def->m_flags |= (flags & EVENTSOUNDDEF_MASK_AUTOPITCHPARAM);
    }

    if (fileversion >= 0x001f0000)
    {
        unsigned int loopcount;
        CHECK_RESULT(file->read(&loopcount, 4, 1));
        m_def->m_loopcount = (int)loopcount;
    }
    else
    {
        // Infinite loop
        m_def->m_loopcount = -1;
    }

    unsigned int autopitchenabled;
    CHECK_RESULT(file->read(&autopitchenabled, 4, 1));
    m_def->m_flags |= ((autopitchenabled != 0) ? EVENTSOUNDDEF_FLAGS_AUTOPITCHENABLED : 0);

    CHECK_RESULT(file->read(&m_def->m_autopitchreference, 4, 1));
    if (fileversion >= 0x00240000)
    {
        CHECK_RESULT(file->read(&m_def->m_autopitchatzero, 4, 1));
    }
    CHECK_RESULT(file->read(&m_def->m_finetune, 4, 1));

    if (fileversion < 0x00340000)
    {
        int temp;
        CHECK_RESULT(file->read(&temp, 4, 1));  // Old m_start_synch etc. stuff
        CHECK_RESULT(file->read(&temp, 4, 1));
    }

    CHECK_RESULT(file->read(&m_def->m_volume,  4, 1));
    CHECK_RESULT(file->read(&m_def->m_fadein,  4, 1));
    CHECK_RESULT(file->read(&m_def->m_fadeout, 4, 1));

    unsigned int fadeintype  = CROSSFADE_BEZIER;
    unsigned int fadeouttype = CROSSFADE_BEZIER;

    if (fileversion >= 0x00180000)
    {
        CHECK_RESULT(file->read(&fadeintype,  4, 1));
        CHECK_RESULT(file->read(&fadeouttype, 4, 1));
    }

    m_def->m_flags |= (fadeintype  << EVENTSOUNDDEF_SHIFT_FADEIN_TYPE);
    m_def->m_flags |= (fadeouttype << EVENTSOUNDDEF_SHIFT_FADEOUT_TYPE);

    return FMOD_OK;
}


FMOD_RESULT EventSound::setMode(FMOD_MODE mode)
{
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = (EventSound *)m_oneshothead.getNext();

    do
    {
        if (sound->m_channel)
        {
            result = sound->m_channel->setMode(mode);
            if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
            {
                return result;
            }
        }

        sound     = nextsound;
        nextsound = (EventSound *)sound->getNext();

    } while (sound != (EventSound *)(&m_oneshothead));

    return FMOD_OK;
}


FMOD_RESULT EventSound::setMinMaxDistance(float min, float max)
{
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = (EventSound *)m_oneshothead.getNext();

    do
    {
        if (sound->m_channel)
        {
            result = sound->m_channel->set3DMinMaxDistance(min, max);
            if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
            {
                return result;
            }
        }

        sound     = nextsound;
        nextsound = (EventSound *)sound->getNext();

    } while (sound != (EventSound *)(&m_oneshothead));

    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_CONES
FMOD_RESULT EventSound::set3DConeSettings(float i_angle, float o_angle, float o_volume)
{
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = (EventSound *)m_oneshothead.getNext();

    do
    {
        if (sound->m_channel)
        {
            result = sound->m_channel->set3DConeSettings(i_angle, o_angle, o_volume);
            if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
            {
                return result;
            }
        }

        sound     = nextsound;
        nextsound = (EventSound *)sound->getNext();

    } while (sound != (EventSound *)(&m_oneshothead));

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
FMOD_RESULT EventSound::set3DDopplerScale(float value)
{
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = (EventSound *)m_oneshothead.getNext();

    do
    {
        if (sound->m_channel)
        {
            result = sound->m_channel->set3DDopplerLevel(value);
            if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_ERR_UNSUPPORTED) && (result != FMOD_OK))
            {
                return result;
            }
        }

        sound     = nextsound;
        nextsound = (EventSound *)sound->getNext();

    } while (sound != (EventSound *)(&m_oneshothead));

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
FMOD_RESULT EventSound::setReverbWetLevelDB(float db)
{
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = (EventSound *)m_oneshothead.getNext();

    do
    {
        if (sound->m_channel)
        {                        
            for(int instance = 0; instance < 4; ++instance)
            {
                FMOD_REVERB_CHANNELPROPERTIES prop;

                FMOD_memset(&prop, 0, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
                switch(instance)
                {
                case 0:
                    prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE0;
                    break;
                case 1:
                    prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE1;
                    break;
                case 2:
                    prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE2;
                    break;
                case 3:
                    prop.Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE3;
                    break;
                }

                result = sound->m_channel->getReverbProperties(&prop);
                if (result == FMOD_ERR_REVERB_INSTANCE)
                {
                    // skip nonexistent instances
                    continue;
                }
                if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
                {
                    return result;
                }
                prop.Room = dBToReverbLevel(db);

                result = sound->m_channel->setReverbProperties(&prop);
                if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_ERR_UNSUPPORTED) && (result != FMOD_OK))
                {
                    return result;
                }
            }
        }

        sound     = nextsound;
        nextsound = (EventSound *)sound->getNext();

    } while (sound != (EventSound *)(&m_oneshothead));

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
FMOD_RESULT EventSound::setReverbDryLevelDB(float db)
{
    FMOD_RESULT result;
    EventSound *sound     = this;
    EventSound *nextsound = (EventSound *)m_oneshothead.getNext();

    do
    {
        if (sound->m_channel)
        {
            FMOD_REVERB_CHANNELPROPERTIES prop;
            
            FMOD_memset(&prop, 0, sizeof(FMOD_REVERB_CHANNELPROPERTIES));

            result = sound->m_channel->getReverbProperties(&prop);
            if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
            {
                return result;
            }

            prop.Direct = dBToReverbLevel(db);

            result = sound->m_channel->setReverbProperties(&prop);
            if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_ERR_UNSUPPORTED) && (result != FMOD_OK))
            {
                return result;
            }
        }

        sound     = nextsound;
        nextsound = (EventSound *)sound->getNext();

    } while (sound != (EventSound *)(&m_oneshothead));

    return FMOD_OK;
}
#endif


FMOD_RESULT EventSound::set3DAttributes(const FMOD_VECTOR *position, const FMOD_VECTOR *velocity, const FMOD_VECTOR *orientation)
{
    FMOD_RESULT result;
    FMOD_MODE   mode;
    EventSound *sound     = this;
    EventSound *nextsound = (EventSound *)m_oneshothead.getNext();

    do
    {
        if (sound->m_channel)
        {
            result = sound->m_channel->getMode(&mode);
            if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
            {
                return result;
            }

            if (mode & FMOD_3D)
            {
                FMOD_VECTOR finalPosition;
                FMOD_Vector_Add(position, &sound->m_sounddefoffset, &finalPosition);
                result = sound->m_channel->set3DAttributes(&finalPosition, velocity);
                if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
                {
                    return result;
                }

                result = sound->m_channel->set3DConeOrientation((FMOD_VECTOR *)orientation);
                if ((result != FMOD_ERR_INVALID_HANDLE) && (result != FMOD_ERR_CHANNEL_STOLEN) && (result != FMOD_OK))
                {
                    return result;
                }
            }
        }

        sound     = nextsound;
        nextsound = (EventSound *)sound->getNext();

    } while (sound != (EventSound *)(&m_oneshothead));

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventSound::getMemoryUsedImpl(MemoryTracker *tracker)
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
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE_SOUND, sizeof(*this));
    }

    if (m_def)
    {
        CHECK_RESULT(m_def->getMemoryUsed(tracker));
    }

    if (m_sound)
    {
        SoundI *soundi = (SoundI *)m_sound;
        if (soundi->mSubSoundParent)
        {
            soundi = soundi->mSubSoundParent;
        }
        CHECK_RESULT(soundi->getMemoryUsed(tracker));
    }

    if (m_dsp)
    {
        DSPI *dspi = (DSPI *)m_dsp;
        CHECK_RESULT(dspi->getMemoryUsed(tracker));
    }

    if (m_shuffletable)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE_SOUND, m_shufflesize * sizeof(int));
    }

    for (LinkedListNode *node = m_oneshothead.getNext(); node != &m_oneshothead; node = node->getNext())
    {
        EventSound *eventsound = (EventSound *)node;
        CHECK_RESULT(eventsound->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif


/*===================================================================*/


EventSoundDef::EventSoundDef()
{
    init();
}


FMOD_RESULT EventSoundDef::init()
{
    m_refcnt             = 0;
    m_sounddef           = 0;
    m_sounddefname       = 0;
    m_x                  = 0.0f;
    m_width              = 0.0f;
    m_volume             = 1.0f;
    m_fadein             = 0.0f;
    m_fadeout            = 0.0f;
    m_autopitchreference = -1.0f;
    m_autopitchatzero    = 0.0f;
    m_finetune           = 0.0f;
    m_loopcount          = -1;
    m_flags              = 0;
    m_flags             |= (CROSSFADE_RAISED << EVENTSOUNDDEF_SHIFT_FADEIN_TYPE);
    m_flags             |= (CROSSFADE_RAISED << EVENTSOUNDDEF_SHIFT_FADEOUT_TYPE);

    return FMOD_OK;
}


FMOD_RESULT EventSoundDef::init(EventSoundDef *that)
{
    m_refcnt             = 0;
    m_sounddef           = that->m_sounddef;
    if (that->m_sounddefname)
    {
        m_sounddefname = EventSystem_strdup(that->m_sounddefname);
        if (!m_sounddefname)
        {
            return FMOD_ERR_MEMORY;
        }
    }
    else
    {
        m_sounddefname = 0;
    }
    m_x                  = that->m_x;
    m_width              = that->m_width;
    m_volume             = that->m_volume;
    m_fadein             = that->m_fadein;
    m_fadeout            = that->m_fadeout;
    m_autopitchreference = that->m_autopitchreference;
    m_autopitchatzero    = that->m_autopitchatzero;
    m_finetune           = that->m_finetune;
    m_loopcount          = that->m_loopcount;
    m_flags              = that->m_flags;

    return FMOD_OK;
}


FMOD_RESULT EventSoundDef::release(EventMemPool* pool)
{
    if (m_sounddefname)
    {
        EventSystem_Memory_Free(m_sounddefname);
    }

    EventMemPool_free(pool, this);

    return FMOD_OK;
}


FMOD_RESULT EventSoundDef::setSoundDefName(const char *sounddefname)
{
    if (m_sounddefname)
    {
        EventSystem_Memory_Free(m_sounddefname);
    }

    m_sounddefname = EventSystem_strdup(sounddefname);
    if (!m_sounddefname)
    {
        return FMOD_ERR_MEMORY;
    }

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventSoundDef::getMemoryUsedImpl(MemoryTracker *tracker)
{
    // This should never be instanced so always count it all
    tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE_SOUND, sizeof(*this));

    if (m_sounddefname)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE_SOUND, FMOD_strlen(m_sounddefname) + 1);
    }

    return FMOD_OK;
}

#endif


}
