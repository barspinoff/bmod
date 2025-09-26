/*
    fmod_eventenvelope.h - Event envelope classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_EVENTENVELOPE_H__
#define __FMOD_EVENTENVELOPE_H__

#ifndef _FMOD_H
#include "fmod.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif
#ifndef _FMOD_EVENTDATAVISITOR_H
#include "fmod_eventdatavisitor.h"
#endif

enum MappingMethod
{
    MAPPING_VANILLA = 0,    // First implemented method. Linear STD <-> Linear SI 
    MAPPING_SICENTRIC       // Later method.             Linear STD <-> SI-centric space
};

/*
    Values for EventEnvelopePoint::m_flags
*/
const unsigned int EVENTENVELOPEPOINT_FLAGS_BEZIER        = 0x00000001;
const unsigned int EVENTENVELOPEPOINT_FLAGS_LINEAR        = 0x00000002;
const unsigned int EVENTENVELOPEPOINT_FLAGS_POW2STANDARD  = 0x00000004;
const unsigned int EVENTENVELOPEPOINT_FLAGS_FLATMIDDLE    = 0x00000008;

/*
    Values for EventEnvelopeDef::m_flags
*/
const unsigned int EVENTENVELOPEDEF_FLAGS_MUTE                      = 0x00000001;
const unsigned int EVENTENVELOPEDEF_FLAGS_LASTMUTE                  = 0x00000002;
const unsigned int EVENTENVELOPEDEF_FLAGS_UPDATE                    = 0x00000004;
const unsigned int EVENTENVELOPEDEF_FLAGS_VOLUME                    = 0x00000008; /* WARNING! If you change the values of these then change them in stable branch too! */
const unsigned int EVENTENVELOPEDEF_FLAGS_PITCH                     = 0x00000010;
const unsigned int EVENTENVELOPEDEF_FLAGS_PAN                       = 0x00000020;
const unsigned int EVENTENVELOPEDEF_FLAGS_TIMEOFFSET                = 0x00000040;
const unsigned int EVENTENVELOPEDEF_FLAGS_SURROUNDPAN               = 0x00000080;
const unsigned int EVENTENVELOPEDEF_FLAGS_SPEAKERSPREAD             = 0x00000100;
const unsigned int EVENTENVELOPEDEF_FLAGS_REVERBLEVEL               = 0x00000200;
const unsigned int EVENTENVELOPEDEF_FLAGS_3DPANLEVEL                = 0x00000400;
const unsigned int EVENTENVELOPEDEF_FLAGS_REVERBBALANCE             = 0x00000800;
const unsigned int EVENTENVELOPEDEF_FLAGS_SPAWNINTENSITY            = 0x00001000;
const unsigned int EVENTENVELOPEDEF_FLAGS_OCCLUSION                 = 0x00002000;
const unsigned int EVENTENVELOPEDEF_FLAGS_CACHEVALID                = 0x00004000; /* Runtime only - doesn't need to match in stable branch */
const unsigned int EVENTENVELOPEDEF_FLAGS_SURROUNDPAN_DISABLECENTER = 0x00008000;
const unsigned int EVENTENVELOPEDEF_FLAGS_CHANNELMIX_CH0            = 0x00010000;   /* (channel flag i) == (EVENTENVELOPEDEF_FLAGS_CHANNELMIX_CH0 << i) */
const unsigned int EVENTENVELOPEDEF_FLAGS_CHANNELMIX_MASK           = 0xFFFF0000;
                                                                      /* DO NOT USE ANY OF THE TOP 16 BITS! ALL USED BY CHANNELMIX. */

/*
    Values for EventEnvelopeDef::m_exflags
*/
const unsigned int EVENTENVELOPEDEF_EXFLAGS_USESDSP                 = 0x00000001;
const unsigned int EVENTENVELOPEDEF_EXFLAGS_USINGPROJECTPOOL        = 0x00000002;
const unsigned int EVENTENVELOPEDEF_EXFLAGS_USINGSHAREDPOINTS       = 0x00000004;
const unsigned int EVENTENVELOPEDEF_EXFLAGS_SPEAKER_SP0				= 0x00000100; /* aligned to a byte for masking. */
const unsigned int EVENTENVELOPEDEF_EXFLAGS_SPEAKER_MASK			= 0x0000FF00; /* 8 speakers for max 7.1 channels, again DO NOT USE ANY OF THESE 8 BITS! */


/*
    Values for EventEnvelope::m_flags
*/
const unsigned int EVENTENVELOPE_FLAGS_UPDATE             = 0x00000001;

/*
    Values for EventEnvelopePoint::m_flags
*/
const unsigned int EVENTCROSSFADE_FLAGS_BEZIER            = 0x00000001;
const unsigned int EVENTCROSSFADE_FLAGS_LINEAR            = 0x00000002;
const unsigned int EVENTCROSSFADE_FLAGS_RAISED            = 0x00000004;
const unsigned int EVENTCROSSFADE_FLAGS_POWER_N0_5_MID    = 0x00000008;
const unsigned int EVENTCROSSFADE_FLAGS_POWER_N3_MID      = 0x00000010;
const unsigned int EVENTCROSSFADE_FLAGS_POWER_N4_5_MID    = 0x00000020;
const unsigned int EVENTCROSSFADE_FLAGS_POWER_LATEN3      = 0x00000040;
const unsigned int EVENTCROSSFADE_FLAGS_POWER_EARLYN3     = 0x00000080;

namespace FMOD
{
    class EventParameterDef;
    class EventParameterI;
    class System;
    class DSP;
    class EventMemPool;

    class EventEnvelopePoint
    {
        DECLARE_MEMORYTRACKER_DEFAULT(true, FMOD_EVENT_MEMBITS_EVENTENVELOPEPOINT)

        public :

        float        m_x;
        float        m_y;
        unsigned int m_flags;

        EventEnvelopePoint();
        FMOD_RESULT accept( EventDataVisitor* visitor );

    };


    class EventEnvelopeDef
    {
        DECLARE_MEMORYTRACKER

        private :

        float               m_last_inval;
        float               m_last_outval;

        public :

        unsigned int        m_flags;
        unsigned int        m_exflags;
        int                 m_refcnt;
        char               *m_dsp_name;         // Note: this will be null if the envelope is a non-dsp type like volume, pitch etc.
        int                 m_dsp_paramindex;
        int                 m_parentindex;
        EventEnvelopeDef   *m_parentdef;
        EventParameterDef  *m_parameterdef;
        IndexPointer<EventEnvelopePoint> *m_points;
        short               m_pointcount;
        MappingMethod       m_mappingmethod;    // The way the envelope maps to value's si units.

        EventEnvelopeDef();

        FMOD_RESULT         init(System *system = 0);
        FMOD_RESULT         init(EventEnvelopeDef *that);
        FMOD_RESULT         release(EventMemPool *pool);
        void                releasePointMemory();
        FMOD_RESULT         getValue(float inval, float *outval);
        FMOD_RESULT         accept( EventDataVisitor* visitor );
    };


    class EventEnvelope : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        EventEnvelopeDef   *m_def;              // Definition that this is an instance of
        EventEnvelope      *m_parent;           // Parent instance of this instance 
        DSP                *m_dsp_unit;         // The dsp unit of this instance
        EventParameterI    *m_parameteri;
        unsigned short      m_flags;

        EventEnvelope();

        FMOD_RESULT         init(EventEnvelopeDef *that);
        FMOD_RESULT         release(EventMemPool* pool);
        FMOD_RESULT         accept( EventDataVisitor* visitor );
    };
}


#endif
