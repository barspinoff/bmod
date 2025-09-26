/*
    fmod_sounddef.cpp - Sounddef classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef _FMOD_SOUNDDEF_H
#include "fmod_sounddef.h"
#endif
#ifndef _FMOD_MEMORY_H
#include "fmod_memory.h"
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
#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
#endif
#ifndef _FMOD_3D_H
#include "fmod_3d.h"
#endif

#include <stdlib.h>
#include <math.h>

namespace FMOD
{


/*===================================================================*/


SoundDefEntry::SoundDefEntry()
{
    m_entrytype = -1;
    m_weight    = 100;
}

FMOD_RESULT SoundDefEntry::accept( EventDataVisitor* visitor )
{
    switch(m_entrytype)
    {
    case FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE:
        return visitor->visitSoundDefWaveform(static_cast<SoundDefWaveform*>(this));
    case FMOD_EVENT_SOUNDDEF_ENTRYTYPE_OSCILLATOR:
        return visitor->visitSoundDefOscillator(static_cast<SoundDefOscillator*>(this));
    case FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL:
        return visitor->visitSoundDefNull(static_cast<SoundDefNull*>(this));
    case FMOD_EVENT_SOUNDDEF_ENTRYTYPE_PROGRAMMER:
        return visitor->visitSoundDefProgrammer(static_cast<SoundDefProgrammer*>(this));
    default:
        break;
    }

    return FMOD_ERR_INTERNAL;
}


/*===================================================================*/

// update this when SoundDefWaveform changes
const unsigned int SoundDefWaveform::SIZE64 = 4 * 4 /* int members */
                                            + 2 * 8 /* pointer members*/;

SoundDefWaveform::SoundDefWaveform()
{
    m_entrytype      = FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE;
    m_weight         = 0;
    m_soundbank      = 0;
    m_subsoundindex  = 0;
    m_lengthms       = 0;
    m_sourcefilename = 0;
}


FMOD_RESULT SoundDefWaveform::init(SoundDefWaveform *that)
{
    m_entrytype      = that->m_entrytype;
    m_weight         = that->m_weight;
    m_soundbank      = that->m_soundbank;
    m_subsoundindex  = that->m_subsoundindex;
    m_lengthms       = that->m_lengthms;
    m_sourcefilename = that->m_sourcefilename;

    return FMOD_OK;
}


FMOD_RESULT SoundDefWaveform::release(EventProjectI *project)
{
    if (m_sourcefilename)
    {
        EventSystem_Memory_Free(m_sourcefilename);
    }

    return FMOD_OK;
}


#ifdef __FMOD_EVENT_TOOL
/*===================================================================*/


SoundDefWaveformInternal::SoundDefWaveformInternal()
{
    m_filename      = 0;
    m_soundbankname = 0;
}


FMOD_RESULT SoundDefWaveformInternal::init(SoundDefWaveformInternal *that)
{
    FMOD_RESULT result = SoundDefWaveform::init((SoundDefWaveform *)that);
    if (result != FMOD_OK)
    {
        return result;
    }

    if (that->m_filename)
    {
        m_filename = EventSystem_strdup(that->m_filename);
        if (!m_filename)
        {
            return FMOD_ERR_MEMORY;
        }
    }
    else
    {
        m_filename = 0;
    }
    if (that->m_soundbankname)
    {
        m_soundbankname = EventSystem_strdup(that->m_soundbankname);
        if (!m_soundbankname)
        {
            return FMOD_ERR_MEMORY;
        }
    }
    else
    {
        m_soundbankname = 0;
    }

    return FMOD_OK;
}


#endif
/*===================================================================*/


SoundDefOscillator::SoundDefOscillator()
{
    m_entrytype = FMOD_EVENT_SOUNDDEF_ENTRYTYPE_OSCILLATOR;
    m_osctype   = -1;
    m_frequency = 0;
}


FMOD_RESULT SoundDefOscillator::init(SoundDefOscillator *that)
{
    m_entrytype = that->m_entrytype;
    m_weight    = that->m_weight;
    m_osctype   = that->m_osctype;
    m_frequency = that->m_frequency;

    return FMOD_OK;
}


/*===================================================================*/


SoundDefNull::SoundDefNull()
{
    m_entrytype = FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL;
}


