/*
    fmod_eventsound.h - Event sound classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTSOUND_H__
#define __FMOD_EVENTSOUND_H__

#ifndef _FMOD_H
#include "fmod.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

/*
    Values for EventSound::m_flags
*/
const unsigned int EVENTSOUND_FLAGS_ONESHOTINUSE        = 0x00000001;
const unsigned int EVENTSOUND_FLAGS_LOOP_CUTOFF         = 0x00000002;
const unsigned int EVENTSOUND_FLAGS_LOOP_ONESHOT        = 0x00000004;
const unsigned int EVENTSOUND_FLAGS_PLAYING             = 0x00000008;
const unsigned int EVENTSOUND_FLAGS_LOOP_PLAYTOEND      = 0x00000010;
const unsigned int EVENTSOUND_FLAGS_START_WAITPREVIOUS  = 0x00000020;
const unsigned int EVENTSOUND_FLAGS_ACTIVE              = 0x00000080;
const unsigned int EVENTSOUND_FLAGS_HASPLAYED           = 0x00000100;
const unsigned int EVENTSOUND_FLAGS_RESCHEDULE          = 0x00000200;   
const unsigned int EVENTSOUND_FLAGS_RECALCULATE_PITCH   = 0x00000400;   
const unsigned int EVENTSOUND_FLAGS_JUST_PLAYED         = 0x00000800;   

/*
    Masks for EventSound::m_flags
*/
const unsigned int EVENTSOUND_MASK_PLAYING           = EVENTSOUND_FLAGS_PLAYING;
const unsigned int EVENTSOUND_MASK_START_WAITPREVIOUS= EVENTSOUND_FLAGS_START_WAITPREVIOUS;
const unsigned int EVENTSOUND_MASK_RECALCULATE_ALL   = EVENTSOUND_FLAGS_RECALCULATE_PITCH;   

/*
    Values for EventSoundDef::m_flags
*/
const unsigned int EVENTSOUNDDEF_MASK_FADEIN_TYPE       = 0x0000000f;
const unsigned int EVENTSOUNDDEF_SHIFT_FADEIN_TYPE      = 0;
const unsigned int EVENTSOUNDDEF_MASK_FADEOUT_TYPE      = 0x000000f0;
const unsigned int EVENTSOUNDDEF_SHIFT_FADEOUT_TYPE     = 4;
const unsigned int EVENTSOUNDDEF_FLAGS_AUTOPITCHENABLED = 0x00000100;
const unsigned int EVENTSOUNDDEF_MASK_AUTOPITCHPARAM    = 0x00000200;
const unsigned int EVENTSOUNDDEF_FLAGS_AUTOPITCHPARAM_PRIMARY = 0x00000000;
const unsigned int EVENTSOUNDDEF_FLAGS_AUTOPITCHPARAM_CONTROL = 0x00000200;

const unsigned int EVENTSOUND_RAMPDOWNTIME = 20;        // Time in ms to wait between channel->setVolume(0) and channel->stop() in order to avoid clicking on eventsound->stopSound()

namespace FMOD
{
    class SoundDef;
    class EventLayer;
    class Sound;
    class DSP;
    class Channel;
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    class SimpleMemPool;
#endif

    class EventSoundDef
    {
        DECLARE_MEMORYTRACKER

        public :

        int                m_refcnt;
        SoundDef          *m_sounddef;
        char              *m_sounddefname;
        float              m_x;
        float              m_width;
        float              m_volume;
        float              m_fadein;
        float              m_fadeout;
        float              m_autopitchreference;
        float              m_autopitchatzero;
        float              m_finetune;
        int                m_loopcount;
        unsigned int       m_flags;

        EventSoundDef();

        FMOD_RESULT        init();
        FMOD_RESULT        init(EventSoundDef *that);
        FMOD_RESULT        release(EventMemPool* pool);

        FMOD_RESULT        setSoundDefName(const char *sounddefname);
        FMOD_RESULT        accept( EventDataVisitor* visitor ) { return visitor->visitEventSoundDef(this); }

    };


