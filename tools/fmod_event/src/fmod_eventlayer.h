/*
    fmod_eventlayer.h - Event layer class
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTLAYER_H__
#define __FMOD_EVENTLAYER_H__

#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef _FMOD_H
#include "fmod.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

/*
    Values for EventLayer::m_flags
*/
const unsigned int EVENTLAYER_FLAGS_MUTE         = 0x00000001;
const unsigned int EVENTLAYER_FLAGS_USESSOFTWARE = 0x00000002;
//const unsigned int EVENTLAYER_FLAGS_????????     = 0x00000004;
const unsigned int EVENTLAYER_FLAGS_DISABLE      = 0x00000008;
const unsigned int EVENTLAYER_FLAGS_USESDSP      = 0x00000010;


namespace FMOD
{
    class EventI;
    class EventEnvelope;
    class EventEnvelopeDef;
    class EventParameterI;
    class EventSound;
    class ChannelGroup;

    class EventLayer : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        EventI            *m_eventi;
        unsigned int       m_flags;
		int                m_priority;
        int                m_playcount;
        EventParameterI   *m_controlparameter;
        ChannelGroup      *m_channelgroup;
        ChannelGroup      *m_channelgroup_mem;
        EventSound        *m_pendingsound;
        LinkedListNode     m_soundhead;
        LinkedListNode     m_envelopehead;
        EventEnvelope     *m_envelopememory;
        EventEnvelopeDef  *m_envelopedefmemory;

        #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
        float              m_spawn_intensity;
        #endif

        EventLayer();

        FMOD_RESULT        init();
        FMOD_RESULT        init(EventLayer *that);
        FMOD_RESULT        release(EventMemPool* pool);

        FMOD_RESULT        dereferenceParentEnvelopes();
        FMOD_RESULT        update();
        FMOD_RESULT        createDSPNetwork(ChannelGroup *parentchannelgroup);
        FMOD_RESULT        releaseDSPNetwork();
        FMOD_RESULT        startEffects(bool start);
        FMOD_RESULT        getLatestEndTime(FMOD_UINT64 *end_time, EventSound **sound);
        FMOD_RESULT        rescheduleSounds();
        FMOD_RESULT        replacePreviousPointers(EventSound *oldsound, EventSound *newsound);
        bool               otherSoundsPlaying(EventSound *sound);
        bool               willTerminate() const;
        EventEnvelope     *getEnvelope(unsigned int envelopeflag);
        FMOD_RESULT        accept( EventDataVisitor* visitor ) { return visitor->visitEventLayer( this ); }
    };
}

#endif