FMOD_RESULT SoundDefNull::init(SoundDefNull *that)
{
    m_entrytype = that->m_entrytype;
    m_weight    = that->m_weight;

    return FMOD_OK;
}


/*===================================================================*/


SoundDefProgrammer::SoundDefProgrammer()
{
    m_entrytype = FMOD_EVENT_SOUNDDEF_ENTRYTYPE_PROGRAMMER;
}


FMOD_RESULT SoundDefProgrammer::init(SoundDefProgrammer *that)
{
    m_entrytype = that->m_entrytype;
    m_weight    = that->m_weight;

    return FMOD_OK;
}


/*===================================================================*/

int SoundDefPlaylistSettings::binary() const
{
    int data = static_cast<int>(mode()) << ModeOptionBitCount;

    switch(mode())
    {
    case Random:
        data |= randomRepeatSounds() ? RandomRepeatSoundsMask : 0;
        data |= randomRepeatSilences() ? RandomRepeatSilencesMask : 0;
        break;

    case Shuffle:
        data |= shuffleGlobal() ? ShuffleGlobalMask : 0;
        break;

    case Sequential:
        data |= sequentialRememberPosition() ? SequentialRememberPositionMask : 0;
        data |= sequentialGlobal() ? SequentialGlobalMask : 0;
        break;

    case ProgrammerSelected:
        break;
    }

    return data;
}

SoundDefPlaylistSettings& SoundDefPlaylistSettings::operator=( const SoundDefPlaylistSettings& other )
{
    setMode(other.mode());
    setRandomRepeatSounds(other.randomRepeatSounds());
    setRandomRepeatSilences(other.randomRepeatSilences());
    setShuffleGlobal(other.shuffleGlobal());
    setSequentialRememberPosition(other.sequentialRememberPosition());
    setSequentialGlobal(other.sequentialGlobal());

    return *this;
}

bool SoundDefPlaylistSettings::operator==( const SoundDefPlaylistSettings& other ) const
{
    if(mode() != other.mode())
    {
        return false;
    }

    switch(mode())
    {
    case Random:
        return randomRepeatSounds() == other.randomRepeatSounds()
            && randomRepeatSilences() == other.randomRepeatSilences();

    case Shuffle:
        return shuffleGlobal() == other.shuffleGlobal();

    case Sequential:
        return sequentialRememberPosition() == other.sequentialRememberPosition()
            && sequentialGlobal() == other.sequentialGlobal();

    case ProgrammerSelected:
        return true;
    }

    return false;
}

SoundDefPlaylistSettings::OldPlaylistMode SoundDefPlaylistSettings::oldPlaylistMode() const
{
    switch(mode())
    {
    case Random:
        return randomRepeatSounds() ? SOUND_TYPE_RANDOM : SOUND_TYPE_RANDOM_NOREPEAT;

    case Shuffle:
        return shuffleGlobal() ? SOUND_TYPE_SHUFFLE_GLOBAL : SOUND_TYPE_SHUFFLE;

    case Sequential:
        return sequentialRememberPosition() ? 
            (sequentialGlobal() ? SOUND_TYPE_SEQUENTIAL_GLOBAL : SOUND_TYPE_SEQUENTIAL) : 
            SOUND_TYPE_SEQUENTIAL_EVENTRESTART;

    case ProgrammerSelected:
    default:
        return SOUND_TYPE_PROGRAMMER_SELECTED;
    }
}

void SoundDefPlaylistSettings::setOldPlaylistMode( SoundDefPlaylistSettings::OldPlaylistMode mode )
{
    switch(mode)
    {
    case SOUND_TYPE_RANDOM:
    case SOUND_TYPE_RANDOM_NOREPEAT:
        setMode(Random);
        setRandomRepeatSounds(mode == SOUND_TYPE_RANDOM);
        setRandomRepeatSilences(mode == SOUND_TYPE_RANDOM);
        break;

    case SOUND_TYPE_SEQUENTIAL:
    case SOUND_TYPE_SEQUENTIAL_EVENTRESTART:
    case SOUND_TYPE_SEQUENTIAL_GLOBAL:
        setMode(Sequential);
        setSequentialRememberPosition(mode != SOUND_TYPE_SEQUENTIAL_EVENTRESTART);
        setSequentialGlobal(mode == SOUND_TYPE_SEQUENTIAL_GLOBAL);
        break;

    case SOUND_TYPE_SHUFFLE:
    case SOUND_TYPE_SHUFFLE_GLOBAL:
        setMode(Shuffle);
        setShuffleGlobal(mode == SOUND_TYPE_SHUFFLE_GLOBAL);
        break;

    case SOUND_TYPE_PROGRAMMER_SELECTED:
        setMode(ProgrammerSelected);
        break;
            
    default:
        break;
    }
}