    class EventSound : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        EventSoundDef     *m_def;
        EventLayer        *m_layer;
        EventSound        *m_previous_sound;    // The sound this sound is waiting for
        EventI            *m_eventi;
        unsigned int       m_flags;
        Sound             *m_sound;
        bool               m_notreadysound;
        DSP               *m_dsp;
        Channel           *m_channel;
        Channel           *m_last_channel;
        short              m_nextentryindex;    // The next SoundDef entry to use. Need to remember this for virtual oneshots for instance
        short              m_lastentryindex;    // The last SoundDef entry that was used
        short              m_entryindex;        // Keep track of last entry for sequential playmode - reset to -1 to restart the sequence (it pre-increments)
        short             *m_shuffletable;
        short              m_shuffleindex;
        short              m_shufflesize;
        float              m_spawn_timer;
        short              m_spawn_current;
        EventSound        *m_parentsound;
        float              m_sounddefvolume;    // Randomised volume from sounddef
        float              m_sounddefpitch;     // Randomised pitch from sounddef
		FMOD_VECTOR        m_sounddefoffset;    // Randomised offset from sounddef
        float              m_last_volume;
        float              m_last_freq;
        float              m_last_pan;
        LinkedListNode     m_oneshothead;
        int                m_stream_time;
        unsigned int       m_rampdowntime;
        unsigned short     m_spawncount_count;
        int                m_triggerdelay_timer;

        EventSound();

        FMOD_RESULT        init(EventSoundDef *that);
        FMOD_RESULT        release(EventMemPool* pool, bool releasedef = true);

        FMOD_RESULT        load(FMOD_MODE mode, bool *dontplay = 0);
        FMOD_RESULT        loadFromFEV(File *file, unsigned int fileversion);
        FMOD_RESULT        unload();
        FMOD_RESULT        stopSound(bool immediate = false);
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        FMOD_RESULT        createOneshotSounds(SimpleMemPool *mempool);
#else
        FMOD_RESULT        createOneshotSounds();
#endif
        FMOD_RESULT        releaseOneshotSounds(EventMemPool* pool);
        FMOD_RESULT        createShuffleTable();
        void               shuffle();
        bool               isWaitPrevious() const;
        FMOD_RESULT        clearPending();
        bool               isStartPending();
        bool               isSoundPlaying();
        bool               willTerminate() const;
        FMOD_RESULT        setStartPending();
        EventSound*        getTopLevelSound();
        FMOD_RESULT        getEarliestPlayingSound(EventSound **sound);
        FMOD_RESULT        isCurrentlyLooping(bool *looping);
        FMOD_RESULT        getStartTime(FMOD_UINT64 *start_time);
        FMOD_RESULT        getEndTime(FMOD_UINT64 *end_time);
        FMOD_RESULT        getLatestEndTime(FMOD_UINT64 *end_time, EventSound **sound);
        FMOD_RESULT        reschedule();
        FMOD_RESULT        rescheduleAll();
        FMOD_RESULT        setReschedulePending();
        FMOD_RESULT        replacePreviousPointers(EventSound *oldsound, EventSound *newsound);

        FMOD_RESULT        setMode(FMOD_MODE mode);
        FMOD_RESULT        setMinMaxDistance(float min, float max);
        FMOD_RESULT        set3DAttributes(const FMOD_VECTOR *position, const FMOD_VECTOR *velocity, const FMOD_VECTOR *orientation);

        FMOD_RESULT        accept( EventDataVisitor* visitor ) { return visitor->visitEventSound( this ); }
        
        bool               needsSampleAccurate() const { return isWaitPrevious() || getSoundDefDef()->m_triggerdelay_max; }

        #ifdef FMOD_EVENT_SUPPORT_CONES
        FMOD_RESULT        set3DConeSettings(float i_angle, float o_angle, float o_volume);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
        FMOD_RESULT        set3DDopplerScale(float value);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
        FMOD_RESULT        setReverbWetLevelDB(float db);
        FMOD_RESULT        setReverbDryLevelDB(float db);
        #endif

        private :

        FMOD_RESULT        getProgrammerSelectedIndex(int *index);
        
        SoundDefDef*       getSoundDefDef() const { return m_def->m_sounddef->m_def; } 

    };
}


#endif
