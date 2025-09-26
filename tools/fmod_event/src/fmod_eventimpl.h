/*
    fmod_eventimpl.h - Event implementation base class
    Copyright (c), Firelight Technologies Pty, Ltd. 2008-2009.
*/

#ifndef __FMOD_EVENTIMPL_H__
#define __FMOD_EVENTIMPL_H__

#ifndef _FMOD_SETTINGS_H
#include "fmod_settings.h"
#endif
#ifndef __FMOD_EVENT_HPP__
#include "fmod_event.hpp"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{
    class EventI;
    class EventGroupI;
    class EventParameterI;
    class EventParameterDef;
    class EventSound;
    class SimpleMemPool;
    class EventMemPool;
    class SoundDef;
    class File;
    class EventDataVisitor;

    class EventImpl
    {
        DECLARE_MEMORYTRACKER_ONLY

        protected :

        EventI *m_eventi;

        public :

        EventImpl() { m_eventi = 0; }

        virtual FMOD_RESULT init                (EventI *eventi) { m_eventi = eventi; return FMOD_OK; }
        virtual FMOD_RESULT release             (EventMemPool* pool) = 0;
        virtual FMOD_RESULT releaseData         (EventMemPool* pool) = 0;
        virtual FMOD_RESULT unloadAllSounds     () = 0;
        virtual FMOD_RESULT updateTimeParameters(unsigned int delta) = 0;
        virtual FMOD_RESULT update              (unsigned int elapsed_time, unsigned int updateflags) = 0;
        virtual FMOD_RESULT createDSPNetwork    () = 0;
        virtual FMOD_RESULT releaseDSPNetwork   () = 0;
        virtual FMOD_RESULT createStreams       (FMOD_EVENT_MODE eventmode) = 0;
        virtual FMOD_RESULT stop                () = 0;
        virtual FMOD_RESULT buildSoundBankList  () = 0;
        virtual FMOD_RESULT updateEnvelopes     (void *param) = 0;
        virtual FMOD_RESULT getLengthMs         (int *length) = 0;
        virtual FMOD_RESULT getPositionMs       (unsigned int *position) = 0;
        virtual FMOD_RESULT getChannelsPlaying  (int *channelsplaying) = 0;
        virtual FMOD_RESULT getAudibility       (float *volume) = 0;
        virtual FMOD_RESULT estimateAudibility  (float *volume) = 0;
        virtual FMOD_RESULT start               () = 0;
        virtual FMOD_RESULT getParameter        (const char *name, EventParameter **parameter) = 0;
        virtual FMOD_RESULT getParameterByIndex (int index, EventParameter **parameter) = 0;
        virtual FMOD_RESULT getParameterWithDef (EventParameterDef *def, EventParameterI **parameter) = 0;
        virtual FMOD_RESULT getNumParameters    (int *numparameters) = 0;
        virtual FMOD_RESULT getProperty         (const char *propertyname, void *value) = 0;
        virtual FMOD_RESULT getPropertyByIndex  (int propertyindex, void *value) = 0;
        virtual FMOD_RESULT getNumProperties    (int *numproperties) = 0;
        virtual FMOD_RESULT getPropertyInfo     (int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type) = 0;
        virtual FMOD_RESULT getState            (FMOD_EVENT_STATE *state) = 0;
        virtual FMOD_RESULT willTerminate       (int *will_terminate) const = 0;
        virtual FMOD_RESULT getParameterByIndexInternal(int index, EventParameterI **parameter) = 0;
        virtual FMOD_RESULT duplicateEvent      (EventI *dstevent, SimpleMemPool *mempool) = 0;
        virtual FMOD_RESULT copyProperties      (EventI *dstevent) = 0;
        virtual FMOD_RESULT setupInstance       () = 0;
        virtual FMOD_RESULT load                (File *file, unsigned int fileversion) = 0;
        virtual FMOD_RESULT dereferenceSoundnames(int fileversion) = 0;
        virtual FMOD_RESULT soundJustPlayed     (EventSound *sound) = 0;
        virtual FMOD_RESULT soundJustStopped    (EventSound *sound) = 0;
        virtual FMOD_RESULT useSoftware         (EventSound *sound, bool *usesoftware) = 0;
        virtual FMOD_RESULT getPriority         (EventSound *sound, int *priority) = 0;
        virtual FMOD_RESULT getChannelGroup     (EventSound *sound, ChannelGroup **channelgroup) = 0;
        virtual FMOD_RESULT hasPanEnvelope      (EventSound *sound, bool *haspanenvelope) = 0;
		virtual FMOD_RESULT hasSpeakerLevelEnvelope(EventSound *sound, bool *hasenvelope) = 0;
        virtual FMOD_RESULT getSound            (int layerindex, int soundpos, EventSound **sound) = 0;
        virtual FMOD_RESULT rescheduleSounds    () = 0;
        virtual FMOD_RESULT replacePreviousSoundPointers(EventSound *oldsound, EventSound *newsound) = 0;

        virtual FMOD_RESULT setMode             () = 0;
        virtual FMOD_RESULT setMinMaxDistance   () = 0;
        virtual FMOD_RESULT setProperty         (const char *propertyname, void *value) = 0;
        virtual FMOD_RESULT setPropertyByIndex  (int propertyindex, void *value) = 0;
        virtual FMOD_RESULT set3DAttributes     () = 0;
        virtual FMOD_RESULT setReverbProperties () = 0;

        virtual FMOD_RESULT accept              ( EventDataVisitor* visitor ) = 0;

        #ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
        virtual FMOD_RESULT getTimeOffset       (EventSound *sound, float *timeoffset) = 0;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_CONES
        virtual FMOD_RESULT set3DConeSettings   () = 0;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
        virtual FMOD_RESULT set3DDopplerScale   () = 0;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
        virtual FMOD_RESULT setReverbWetLevelDB () = 0;
        virtual FMOD_RESULT setReverbDryLevelDB () = 0;
        #endif

        enum
        {
            WILLTERMINATE_NO        = 0,
            WILLTERMINATE_YES       = 1,
            WILLTERMINATE_UNKNOWN   = 2
        };
    };
}

#endif