SoundDefDef::SoundDefDef()
{
    init((EventProjectI *)0);
}


FMOD_RESULT SoundDefDef::init(EventProjectI *project)
{
    m_flags                  = 0;
    setPlaylistSettings(SoundDefPlaylistSettings());
    m_spawntime_min          = 0;
    m_spawntime_max          = 0;
    m_spawn_max              = 0;
    m_volume                 = 1.0f;
    m_volume_random_min      = 0.0f;
    m_volume_random_max      = 0.0f;
    m_volume_randomization   = 0.0f;
    setVolumeRandMethod(RAND_DEVIATION);
    m_pitch                  = 0.0f;
    m_pitch_random_min       = 0.0f;
    m_pitch_random_max       = 0.0f;
    m_pitch_randomization    = 0.0f;
    setPitchRecalculateMode(RECALCULATE_ALWAYS);
    setPitchRandMethod(RAND_DEVIATION);
    m_position_randomization_min = 0.0f;
    m_position_randomization_max = 0.0f;
    m_triggerdelay_min       = 0;
    m_triggerdelay_max       = 0;
    m_spawncount             = 0;
    m_project                = project;

    return FMOD_OK;
}


FMOD_RESULT SoundDefDef::init( const SoundDefDef* that )
{
    m_flags                  = 0;
    copyPlaylistSettings(*that);
    m_spawntime_min          = that->m_spawntime_min;
    m_spawntime_max          = that->m_spawntime_max;
    m_spawn_max              = that->m_spawn_max;
    m_volume                 = that->m_volume;
    m_volume_random_min      = that->m_volume_random_min;
    m_volume_random_max      = that->m_volume_random_max;
    m_volume_randomization   = that->m_volume_randomization;
    setVolumeRandMethod(that->getVolumeRandMethod());
    m_pitch                  = that->m_pitch;
    m_pitch_random_min       = that->m_pitch_random_min;
    m_pitch_random_max       = that->m_pitch_random_max;
    m_pitch_randomization    = that->m_pitch_randomization;
    setPitchRandMethod(that->getPitchRandMethod());
    setPitchRecalculateMode(that->getPitchRecalculateMode());
    m_position_randomization_min = that->m_position_randomization_min;
    m_position_randomization_max = that->m_position_randomization_max;
    m_triggerdelay_min       = that->m_triggerdelay_min;
    m_triggerdelay_max       = that->m_triggerdelay_max;
    m_spawncount             = that->m_spawncount;
    m_project                = that->m_project;

    return FMOD_OK;
}


FMOD_RESULT SoundDefDef::release()
{
    //AJS change this when use dictionary
    EventSystem_Memory_Free(this);

    return FMOD_OK;
}


void SoundDefDef::validateSpawntimes()
{
    m_spawntime_max = (m_spawntime_max < 0) ? 0 : m_spawntime_max;
    m_spawntime_min = (m_spawntime_min > m_spawntime_max) ? m_spawntime_max : m_spawntime_min;
}


void SoundDefDef::setSpawnIntensity(float spawn_intensity)
{
    // convert old spawn intensity (average spawns/second)
    // to min/max values with the same mean spawn time
    if (spawn_intensity > 0.0f)
    {
        m_spawntime_min = (int)(1000.0f * 0.5f / spawn_intensity);
        m_spawntime_max = (int)(1000.0f * 1.5f / spawn_intensity);
    }
    else
    {
        m_spawntime_min = 0;
        m_spawntime_max = 0;
    }
}


