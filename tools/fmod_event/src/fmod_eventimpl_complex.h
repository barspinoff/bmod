/*
    fmod_eventimpl_complex.h - Complex event implementation class
    Copyright (c), Firelight Technologies Pty, Ltd. 2008-2009.
*/

#ifndef __FMOD_EVENTIMPL_COMPLEX_H__
#define __FMOD_EVENTIMPL_COMPLEX_H__

#ifndef __FMOD_EVENTIMPL_H__
#include "fmod_eventimpl.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{
    class EventSound;
    class EventLayer;

    class EventImplComplex : public EventImpl
    {
        DECLARE_MEMORYTRACKER

        private :

        friend class EventDataVisitor;

        LinkedListNode m_layerhead;
        LinkedListNode m_parameterhead;
        LinkedListNode m_userpropertyhead;

        FMOD_RESULT updateSound         (EventSound *sound, unsigned int updateflags, bool *freq_changed = 0, bool forceupdatereverb = false);
        FMOD_RESULT startEffects        (bool start);
        FMOD_RESULT loadEnvelopes       (File *file, unsigned int fileversion, EventLayer *eventlayer, int num_envelopes);
        int         paramWillTerminate  (const EventParameterI *param) const;


        public :

        EventImplComplex();

        inline LinkedListNode *get_layerhead()        { return &m_layerhead; }
        inline LinkedListNode *get_parameterhead()    { return &m_parameterhead; }
        inline LinkedListNode *get_userpropertyhead() { return &m_userpropertyhead; }

        FMOD_RESULT release             (EventMemPool* pool);
        FMOD_RESULT releaseData         (EventMemPool* pool);
        FMOD_RESULT unloadAllSounds     ();
        FMOD_RESULT updateTimeParameters(unsigned int delta);
        FMOD_RESULT update              (unsigned int elapsed_time, unsigned int updateflags);
        FMOD_RESULT createDSPNetwork    ();
        FMOD_RESULT releaseDSPNetwork   ();
        FMOD_RESULT createStreams       (FMOD_EVENT_MODE eventmode);
        FMOD_RESULT stop                ();
        FMOD_RESULT buildSoundBankList  ();
        FMOD_RESULT updateEnvelopes     (void *param);
        FMOD_RESULT getLengthMs         (int *length);
        FMOD_RESULT getPositionMs       (unsigned int *position);
        FMOD_RESULT getChannelsPlaying  (int *channelsplaying);
        FMOD_RESULT getAudibility       (float *volume);
        FMOD_RESULT estimateAudibility  (float *volume);
        FMOD_RESULT start               ();
        FMOD_RESULT getParameter        (const char *name, EventParameter **parameter);
        FMOD_RESULT getParameterByIndex (int index, EventParameter **parameter);
        FMOD_RESULT getParameterWithDef (EventParameterDef *def, EventParameterI **parameter);
        FMOD_RESULT getNumParameters    (int *numparameters);
        FMOD_RESULT getProperty         (const char *propertyname, void *value);
        FMOD_RESULT getPropertyByIndex  (int propertyindex, void *value);
        FMOD_RESULT getNumProperties    (int *numproperties);
        FMOD_RESULT getPropertyInfo     (int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type);
        FMOD_RESULT getState            (FMOD_EVENT_STATE *state);
        FMOD_RESULT willTerminate       (int *will_terminate) const;
        FMOD_RESULT getParameterByIndexInternal(int index, EventParameterI **parameter);
        FMOD_RESULT duplicateEvent      (EventI *dstevent, SimpleMemPool *mempool);
        FMOD_RESULT copyProperties      (EventI *dstevent);
        FMOD_RESULT setupInstance       ();
        FMOD_RESULT load                (File *file, unsigned int fileversion);
        FMOD_RESULT dereferenceSoundnames(int fileversion);
        FMOD_RESULT soundJustPlayed     (EventSound *sound);
        FMOD_RESULT soundJustStopped    (EventSound *sound);
        FMOD_RESULT useSoftware         (EventSound *sound, bool *usesoftware);
        FMOD_RESULT getPriority         (EventSound *sound, int *priority);
        FMOD_RESULT getChannelGroup     (EventSound *sound, ChannelGroup **channelgroup);
        FMOD_RESULT hasPanEnvelope      (EventSound *sound, bool *haspanenvelope);
		FMOD_RESULT hasSpeakerLevelEnvelope(EventSound *sound, bool *hasenvelope);
        FMOD_RESULT getSound            (int layerindex, int soundpos, EventSound **sound);
        FMOD_RESULT rescheduleSounds    ();
        FMOD_RESULT replacePreviousSoundPointers(EventSound *oldsound, EventSound *newsound);

        FMOD_RESULT setMode             ();
        FMOD_RESULT setMinMaxDistance   ();
        FMOD_RESULT setProperty         (const char *propertyname, void *value);
        FMOD_RESULT setPropertyByIndex  (int propertyindex, void *value);
        FMOD_RESULT set3DAttributes     ();
        FMOD_RESULT setReverbProperties ();

        FMOD_RESULT accept              ( EventDataVisitor* visitor );

        #ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
        FMOD_RESULT getTimeOffset       (EventSound *sound, float *timeoffset);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_CONES
        FMOD_RESULT set3DConeSettings   ();
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
        FMOD_RESULT set3DDopplerScale   ();
        #endif
        #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
        FMOD_RESULT setReverbWetLevelDB ();
        FMOD_RESULT setReverbDryLevelDB ();
        #endif
    };
}

#endif