unsigned int SoundDefDef::calculateTriggerDelay()
{
    unsigned int trigger_delay_ms;
    int          system_frequency;

    // Early out if there's no trigger delay
    if (!m_triggerdelay_min && !m_triggerdelay_max)
    {
        return 0;
    }
    // Avoid a call to rand() if min and max are the same
    else if (m_triggerdelay_min == m_triggerdelay_max)
    {
        trigger_delay_ms = m_triggerdelay_min;
    }
    // Otherwise calculate a random trigger delay
    else
    {
        trigger_delay_ms = m_triggerdelay_min + (rand() % (m_triggerdelay_max - m_triggerdelay_min));
    }

    FMOD_RESULT result = g_eventsystemi->m_system->getSoftwareFormat(&system_frequency, 0, 0, 0, 0, 0);
    if (result != FMOD_OK)
    {
        // If this function fails we've got bigger problems than a possibly incorrect trigger delay...
        return 0;
    }

    return trigger_delay_ms * (system_frequency / 1000);
}


RandMethod SoundDefDef::getVolumeRandMethod() const
{
    return (RandMethod)((m_flags >> SOUNDDEFDEF_VOLUMERANDMETHOD_SHIFT) & SOUNDDEFDEF_VOLUMERANDMETHOD_MASK);
}

RandMethod SoundDefDef::getPitchRandMethod() const
{
    return (RandMethod)((m_flags >> SOUNDDEFDEF_PITCHRANDMETHOD_SHIFT) & SOUNDDEFDEF_PITCHRANDMETHOD_MASK);
}

RecalculateMode SoundDefDef::getPitchRecalculateMode() const
{
    return (RecalculateMode)((m_flags >> SOUNDDEFDEF_PITCHRECALCULATEMODE_SHIFT) & SOUNDDEFDEF_PITCHRECALCULATEMODE_MASK);
}

void SoundDefDef::setVolumeRandMethod(RandMethod randmethod)
{
    m_flags &= ~(SOUNDDEFDEF_VOLUMERANDMETHOD_MASK << SOUNDDEFDEF_VOLUMERANDMETHOD_SHIFT);
    m_flags |= (((unsigned int)randmethod) << SOUNDDEFDEF_VOLUMERANDMETHOD_SHIFT);
}

void SoundDefDef::setPitchRandMethod(RandMethod randmethod)
{
    m_flags &= ~(SOUNDDEFDEF_PITCHRANDMETHOD_MASK << SOUNDDEFDEF_PITCHRANDMETHOD_SHIFT);
    m_flags |= (((unsigned int)randmethod) << SOUNDDEFDEF_PITCHRANDMETHOD_SHIFT);
}

void SoundDefDef::setPitchRecalculateMode(RecalculateMode recalculatemode)
{
    m_flags &= ~(SOUNDDEFDEF_PITCHRECALCULATEMODE_MASK << SOUNDDEFDEF_PITCHRECALCULATEMODE_SHIFT);
    m_flags |= (((unsigned int)recalculatemode) << SOUNDDEFDEF_PITCHRECALCULATEMODE_SHIFT);
}


FMOD_RESULT SoundDefDef::accept( EventDataVisitor* visitor )
{
    return visitor->visitSoundDefDef( this );
}

/*===================================================================*/


SoundDef::SoundDef()
{
    init();
}


FMOD_RESULT SoundDef::init()
{
    m_def            = 0;
    m_name           = 0;
    m_numentries     = 0;
    m_entryindex     = -1;
    m_lastentryindex = -1;
    m_shuffleindex   = 0;
    m_shuffletable   = 0;
    m_entry          = 0;

    return FMOD_OK;
}


FMOD_RESULT SoundDef::init(SoundDef *that)
{
    m_def = EventSystem_Object_Alloc(FMOD::SoundDefDef);
    if (!m_def)
    {
        return FMOD_ERR_MEMORY;
    }
    m_def->init(that->m_def);

    if (that->m_name)
    {
        m_name = EventSystem_strdup(that->m_name);
    }
    else
    {
        m_name = 0;
    }
    m_numentries     = 0;
    m_entryindex     = -1;
    m_lastentryindex = -1;
    m_shuffleindex   = 0;
    m_shuffletable   = 0;
    m_entry          = 0;

    return FMOD_OK;
}


FMOD_RESULT SoundDef::release(bool freethis)
{
    SimpleMemPool *pool = m_def->m_project ? m_def->m_project->m_sounddef_pool : 0;

    if (m_name)
    {
        if (m_def->m_project)
        {
            m_def->m_project->stringRepository().free(pool, m_name);
        }
        else
        {
            EventMemPool_free(pool, m_name);
        }
    }

    if (m_entry)
    {
        for (int i=0; i < m_numentries; i++)
        {
            SoundDefEntry *entry = (SoundDefEntry *)&m_entry[i];

            if (entry->m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_WAVETABLE)
            {
                ((SoundDefWaveform *)entry)->release(m_def->m_project);
            }
        }

        EventMemPool_free(pool, m_entry);
    }

    if (m_shuffletable)
    {
        EventSystem_Memory_Free(m_shuffletable);
    }

#ifdef __FMOD_EVENT_TOOL
    if (m_def)
    {
        CHECK_RESULT(m_def->release());
    }
#endif

    if (freethis)
    {
        EventSystem_Memory_Free(this);
    }

    return FMOD_OK;
}


static void shuffleArray(int *shuffletable, int numentries)
{
    int last = shuffletable[numentries - 1];

    for (int i=0; i < numentries; i++)
    {
        int j = i + (rand() % (numentries - i));
        int e = shuffletable[j];
        shuffletable[j] = shuffletable[i];
        shuffletable[i] = e;
    }

    if (shuffletable[0] == last)
    {
        int j = 1 + (rand() % (numentries - 1));
        int e = shuffletable[j];
        shuffletable[j] = shuffletable[0];
        shuffletable[0] = e;
    }
}


FMOD_RESULT SoundDef::getEntry(EventSound *sound, int *entry)
{
    if (!sound || !entry || !m_numentries)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(m_numentries <= 1)
    {
        *entry = 0;
        return FMOD_OK;
    }

    // TODO: Get rid of these hideous SoundDefWaveform type casts
#ifdef __FMOD_EVENT_TOOL
    SoundDefWaveformInternal* entryarray = static_cast<SoundDefWaveformInternal*>(m_entry);
#else
    SoundDefWaveform* entryarray = m_entry;
#endif

    int entryindex = 0;

    switch(m_def->playlistMode())
    {
    case SoundDefPlaylistSettings::Sequential:
        if(m_def->sequentialGlobal())
        {
            if(++m_entryindex >= m_numentries)
            {
                m_entryindex = 0;
            }

            entryindex = m_entryindex;
        }
        else
        {
            entryindex = sound->m_entryindex;

            if(++entryindex >= m_numentries)
            {
                entryindex = 0;
            }
        }
        sound->m_entryindex = (short)entryindex;
    
        break;

    case SoundDefPlaylistSettings::Random:
        {
            int totalweight = 0;

            for(int i = 0; i < m_numentries; ++i)
            {
                totalweight += entryarray[i].m_weight;
            }

            if(totalweight)
            {
                int sum = 0;

                int threshold = rand() % totalweight;
                for(int i = 0; i < m_numentries; ++i)
                {
                    sum += entryarray[i].m_weight;
                    if(sum > threshold)
                    {
                        entryindex = i;
                        break;
                    }
                }

                if(!m_def->randomRepeatSounds() && (entryindex == m_lastentryindex) && (entryarray[entryindex].m_entrytype != FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL))
                {
                    // FIXME: chose sounds at random!!
                    entryindex = (entryindex + 1) % m_numentries;
                }
                else if(!m_def->randomRepeatSilences() && (entryarray[entryindex].m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL) &&
                    (entryarray[m_lastentryindex].m_entrytype == FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL))
                {
                    // FIXME: chose sounds at random!!
                    for(int i = 1; i < m_numentries; ++i)
                    {
                        if(entryarray[(entryindex + i) % m_numentries].m_entrytype != FMOD_EVENT_SOUNDDEF_ENTRYTYPE_NULL)
                        {
                            entryindex = (entryindex + i) % m_numentries;

                            break;
                        }
                    }
                }
            }
        }

        break;

    case SoundDefPlaylistSettings::Shuffle:
        if(m_def->shuffleGlobal())
        {
            if (++m_shuffleindex >= m_numentries)
            {
                m_shuffleindex = 0;
                shuffleArray(m_shuffletable, m_numentries);
            }

            sound->m_entryindex = (short)m_shuffletable[m_shuffleindex];
            entryindex          = sound->m_entryindex;
        }
        else
        {
            CHECK_RESULT(sound->createShuffleTable());

            if (++sound->m_shuffleindex >= m_numentries)
            {
                sound->m_shuffleindex = 0;
                sound->shuffle();
            }

            sound->m_entryindex = sound->m_shuffletable[sound->m_shuffleindex];
            entryindex          = sound->m_entryindex;
        }

        break;
    default:
        break;
    }

    *entry = entryindex;

    m_lastentryindex = entryindex;
    sound->m_lastentryindex = (short)entryindex;

    return FMOD_OK;
}


float SoundDef::getVolume()
{
    float v = m_def->m_volume;

    if (m_def->getVolumeRandMethod() == RAND_DEVIATION)
    {

        if (m_def->m_volume_randomization != 1.0f)
        {
            v *=  m_def->m_volume_randomization + (1.0f - m_def->m_volume_randomization) * ((float)rand() / (float)RAND_MAX);
        }
    }
    else if (m_def->getVolumeRandMethod() == RAND_MINMAX)
    {
        if ((m_def->m_volume_random_min != 1.0f) || (m_def->m_volume_random_max != 1.0f))
        {
            float t = m_def->m_volume_random_max - m_def->m_volume_random_min;

            if (t == 0.0f)
            {
                v *= m_def->m_volume_random_max;
            }
            else
            {
                v *= (m_def->m_volume_random_min + (((rand() % (int)(t * 10000)) + 1) / 10000.0f));
            }
        }
    }

    if (v < 0.0f)
    {
        v = 0.0f;
    }
    else if (v > 1.0f)
    {
        v = 1.0f;
    }
    return v;
}


float SoundDef::getPitch()
{
    float v = 0.0f;
    
    if (m_def->getPitchRandMethod() == RAND_DEVIATION)
    {
        // Pitch is -1.0 -> 1.0f, randomization is 0.0 -> 1.0f
        float randomized_pitch = m_def->m_pitch * PITCH_ENVELOPE_OCTAVE_RANGE;
        if (m_def->m_pitch_randomization != 0.0f)
        {
            randomized_pitch += m_def->m_pitch_randomization * PITCH_ENVELOPE_OCTAVE_RANGE * ((2.0f * (float)rand() / (float)RAND_MAX) - 1.0f);
        }
        v = FMOD_EXP2(randomized_pitch);
    }
    else if (m_def->getPitchRandMethod() == RAND_MINMAX)
    {
        // all pitches are -1.0 -> 1.0f
        v   = FMOD_EXP2(m_def->m_pitch * PITCH_ENVELOPE_OCTAVE_RANGE);
        float min = FMOD_EXP2(m_def->m_pitch_random_min * PITCH_ENVELOPE_OCTAVE_RANGE);
        float max = FMOD_EXP2(m_def->m_pitch_random_max * PITCH_ENVELOPE_OCTAVE_RANGE);
        float t   = max - min;
        int   pp  = (int)(t * 10000.0f);

        if ((t == 0.0f) || !pp)
        {
            v *= max;
        }
        else
        {
            v *= (min + (((rand() % pp) + 1.0f) / 10000.0f));
        }

        if (v < -(PITCH_ENVELOPE_OCTAVE_RANGE * PITCH_ENVELOPE_OCTAVE_RANGE))
        {
            v = -(PITCH_ENVELOPE_OCTAVE_RANGE * PITCH_ENVELOPE_OCTAVE_RANGE);
        }
        else if (v > (PITCH_ENVELOPE_OCTAVE_RANGE * PITCH_ENVELOPE_OCTAVE_RANGE))
        {
            v = (PITCH_ENVELOPE_OCTAVE_RANGE * PITCH_ENVELOPE_OCTAVE_RANGE);
        }
    }

    return v;
}


FMOD_VECTOR SoundDef::getOffset()
{
    FMOD_VECTOR offset = FMOD_Random_Vector(m_def->m_position_randomization_min,
                                            m_def->m_position_randomization_max);

    return offset;
}

FMOD_RESULT SoundDef::accept( EventDataVisitor* visitor )
{
    return visitor->visitSoundDef( this );
}

}
