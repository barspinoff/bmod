/*
    fmod_eventi.h - Implementation of data-driven event classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2006.
*/

#ifndef __FMOD_EVENTI_H__
#define __FMOD_EVENTI_H__

#ifndef _FMOD_SETTINGS_H
#include "fmod_settings.h"
#endif
#ifndef __FMOD_EVENTIMPL_H__
#include "fmod_eventimpl.h"
#endif
#ifndef __FMOD_EVENT_HPP__
#include "fmod_event.hpp"
#endif
#ifndef _FMOD_EVENTDATAVISITOR_H
#include "fmod_eventdatavisitor.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _INC_STDIO      // Could do to be more cross-platform...
#include <stdio.h>
#endif
#ifndef _INC_STRING
#include <string.h>
#endif
#ifndef _FMOD_FILE_DISK_H
#include "fmod_file_disk.h"
#endif
#ifndef _FMOD_SOUNDDEF_H
#include "fmod_sounddef.h"
#endif
#ifndef __FMOD_EVENTPARAMETERI_H__
#include "fmod_eventparameteri.h"
#endif
#ifndef _FMOD_TYPES_H
#include "fmod_types.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

#ifndef __FMOD_EVENT_TOOL
#define USE_SIMPLEMEMPOOL_DUPLICATEEVENT
#endif

#define EventSystem_Memory_Alloc      FMOD_Memory_Alloc
#define EventSystem_Memory_Calloc     FMOD_Memory_Calloc
#define EventSystem_Memory_ReAlloc    FMOD_Memory_ReAlloc
#define EventSystem_Memory_Free       FMOD_Memory_Free
#define EventSystem_Object_Alloc      FMOD_Object_Alloc
#define EventSystem_Object_Calloc     FMOD_Object_Calloc
#define EventSystem_strdup            FMOD_strdup

#define std2si_lin(x, simin, simax) ( (simin) + (x) * ((simax) - (simin)) )
#define std2si_exp(x, logsimin, logsimax) (FMOD_EXP((logsimin) + (x) * ((logsimax) - (logsimin))))

// Maps range {0,1} to {0, 60} passing through point (0.25, 1.0)
// evaluate range factor using Solve[k*(1 - ((k - 1)/k)^0.25) == 1/60, k]
// Then:
// power factor is logB((k-1)/k)
// then multiply range factor by 60 to scale to 60s @x=1
#define std2si_timeoffset(x)        (0.3986665550082f * (FMOD_EXP(((x) * 5.020596941f)) - 1.0f))

// Maps range {0,1} to {0, 100} passing through point (0.25, 1.0)
// evaluate range factor using Solve[k*(1 - ((k - 1)/k)^0.25) == 1/100, k]
// Then:
// power factor is logB((k-1)/k) == log((k-1)/k) * 4
// then multiply range factor by 100 to scale to 100 @x=1
#define std2si_spawnintensity(x)    (0.3078085189382548f * (FMOD_EXP(((x) * 5.786520925f)) - 1.0f))

typedef struct
{
    float x;
    float y;
} FMOD_POINT;

enum SurroundMode
{
    kPAN_MODE_5_1 = 0,
    kPAN_MODE_7_1,
    kPAN_MODE_4_1,
    kPAN_MODE_6_1,
    kPAN_MODE_COUNT
};

enum CrossFadeType
{
    CROSSFADE_BEZIER         = 0,
    CROSSFADE_LINEAR         = 1,
    CROSSFADE_RAISED         = 2,
    CROSSFADE_POWER_N0_5_MID = 3,
    CROSSFADE_POWER_N3_MID   = 4,
    CROSSFADE_POWER_N4_5_MID = 5,
    CROSSFADE_POWER_LATEN3   = 6,
    CROSSFADE_POWER_EARLYN3  = 7
};

/*
    Values for EventI::m_flags
*/
typedef unsigned int EVENT_FLAGS;

const unsigned int EVENT_FLAGS_INCALLBACK               = 0x00000001; /* Set if we're inside an event callback. Used to stop user from calling freeEventData etc. */
// const unsigned int EVENT_FLAGS_MUSIC                   = 0x00000002;
const unsigned int EVENT_FLAGS_PANMODE_SPEAKERMIX       = 0x00000004; /* Sound designer has set static speaker mix values */
const unsigned int EVENT_FLAGS_PANMODE_SURROUND         = 0x00000008; /* Sound designer has used a surround pan effect so speaker mix needs to be updated per frame */
const unsigned int EVENT_FLAGS_UPDATE_CONES             = 0x00000010;
const unsigned int EVENT_FLAGS_LOADING                  = 0x00000020; /* Set if programmer sounds are loading; soundbanks are handled by m_soundbankloadingflags */
// const unsigned int EVENT_FLAGS_NEEDPOOLMEM             = 0x00000040;
// const unsigned int EVENT_FLAGS_STEALNEXT               = 0x00000080;
const unsigned int EVENT_FLAGS_STEALOLDEST              = 0x00000100; /* Max playbakcs behaviour. Default */
const unsigned int EVENT_FLAGS_STEALNEWEST              = 0x00000200;
const unsigned int EVENT_FLAGS_STEALQUIETEST            = 0x00000400;
const unsigned int EVENT_FLAGS_STEALFAIL                = 0x00000800;
const unsigned int EVENT_FLAGS_PLAYING                  = 0x00001000;
const unsigned int EVENT_FLAGS_PAUSED                   = 0x00002000;
const unsigned int EVENT_FLAGS_MUTE                     = 0x00004000;
const unsigned int EVENT_FLAGS_FORCESOFTWARE            = 0x00008000;
const unsigned int EVENT_FLAGS_CREATEDSTREAMS           = 0x00010000;
const unsigned int EVENT_FLAGS_SAMPLEACCURATE           = 0x00020000; /* Set if the event needs sample-accurate behaviour (e.g. for "Wait for previous" EventSounds) */
const unsigned int EVENT_FLAGS_ONESHOTSPLAYING          = 0x00040000;
const unsigned int EVENT_FLAGS_ONESHOT                  = 0x00080000; /* Oneshot event - stops when no channels playing */
const unsigned int EVENT_FLAGS_FADINGOUT                = 0x00100000;
const unsigned int EVENT_FLAGS_FADINGIN                 = 0x00200000;
const unsigned int EVENT_FLAGS_USESDSP                  = 0x00400000;   
const unsigned int EVENT_FLAGS_STEALFAILIFQUIETEST      = 0x00800000; /* More max playbacks behaviour.*/
const unsigned int EVENT_FLAGS_PARAMSTOP_PENDING        = 0x01000000; /* A parameter wants to stop this event */
const unsigned int EVENT_FLAGS_RELEASING                = 0x02000000; 
const unsigned int EVENT_FLAGS_UPDATE_DISTANCEPARAM     = 0x04000000;
// const unsigned int EVENT_FLAGS_EFFECT                   = 0x08000000;
const unsigned int EVENT_FLAGS_FAILED_MAXSTREAMS        = 0x10000000;
// const unsigned int EVENT_FLAGS_WAVEDATA_INC_WHEN_LOADED = 0x20000000;
const unsigned int EVENT_FLAGS_PITCHRANDUNITS_SEMITONES = 0x40000000;
const unsigned int EVENT_FLAGS_PITCHRANDUNITS_TONES     = 0x80000000;
const unsigned int EVENT_FLAGS_PITCHRANDUNITS_OCTAVES   = 0x00000000;
const unsigned int EVENT_FLAGS_PITCHRANDUNITS_MASK      = 0xC0000000;

/* These flags are unique to each event instance so don't mess with them when setting flags for all instances */
const unsigned int EVENT_FLAGS_INSTANCEUNIQUE     = EVENT_FLAGS_PLAYING | EVENT_FLAGS_PAUSED | EVENT_FLAGS_MUTE | EVENT_FLAGS_ONESHOTSPLAYING | EVENT_FLAGS_FADINGOUT | EVENT_FLAGS_FADINGIN;
const unsigned int EVENT_FLAGS_UPDATE_FLAGS       = EVENT_FLAGS_UPDATE_CONES;


/*
    Values for EventI::m_exflags (short int)
*/
const short int EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_ENABLED      = 0x0001;
const short int EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_0            = 0x0100;
const short int EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_1            = 0x0200;
const short int EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_2            = 0x0400;
const short int EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_3            = 0x0800;
const short int EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_AND_SPEAKERS = 0x1000;

const short int EVENT_EXFLAGS_WIIU_CONTROLLER_UNUSED_0           = 0x0001;    // Reuse Wii bits here
const short int EVENT_EXFLAGS_WIIU_CONTROLLER_TV                 = 0x0100;
const short int EVENT_EXFLAGS_WIIU_CONTROLLER_DRC                = 0x0200;
const short int EVENT_EXFLAGS_WIIU_CONTROLLER_UNUSED_1           = 0x0400;
const short int EVENT_EXFLAGS_WIIU_CONTROLLER_UNUSED_2           = 0x0800;
const short int EVENT_EXFLAGS_WIIU_CONTROLLER_UNUSED_3           = 0x1000;

const short int EVENT_EXFLAGS_TYPE_COMPLEX                       = 0x0008;
const short int EVENT_EXFLAGS_TYPE_SIMPLE                        = 0x0010;
const short int EVENT_EXFLAGS_USEINSTANCEPOOL                    = 0x0020;    // This event should use the instance pool - applies to both parent and instances
const short int EVENT_EXFLAGS_POOLEDINSTANCE                     = 0x0040;    // This event is an actual pooled instance from the instance pool
const short int EVENT_EXFLAGS_INSTANCEINUSE                      = 0x0080;    // This pooled instance is in use
const short int EVENT_EXFLAGS_EFFECTS_AFFECT_REVERB              = 0x2000;

const short int EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK         = 0x1f00;    // Shared with WiiU
const short int EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_SHIFT        = 0x0008;    // ...
const short int EVENT_EXFLAGS_TYPE_MASK                          = 0x0018;

/*
    Values for EventGroupI::m_flags
*/
// const unsigned int EVENTGROUP_FLAGS_NEEDPOOLMEM   = 0x00000001;


/*
    OLDEST_SUPPORTED_FEV_FILEVERSION is the oldest fev version we can load - this is basic backwards compatibility.

    NEWEST_SUPPORTED_FEV_FILEVERSION is the newest fev version we can load but it doesn't mean we support all the functionality in 
    it though - we might skip stuff in the fev that we don't support. This is so stable version can load dev version fevs because 
    the tool will always be versions ahead of the stable branch and we need to allow people to use dev version tool with stable
    version runtime.

    FEV_FILEVERSION is the actual fev version that we support all the functionality of. Anything beyond this version is new dev 
    branch stuff and is unsupported.

    If this is the dev branch then NEWEST_SUPPORTED_FEV_FILEVERSION == FEV_FILEVERSION always.
    If this is the stable branch then NEWEST_SUPPORTED_FEV_FILEVERSION >= FEV_FILEVERSION always.
*/
const unsigned int OLDEST_SUPPORTED_FEV_FILEVERSION = 0x00070000;
const unsigned int NEWEST_SUPPORTED_FEV_FILEVERSION = 0x00450000;
const unsigned int FEV_FILEVERSION                  = 0x00450000;

const float        PITCH_ENVELOPE_OCTAVE_RANGE  = 4.0f;
const char         DSPUNIT_VOLUME_NAME[]        = "Volume";
const char         DSPUNIT_PITCH_NAME[]         = "Pitch";
const char         DSPUNIT_PAN_NAME[]           = "Pan";
const char         DSPUNIT_SURROUNDPAN_NAME[]   = "Surround pan";
const char         DSPUNIT_SPEAKERSPREAD_OLDNAME[] = "Speaker spread";
const char         DSPUNIT_SPEAKERSPREAD_NAME[] = "3D Speaker spread";
const char         DSPUNIT_SPEAKERLEVEL_NAME[]  = "Speaker Level";
const char         DSPUNIT_REVERBLEVEL_NAME[] =   "Reverb Level";
const char         DSPUNIT_REVERBBALANCE_NAME[] = "Reverb Balance";
const char         DSPUNIT_3DPANLEVEL_NAME[]    = "3D Pan Level";
const char         DSPUNIT_TIMEOFFSET_NAME[]    = "Time offset";
const char         DSPUNIT_SPAWNINTENSITY_NAME[]= "Spawn Intensity";
const char         DSPUNIT_CHANNELMIX_NAME[]    = "Channel Mix";
const char         DSPUNIT_OCCLUSION_NAME[]     = "Occlusion";
const unsigned int FEV_MAGIC                    = 0x31564546;
const int          FMOD_EVENTLAYER_MAXBANKREFS  = 16;
const char         CATEGORY_NAME_MASTER[]       = "master";
const char         CATEGORY_NAME_MUSIC[]        = "music";
const int          DEFAULT_MAX_STREAMS          = 10;
const int          DEFAULT_STEAL_PRIORITY       = 10000;
const float        DEFAULT_SPEAKERLEVELS[FMOD_SPEAKER_MAX] =
{
    1.0f,
    1.0f,
    0.0f,
    0.0f,
    0.0f,
    0.0f,
    0.0f,
    0.0f
};

#define OCTAVES_TO_LINEAR(_x) (FMOD_EXP2((_x) * PITCH_ENVELOPE_OCTAVE_RANGE))
#define LINEAR_TO_OCTAVES(_x) ((FMOD_LOG(_x) / FMOD_LOG(2.0f)) / PITCH_ENVELOPE_OCTAVE_RANGE)

namespace FMOD
{
    class EventCategoryI;
    class EventEnvelope;
    class EventGroupI;
    class EventI;
    class EventLayer;
    class EventParameterDef;
    class EventParameterI;
    class EventSound;
    class EventSystemI;
    class SoundBank;
    class SimpleMemPool;

    /*
        These values are written to FEVs!

        To maintain backwards compatibility:
        * Don't remove items from this list.
        * Only add items at the end of this list, just before OBJECTCOUNT_MAX.
    */
    enum ObjectCount
    {
        OBJECTCOUNT_EVENTPROJECT = 0,
        OBJECTCOUNT_SOUNDBANK,
        OBJECTCOUNT_EVENTCATEGORY,
        OBJECTCOUNT_EVENTGROUP,
        OBJECTCOUNT_USERPROPERTY,
        OBJECTCOUNT_EVENTPARAMETER,
        OBJECTCOUNT_EVENTENVELOPE,
        OBJECTCOUNT_EVENTENVELOPEPOINT,
        OBJECTCOUNT_EVENTSOUND,
        OBJECTCOUNT_EVENTLAYER,
        OBJECTCOUNT_EVENTSIMPLE,
        OBJECTCOUNT_EVENTCOMPLEX,
        OBJECTCOUNT_REVERBDEF,
        OBJECTCOUNT_SOUNDDEFWAVEFORM,
        OBJECTCOUNT_SOUNDDEFOSCILLATOR,
        OBJECTCOUNT_SOUNDDEFNULL,
        OBJECTCOUNT_SOUNDDEFPROGRAMMER,
        OBJECTCOUNT_SOUNDDEF,
        OBJECTCOUNT_SUSTAINPOINT,
        OBJECTCOUNT_CHAR_EVENTPROJECT_NAME,
        OBJECTCOUNT_CHAR_SOUNDBANK_NAME,
        OBJECTCOUNT_CHAR_EVENTCATEGORY_NAME,
        OBJECTCOUNT_CHAR_EVENTGROUP_NAME,
        OBJECTCOUNT_CHAR_USERPROPERTY_NAME,
        OBJECTCOUNT_CHAR_USERPROPERTY_VALUE,
        OBJECTCOUNT_CHAR_EVENTPARAMETER_NAME,
        OBJECTCOUNT_CHAR_EVENTENVELOPE_DSPNAME,
        OBJECTCOUNT_CHAR_EVENT_NAME,
        OBJECTCOUNT_CHAR_EVENT_PARENTCATEGORY,
        OBJECTCOUNT_CHAR_REVERBDEF_NAME,
        OBJECTCOUNT_CHAR_SOUNDDEFWAVEFORM_FILENAME,
        OBJECTCOUNT_CHAR_SOUNDDEFWAVEFORM_BANKNAME,
        OBJECTCOUNT_CHAR_SOUNDDEF_PATH,
        OBJECTCOUNT_MAX
    };

    FMOD_INLINE void getDefaultReverbChannelProperties(FMOD_REVERB_CHANNELPROPERTIES *prop)
    {
        FMOD_REVERB_CHANNELPROPERTIES cprop =
        {
            0,          // Direct;               /* [in/out] -10000, 1000,  0,       direct path level (at low and mid frequencies) (win32/Xbox) */
            0,          // Room;                 /* [in/out] -10000, 1000,  0,       room effect level (at low and mid frequencies) (win32/Xbox/Gamecube/Xbox360) */
            FMOD_REVERB_CHANNELFLAGS_DEFAULT, //unsigned int Flags;                /* [in/out] FMOD_REVERB_CHANNELFLAGS - modifies the behavior of properties (win32) */
            0,
        };

        if (prop)
        {
            FMOD_memcpy(prop, &cprop, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
        }
        /*
            TODO: default_reverbproperties has defaults for EAX4 - depending on what version of EAX
                  we have at runtime, we need to tweak the defaults a bit. This means we need to do
                  a getDriverCaps somewhere to get the EAX version.
        */
        /*AJS
            if (eax3)
            {
                prop->DopplerFactor       = 0.0f;
                prop->AirAbsorptionFactor = 1.0f
            }
            else if (eax2)
            {
                prop->AirAbsorptionFactor = 1.0f
                prop->OcclusionRoomRatio  = 0.5f;
            }
        AJS*/
    }

    /*
        Event handle :

        pEEEEEEE EEEEEEII IIIIIRRR RRRRRRRR     if p = 0, I = index into event's instance array
        pPPPPPPP IIIIIIII IIIIRRRR RRRRRRRR     if p = 1, I = index into project instance pool

        p = pool flag
        E = event id
        I = instance
        R = reference count
    */

    // This flag specifies whether this is a handle for a normal instance or a pooled instance. They're addressed differently.
    const unsigned int EVENTHANDLE_POOL_BITS               = 1;     // pool flag

    // For normal instance handles (p = 0)
    const unsigned int EVENTHANDLE_ID_BITS                 = 13;    // 8192 events
    const unsigned int EVENTHANDLE_INSTANCE_BITS           = 7;     // 128  instances (per event)
    const unsigned int EVENTHANDLE_REFCNT_BITS             = 11;    // 2048 refcnt

    // For pooled instance handles (p = 1)
    const unsigned int EVENTHANDLE_POOL_PROJECT_BITS       = 7;     // 128  projects
    const unsigned int EVENTHANDLE_POOL_INSTANCE_BITS      = 12;    // 4096 instances
    const unsigned int EVENTHANDLE_POOL_REFCNT_BITS        = 12;    // 4096 refcnt

    const unsigned int EVENTHANDLE_POOL_SHIFT              = EVENTHANDLE_ID_BITS + EVENTHANDLE_INSTANCE_BITS + EVENTHANDLE_REFCNT_BITS;
    const unsigned int EVENTHANDLE_ID_SHIFT                = EVENTHANDLE_INSTANCE_BITS + EVENTHANDLE_REFCNT_BITS;
    const unsigned int EVENTHANDLE_INSTANCE_SHIFT          = EVENTHANDLE_REFCNT_BITS;
    const unsigned int EVENTHANDLE_REFCNT_SHIFT            = 0;
    const unsigned int EVENTHANDLE_POOL_MASK               = (unsigned int)0xffffffff >> (32 - EVENTHANDLE_POOL_BITS);
    const unsigned int EVENTHANDLE_ID_MASK                 = (unsigned int)0xffffffff >> (32 - EVENTHANDLE_ID_BITS);
    const unsigned int EVENTHANDLE_INSTANCE_MASK           = (unsigned int)0xffffffff >> (32 - EVENTHANDLE_INSTANCE_BITS);
    const unsigned int EVENTHANDLE_REFCNT_MASK             = (unsigned int)0xffffffff >> (32 - EVENTHANDLE_REFCNT_BITS);

    const unsigned int EVENTHANDLE_POOL_PROJECT_SHIFT      = EVENTHANDLE_POOL_INSTANCE_BITS + EVENTHANDLE_POOL_REFCNT_BITS;
    const unsigned int EVENTHANDLE_POOL_INSTANCE_SHIFT     = EVENTHANDLE_POOL_REFCNT_BITS;
    const unsigned int EVENTHANDLE_POOL_REFCNT_SHIFT       = 0;
    const unsigned int EVENTHANDLE_POOL_PROJECT_MASK       = (unsigned int)0xffffffff >> (32 - EVENTHANDLE_POOL_PROJECT_BITS);
    const unsigned int EVENTHANDLE_POOL_INSTANCE_MASK      = (unsigned int)0xffffffff >> (32 - EVENTHANDLE_POOL_INSTANCE_BITS);
    const unsigned int EVENTHANDLE_POOL_REFCNT_MASK        = (unsigned int)0xffffffff >> (32 - EVENTHANDLE_POOL_REFCNT_BITS);


    /*
        EventParameter handle :

        EEEEEEEE EEEEEIII IIIIPPPP RRRRRRRR

        E = event id
        I = event instance
        P = parameter index
        R = reference count
    */

    const unsigned int PARAMETERHANDLE_ID_BITS             = 13;    // 8192 events
    const unsigned int PARAMETERHANDLE_INSTANCE_BITS       = 7;     // 128  instances
    const unsigned int PARAMETERHANDLE_INDEX_BITS          = 4;     // 16   parameters
    const unsigned int PARAMETERHANDLE_REFCNT_BITS         = 8;     // 128  refcnt

    const unsigned int PARAMETERHANDLE_ID_SHIFT            = PARAMETERHANDLE_INSTANCE_BITS + PARAMETERHANDLE_INDEX_BITS + PARAMETERHANDLE_REFCNT_BITS;
    const unsigned int PARAMETERHANDLE_INSTANCE_SHIFT      = PARAMETERHANDLE_INDEX_BITS + PARAMETERHANDLE_REFCNT_BITS;
    const unsigned int PARAMETERHANDLE_INDEX_SHIFT         = PARAMETERHANDLE_REFCNT_BITS;
    const unsigned int PARAMETERHANDLE_REFCNT_SHIFT        = 0;
    const unsigned int PARAMETERHANDLE_ID_MASK             = (unsigned int)0xffffffff >> (32 - PARAMETERHANDLE_ID_BITS);
    const unsigned int PARAMETERHANDLE_INSTANCE_MASK       = (unsigned int)0xffffffff >> (32 - PARAMETERHANDLE_INSTANCE_BITS);
    const unsigned int PARAMETERHANDLE_INDEX_MASK          = (unsigned int)0xffffffff >> (32 - PARAMETERHANDLE_INDEX_BITS);
    const unsigned int PARAMETERHANDLE_REFCNT_MASK         = (unsigned int)0xffffffff >> (32 - PARAMETERHANDLE_REFCNT_BITS);


    const unsigned int EVENTDATA_BASE     = 0x00000001;
    const unsigned int EVENTDATA_PARENT   = 0x00000002;
    const unsigned int EVENTDATA_INSTANCE = 0x00000004;
    const unsigned int EVENTDATA_3D       = 0x00000008;
    const unsigned int EVENTDATA_2D       = 0x00000010;
    const unsigned int EVENTDATA_ALL      = 0xFFFFFFFF;

    class EventData_Base
    {
        public :

        unsigned int       m_usereventhandle;
        LinkedListNode     m_category_node;
        EventGroupI       *m_eventgroupi;
        EventParameterI   *m_primary_parameteri;
        float              m_volume;
        float              m_uservolume;
        float              m_pitch;
        float              m_pitch_offset;
        int                m_priority;
        FMOD_MODE          m_mode;
        FMOD_REVERB_CHANNELPROPERTIES *m_reverbproperties;
        FMOD_UINT64P	   m_initialdspclock;
        FMOD_UINT64P	   m_lastdspclock;
        FMOD_UINT64P	   m_dspclockelapsed;
        FMOD_UINT64P       m_dspclockstart;
        unsigned int       m_flags;
        short int          m_exflags;
        unsigned int       m_soundbankloadedflags;  // Bit field showing which banks are loaded and which arent.
        FMOD_RESULT        m_asyncresult;
        EventCategoryI    *m_categoryi;
        FMOD_EVENT_CALLBACK m_eventcallback;
        void              *m_eventcallbackdata;
        void              *m_userdata;

        #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
        float              m_pitch_randomization;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
        float              m_volume_randomization;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
        int                m_stealpriority;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
        float              m_reverbdrylevel_db;
        float              m_reverbwetlevel_db;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
        float              m_timeoffset;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
        float              m_spawn_intensity;
        float              m_spawn_intensity_randomization;
        float              m_spawn_intensity_final; // After randomization
        #endif
        #ifdef FMOD_EVENT_SUPPORT_FADE
        short int          m_fadein;
        short int          m_fadeout;
        #endif
    };

    class EventData_Parent
    {
        public :

        int                m_numinstances;
        EventI           **m_instance;
        int                m_lastinstanceindex;
        unsigned int       m_systemid;
        unsigned int       m_projectid;
        FMOD_GUID         *m_guid;
        char              *m_name;
        int                m_numsoundbanks;         // The number of SoundBanks referenced by this Event
        SoundBank        **m_soundbank;             // Pointers to all the SoundBanks referenced by this Event
        char             **m_soundbankname;         // Pointers to all soundbank names - don't delete the names
        int               *m_numsoundbankrefs;      // Array of how many references this event makes to each SoundBank
        int              **m_bankentry_array;       // Array of ptrs to arrays of what soundbank entries are referenced
        unsigned int       m_soundbankloadingflags; // Bit field showing which banks are currently loading
        int                m_bankinfosize;
        int                m_waveformcount;
        char             **m_waveformarray;

        #ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        int                m_mempoolsize;
        #endif
    };

    class EventData_Instance
    {
        public :

        EventI            *m_original;
        LinkedListNode     m_updatetimeparameter_node;
        unsigned int       m_refcnt;
        unsigned int       m_last_update_time;
        ChannelGroup      *m_channelgroup;

        #ifdef FMOD_EVENT_SUPPORT_FADE
        short int          m_fadetime;
        #endif
        #ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        SimpleMemPool     *m_mempool;
        #endif
    };

    class EventData_3D
    {
        public :

        FMOD_VECTOR        m_pos;
        FMOD_VECTOR        m_vel;
        FMOD_VECTOR        m_orientation;
        float              m_mindistance;
        float              m_maxdistance;

        #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
        FMOD_VECTOR        m_pos0;
        FMOD_VECTOR        m_rndpos;
        unsigned int       m_rndpos_radius_min;
        unsigned int       m_rndpos_radius_max;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_CONES
        float              m_cone_inside_angle;
        float              m_cone_outside_angle;
        float              m_cone_outside_volume;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
        float              m_doppler_factor;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_OCCLUSION
        float              m_occlusion_direct;  // For set3DOcclusion()
        float              m_occlusion_reverb;  // For set3DOcclusion()
        #endif
        #ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
        float              m_speakerspread;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
        float              m_3dpanlevel;
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
        bool               m_auto_distance_filtering;
        float              m_distance_filter_center_freq;
        #endif
    };

    class EventData_2D
    {
        public :

        float              m_speakerlevels[FMOD_SPEAKER_MAX];
    };

    class EventI : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        friend class EventSystemI;

        private :

        EventData_Base      m_data_base;
        EventData_Parent   *m_data_parent;
        EventData_Instance *m_data_instance;
        EventData_3D        m_data_3d;
        EventData_2D        m_data_2d;
        EventImpl          *m_impl;

        public :

        inline bool                isParent()                               { return m_data_parent   != 0; }
        inline bool                isInstance()                             { return m_data_instance != 0; }
        inline EventImpl          *get_impl()                               { return m_impl; }

        inline int                 get_numinstances() const                 { return m_data_parent->m_numinstances; }
        inline void                set_numinstances(int p)                  { m_data_parent->m_numinstances = p; }
        inline EventI            **get_instancearray() const                { return m_data_parent->m_instance; }
        inline void                set_instancearray(EventI **p)            { m_data_parent->m_instance = p; }
        inline EventI             *get_original()                           { return m_data_instance ? m_data_instance->m_original : 0; }
        inline void                set_original(EventI *p)                  { m_data_instance->m_original = p; }
        inline int                 get_lastinstanceindex() const            { return m_data_parent->m_lastinstanceindex; }
        inline void                set_lastinstanceindex(int p)             { m_data_parent->m_lastinstanceindex = p; }
        inline unsigned int        get_usereventhandle() const              { return m_data_base.m_usereventhandle; }
        inline void                set_usereventhandle(unsigned int p)      { m_data_base.m_usereventhandle = p; }
        inline LinkedListNode     *get_updatetimeparameter_node()           { return &m_data_instance->m_updatetimeparameter_node; }
        inline LinkedListNode     *get_category_node()                      { return &m_data_base.m_category_node; }
        inline EventGroupI        *get_eventgroupi() const                  { return m_data_base.m_eventgroupi; }
        inline void                set_eventgroupi(EventGroupI *p)          { m_data_base.m_eventgroupi = p; }
        inline unsigned int        get_systemid()                           { return get_original() ? get_original()->m_data_parent->m_systemid : m_data_parent ? m_data_parent->m_systemid : 0; }
        inline void                set_systemid(unsigned int p)             { m_data_parent->m_systemid = p; }
        inline unsigned int        get_projectid()                          { return get_original() ? get_original()->m_data_parent->m_projectid : m_data_parent->m_projectid; }
        inline void                set_projectid(unsigned int p)            { m_data_parent->m_projectid = p; }
        inline FMOD_GUID          *get_guid() const                         { return m_data_parent->m_guid; }
        inline unsigned int        get_refcnt() const                       { return m_data_instance ? m_data_instance->m_refcnt : 0; }
        inline void                set_refcnt(unsigned int p)               { m_data_instance->m_refcnt = p; }
        inline char               *get_name()                               { return get_original() ? get_original()->m_data_parent->m_name : m_data_parent ? m_data_parent->m_name : 0;}
        inline void                set_name(char *p)                        { m_data_parent->m_name = p; }
        inline EventParameterI    *get_primary_parameteri() const           { return m_data_base.m_primary_parameteri; }
        inline void                set_primary_parameteri(EventParameterI *p) { m_data_base.m_primary_parameteri = p; }
        inline float               get_volume() const                       { return m_data_base.m_volume; }
        inline void                set_volume(float p)                      { m_data_base.m_volume = p; }
        inline float               get_uservolume() const                   { return m_data_base.m_uservolume; }
        inline void                set_uservolume(float p)                  { m_data_base.m_uservolume = p; }
        inline float               get_pitch() const                        { return m_data_base.m_pitch; }
        inline void                set_pitch(float p)                       { m_data_base.m_pitch = p; }
        inline float               get_pitch_offset() const                 { return m_data_base.m_pitch_offset; }
        inline void                set_pitch_offset(float p)                { m_data_base.m_pitch_offset = p; }
        inline int                 get_priority() const                     { return m_data_base.m_priority; }
        inline void                set_priority(int p)                      { m_data_base.m_priority = p; }
        inline FMOD_VECTOR        *get_pos()                                { return &m_data_3d.m_pos; }
        inline FMOD_VECTOR        *get_vel()                                { return &m_data_3d.m_vel; }
        inline FMOD_VECTOR        *get_orientation()                        { return &m_data_3d.m_orientation; }
        inline FMOD_MODE           get_mode() const                         { return m_data_base.m_mode; }
        inline void                set_mode(FMOD_MODE p)                    { m_data_base.m_mode = p; }
        inline float               get_mindistance() const                  { return m_data_3d.m_mindistance; }
        inline void                set_mindistance(float p)                 { m_data_3d.m_mindistance = p; }
        inline float               get_maxdistance() const                  { return m_data_3d.m_maxdistance; }
        inline void                set_maxdistance(float p)                 { m_data_3d.m_maxdistance = p; }
        inline float              *get_speakerlevels()                      { return m_data_2d.m_speakerlevels; }
        inline FMOD_REVERB_CHANNELPROPERTIES *get_reverbproperties() const  { return m_data_base.m_reverbproperties; }
        inline void                set_reverbproperties(FMOD_REVERB_CHANNELPROPERTIES *p) { m_data_base.m_reverbproperties = p; }
        inline FMOD_UINT64P	       get_initialdspclock() const              { return m_data_base.m_initialdspclock; }
        inline void                set_initialdspclock(FMOD_UINT64P	p)      { m_data_base.m_initialdspclock = p; }
        inline FMOD_UINT64P	       get_lastdspclock() const                 { return m_data_base.m_lastdspclock; }
        inline void                set_lastdspclock(FMOD_UINT64P p)         { m_data_base.m_lastdspclock = p; }
        inline FMOD_UINT64P	       get_dspclockelapsed() const              { return m_data_base.m_dspclockelapsed; }
        inline void                set_dspclockelapsed(FMOD_UINT64P p)      { m_data_base.m_dspclockelapsed = p; }
        inline unsigned int        get_flags() const                        { return m_data_base.m_flags; }
        inline void                set_flags(unsigned int p)                { m_data_base.m_flags = p; }
        inline unsigned int        get_last_update_time() const             { return m_data_instance->m_last_update_time; }
        inline void                set_last_update_time(unsigned int p)     { m_data_instance->m_last_update_time = p; }
        inline short int           get_exflags() const                      { return m_data_base.m_exflags; }
        inline void                set_exflags(short int p)                 { m_data_base.m_exflags = p; }
        inline FMOD_RESULT         get_asyncresult() const                  { return m_data_base.m_asyncresult; }
        inline void                set_asyncresult(FMOD_RESULT p)           { m_data_base.m_asyncresult = p; }
        inline EventCategoryI     *get_categoryi() const                    { return m_data_base.m_categoryi; }
        inline void                set_categoryi(EventCategoryI *p)         { m_data_base.m_categoryi = p; }
        inline FMOD_EVENT_CALLBACK get_eventcallback() const                { return m_data_base.m_eventcallback; }
        inline void                set_eventcallback(FMOD_EVENT_CALLBACK p) { m_data_base.m_eventcallback = p; }
        inline void               *get_eventcallbackdata() const            { return m_data_base.m_eventcallbackdata; }
        inline void                set_eventcallbackdata(void *p)           { m_data_base.m_eventcallbackdata = p; }
        inline ChannelGroup       *get_channelgroup() const                 { return m_data_instance ? m_data_instance->m_channelgroup : 0; }
        inline void                set_channelgroup(ChannelGroup *p)        { m_data_instance->m_channelgroup = p; }
        inline int                 get_numsoundbanks() const                { return m_data_parent->m_numsoundbanks; }
        inline void                set_numsoundbanks(int p)                 { m_data_parent->m_numsoundbanks = p; }
        inline unsigned int        get_soundbankloadedflags() const         { return m_data_base.m_soundbankloadedflags; }
        inline void                set_soundbankloadedflags(unsigned int p) { m_data_base.m_soundbankloadedflags = p; }
        inline SoundBank         **get_soundbank() const                    { return m_data_parent->m_soundbank; }
        inline void                set_soundbank(SoundBank **p)             { m_data_parent->m_soundbank = p; }
        inline char              **get_soundbankname() const                { return m_data_parent->m_soundbankname; }
        inline void                set_soundbankname(char **p)              { m_data_parent->m_soundbankname = p; }
        inline int                *get_numsoundbankrefs() const             { return m_data_parent->m_numsoundbankrefs; }
        inline void                set_numsoundbankrefs(int *p)             { m_data_parent->m_numsoundbankrefs = p; }
        inline int               **get_bankentry_array() const              { return m_data_parent->m_bankentry_array; }
        inline void                set_bankentry_array(int **p)             { m_data_parent->m_bankentry_array = p; }
        inline unsigned int        get_soundbankloadingflags() const        { return m_data_parent->m_soundbankloadingflags; }
        inline void                set_soundbankloadingflags(unsigned int p){ m_data_parent->m_soundbankloadingflags = p; }
        inline int                 get_bankinfosize() const                 { return m_data_parent->m_bankinfosize; }
        inline void                set_bankinfosize(int p)                  { m_data_parent->m_bankinfosize = p; }
        inline int                 get_waveformcount() const                { return m_data_parent->m_waveformcount; }
        inline void                set_waveformcount(int p)                 { m_data_parent->m_waveformcount = p; }
        inline char              **get_waveformarray() const                { return m_data_parent->m_waveformarray; }
        inline void                set_waveformarray(char **p)              { m_data_parent->m_waveformarray = p; }
        inline void               *get_userdata() const                     { return m_data_base.m_userdata; }
        inline void                set_userdata(void *p)                    { m_data_base.m_userdata = p; }

        #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
        inline float               get_pitch_randomization() const          { return m_data_base.m_pitch_randomization; }
        inline void                set_pitch_randomization(float p)         { m_data_base.m_pitch_randomization = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
        inline float               get_volume_randomization() const         { return m_data_base.m_volume_randomization; }
        inline void                set_volume_randomization(float p)        { m_data_base.m_volume_randomization = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
        inline int                 get_stealpriority() const                { return m_data_base.m_stealpriority; }
        inline void                set_stealpriority(int p)                 { m_data_base.m_stealpriority = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
        inline FMOD_VECTOR        *get_pos0()                               { return &m_data_3d.m_pos0; }
        inline FMOD_VECTOR        *get_rndpos()                             { return &m_data_3d.m_rndpos; }
        inline unsigned int        get_rndpos_radius_min() const            { return m_data_3d.m_rndpos_radius_min; }
        inline void                set_rndpos_radius_min(unsigned int p)    { m_data_3d.m_rndpos_radius_min = p; }
        inline unsigned int        get_rndpos_radius_max() const            { return m_data_3d.m_rndpos_radius_max; }
        inline void                set_rndpos_radius_max(unsigned int p)    { m_data_3d.m_rndpos_radius_max = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_CONES
        inline float               get_cone_inside_angle() const            { return m_data_3d.m_cone_inside_angle; }
        inline void                set_cone_inside_angle(float p)           { m_data_3d.m_cone_inside_angle = p; }
        inline float               get_cone_outside_angle() const           { return m_data_3d.m_cone_outside_angle; }
        inline void                set_cone_outside_angle(float p)          { m_data_3d.m_cone_outside_angle = p; }
        inline float               get_cone_outside_volume() const          { return m_data_3d.m_cone_outside_volume; }
        inline void                set_cone_outside_volume(float p)         { m_data_3d.m_cone_outside_volume = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
        inline float               get_doppler_factor() const               { return m_data_3d.m_doppler_factor; }
        inline void                set_doppler_factor(float p)              { m_data_3d.m_doppler_factor = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
        inline float               get_reverbdrylevel_db() const            { return m_data_base.m_reverbdrylevel_db; }
        inline void                set_reverbdrylevel_db(float p)           { m_data_base.m_reverbdrylevel_db = p; }
        inline float               get_reverbwetlevel_db() const            { return m_data_base.m_reverbwetlevel_db; }
        inline void                set_reverbwetlevel_db(float p)           { m_data_base.m_reverbwetlevel_db = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_OCCLUSION
        inline float               get_occlusion_direct() const             { return m_data_3d.m_occlusion_direct; }
        inline void                set_occlusion_direct(float p)            { m_data_3d.m_occlusion_direct = p; }
        inline float               get_occlusion_reverb() const             { return m_data_3d.m_occlusion_reverb; }
        inline void                set_occlusion_reverb(float p)            { m_data_3d.m_occlusion_reverb = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
        inline float               get_speakerspread() const                { return m_data_3d.m_speakerspread; }
        inline void                set_speakerspread(float p)               { m_data_3d.m_speakerspread = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
        inline float               get_3dpanlevel() const                   { return m_data_3d.m_3dpanlevel; }
        inline void                set_3dpanlevel(float p)                  { m_data_3d.m_3dpanlevel = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
        inline bool                get_auto_distance_filtering() const    { return m_data_3d.m_auto_distance_filtering; }
        inline void                set_auto_distance_filtering(bool p)    { m_data_3d.m_auto_distance_filtering = p; }
        inline float               get_distance_filter_center_freq() const  { return m_data_3d.m_distance_filter_center_freq; }
        inline void                set_distance_filter_center_freq(float p) { m_data_3d.m_distance_filter_center_freq = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
        inline float               get_timeoffset() const                   { return m_data_base.m_timeoffset; }
        inline void                set_timeoffset(float p)                  { m_data_base.m_timeoffset = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
        inline float               get_spawn_intensity() const              { return m_data_base.m_spawn_intensity; }
        inline void                set_spawn_intensity(float p)             { m_data_base.m_spawn_intensity = p; }
        inline float               get_spawn_intensity_randomization() const { return m_data_base.m_spawn_intensity_randomization; }
        inline void                set_spawn_intensity_randomization(float p) { m_data_base.m_spawn_intensity_randomization = p; }
        inline float               get_spawn_intensity_final() const        { return m_data_base.m_spawn_intensity_final; }
        inline void                set_spawn_intensity_final(float p)       { m_data_base.m_spawn_intensity_final = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_FADE
        inline short int           get_fadein() const                       { return m_data_base.m_fadein; }
        inline void                set_fadein(short int p)                  { m_data_base.m_fadein = p; }
        inline short int           get_fadeout() const                      { return m_data_base.m_fadeout; }
        inline void                set_fadeout(short int p)                 { m_data_base.m_fadeout = p; }
        inline short int           get_fadetime() const                     { return m_data_instance ? m_data_instance->m_fadetime : 0; }
        inline void                set_fadetime(short int p)                { if (m_data_instance) m_data_instance->m_fadetime = p; }
        #endif
        #ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        inline int                 get_mempoolsize()                        { return get_original() ? get_original()->m_data_parent->m_mempoolsize : m_data_parent->m_mempoolsize; }
        inline void                set_mempoolsize(int p)                   { m_data_parent->m_mempoolsize = p; }
        inline SimpleMemPool      *get_mempool() const                      { return m_data_instance ? m_data_instance->m_mempool : 0; }
        inline void                set_mempool(SimpleMemPool *p)            { if (m_data_instance) m_data_instance->m_mempool = p; }
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
        inline FMOD_UINT64P        get_dspclockstart() const                { return m_data_base.m_dspclockstart; }
        inline void                set_dspclockstart(FMOD_UINT64P p)        { m_data_base.m_dspclockstart = p; }
        #endif

        static FMOD_RESULT F_CALLBACK channelCallback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type, void *commanddata1, void *commanddata2);
        static FMOD_RESULT validate(Event *event, EventI **eventi);
        static FMOD_RESULT getDSPClockMs(FMOD_UINT64P* clockMs);

        EventI();

        FMOD_RESULT        init();
        FMOD_RESULT        init(EventI *that);
        FMOD_RESULT        loggedRelease(EventMemPool* pool, bool waituntilready = true, bool freethis = true);
        FMOD_RESULT        release(EventMemPool* pool, bool waituntilready = true, bool freethis = true);
        FMOD_RESULT        setupInstance();
        FMOD_RESULT        releaseInstance(EventI *instance);
        FMOD_RESULT        userRelease(bool freeeventdata, bool waituntilready = true);
        int                getNumInstancesInUse();
        FMOD_RESULT        setNumInstances(int numinstances);
        FMOD_RESULT        connectChannelGroup();
        FMOD_RESULT        updateElapsedTime();
        FMOD_RESULT        updateFade(int elapsed_time);
        FMOD_RESULT        playSound(EventSound *sound, int elapsed_time, bool *dontplay = 0);
        FMOD_RESULT        createStreams(FMOD_EVENT_MODE mode);
        FMOD_RESULT        releaseStreams(bool waituntilready);
        FMOD_RESULT        updateTimeParameters(unsigned int elapsed);
        FMOD_RESULT        stopInternal(bool immediate, bool stopcallback = true);
        FMOD_RESULT        getInstancesActive(int *instancesactive);
        float              getFadeVolume();
		FMOD_RESULT        estimateAudibility(float *volume); /* for EVENT_INFOONLY events */
        int                rolloffCurve() const;
        void               setRolloffCurve( int );
        float              scaledRolloffDistance( float ) const;
        float              distanceAttenuation( float ) const;
        FMOD_RESULT        estimate3DVolume(float *volume);
		void               calculatePositionRandomization();
		float              getPitchRandomDelta();
		FMOD_RESULT        getPitchRandomization(float *value, FMOD_EVENT_PITCHUNITS units);
		float              getRandomSpawnIntensity();
        FMOD_RESULT        createDSPNetwork();
        FMOD_RESULT        releaseDSPNetwork();
        FMOD_RESULT        copyProperties(EventI *dstevent);
        int                getBankIndex(const SoundBank *bank);
        bool               allBanksLoaded();
        bool               anyBanksLoaded();
        bool               getBankLoaded(int soundbank);
        void               setBankLoaded(int soundbank, bool loaded);
        bool               anyBanksLoading();
        bool               getBankLoading(int soundbank);
        void               setBankLoading(int soundbank, bool loading);
        bool               isSampleAccurate() const;
        void               setSampleAccurate(bool accurate);
        bool               useInstancePool();
        bool               isReallyPaused() const;
        void               incRefcnt(bool pooled);
        FMOD_RESULT        hasRelativeVelocity(bool *has_vel);
        FMOD_RESULT        callEventCallback(FMOD_EVENT_CALLBACKTYPE type, void *param1, void *param2);
        FMOD_RESULT        getProject(EventProjectI **project);

        FMOD_RESULT        update              ();
        FMOD_RESULT        buildSoundBankList  ()                      { return m_impl->buildSoundBankList(); }
        FMOD_RESULT        updateEnvelopes     (void *param)           { return m_impl->updateEnvelopes(param); }
        FMOD_RESULT        getLengthMs         (int *length)           { return m_impl->getLengthMs(length); }
        FMOD_RESULT        getPositionMs       (unsigned int *position){ return m_impl->getPositionMs(position); }
        FMOD_RESULT        getChannelsPlaying  (int *channelsplaying)  { return m_impl->getChannelsPlaying(channelsplaying); }
		FMOD_RESULT        getAudibility       (float *volume)         { return m_impl->getAudibility(volume); }

        FMOD_RESULT        setVolumeInternal(float volume, bool allinstances);
        FMOD_RESULT        setPitchInternal(float pitch, bool allinstances, FMOD_EVENT_PITCHUNITS units = FMOD_EVENT_PITCHUNITS_RAW);
        FMOD_RESULT        setPriorityInternal(int priority, bool allinstances);
        FMOD_RESULT        setFlagsInternal(unsigned int value, unsigned int exvalue, bool allinstances);
        FMOD_RESULT        setModeInternal(FMOD_MODE mode, bool allinstances);
        FMOD_RESULT        setMinMaxDistanceInternal(float min, float max, bool allinstances);
        FMOD_RESULT        setSpeakerMixInternal(float frontleft, float frontright, float center, float lfe, float backleft, float backright, float sideleft, float sideright, bool allinstances);
        FMOD_RESULT        setWiiControllerSpeakerInternal(int controller, bool allinstances);

        FMOD_RESULT        accept( EventDataVisitor* visitor ) { return visitor->visitEventI( this ); }

        #ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
        FMOD_RESULT        setVolumeRandomizationInternal(float value, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
        FMOD_RESULT        setPitchRandomizationInternal(float value, bool allinstances, FMOD_EVENT_PITCHUNITS units = FMOD_EVENT_PITCHUNITS_RAW);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
        FMOD_RESULT        setSpawnIntensityInternal(float spawn_intensity, bool allinstances);
        FMOD_RESULT        setSpawnIntensityRandomizationInternal(float spawn_intensity_randomization, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
        FMOD_RESULT        setStealPriorityInternal(int stealpriority, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
		FMOD_RESULT        set3DPosRandomizationMinInternal(unsigned int radius, bool allinstances);
		FMOD_RESULT        set3DPosRandomizationMaxInternal(unsigned int radius, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_CONES
        FMOD_RESULT        set3DConeSettingsInternal(float i_angle, float o_angle, float o_volume, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
        FMOD_RESULT        set3DDopplerScaleInternal(float value, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
        FMOD_RESULT        setAutoDistanceFilteringInternal(int value, bool allinstances);
        FMOD_RESULT        setDistanceFilterCenterFrequencyInternal(float value, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
        FMOD_RESULT        setReverbWetLevelDBInternal(float db, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
        FMOD_RESULT        setReverbDryLevelDBInternal(float db, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
        FMOD_RESULT        setSpeakerSpread(float angle);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
        FMOD_RESULT        setSpeakerSpreadInternal(float angle, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
        FMOD_RESULT        set3DPanLevel(float level);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
        FMOD_RESULT        set3DPanLevelInternal(float level, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_FADE
        FMOD_RESULT        setFadeInOutInternal(short int fadein, short int fadeout, bool allinstances);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_OCCLUSION
        FMOD_RESULT        set3DOcclusionInternal(float directocclusion, float reverbocclusion, bool forceupdate);
        #endif
        #ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
        FMOD_RESULT        setTimeOffsetInternal(float timeoffset, bool allinstances);
        #endif

        virtual FMOD_RESULT F_API start();
        virtual FMOD_RESULT F_API stop(bool immediate = false);
        virtual FMOD_RESULT F_API getInfo(int *index, char **name, FMOD_EVENT_INFO *info);
        virtual FMOD_RESULT F_API getParameter(const char *name, EventParameter **parameter);
        virtual FMOD_RESULT F_API getParameterByIndex(int index, EventParameter **parameter);
        virtual FMOD_RESULT F_API getNumParameters(int *numparameters);
        virtual FMOD_RESULT F_API getProperty(const char *propertyname, void *value, bool this_instance);
        virtual FMOD_RESULT F_API getPropertyByIndex(int propertyindex, void *value, bool this_instance);
        virtual FMOD_RESULT F_API setProperty(const char *propertyname, void *value, bool this_instance);
        virtual FMOD_RESULT F_API setPropertyByIndex(int propertyindex, void *value, bool this_instance);
        virtual FMOD_RESULT F_API getNumProperties(int *numproperties);
        virtual FMOD_RESULT F_API getPropertyInfo(int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type);
        virtual FMOD_RESULT F_API getCategory(EventCategory **category);

        virtual FMOD_RESULT F_API setVolume(float volume);
        virtual FMOD_RESULT F_API getVolume(float *volume);
        virtual FMOD_RESULT F_API setVolumeRandomization(float volumerandomization);
        virtual FMOD_RESULT F_API getVolumeRandomization(float *volumerandomization);
        virtual FMOD_RESULT F_API setPitch(float pitch, FMOD_EVENT_PITCHUNITS units);
        virtual FMOD_RESULT F_API getPitch(float *pitch, FMOD_EVENT_PITCHUNITS units);
        virtual FMOD_RESULT F_API setPitchRandomization(float pitchrandomization);
        virtual FMOD_RESULT F_API getPitchRandomization(float *pitchrandomization);
        virtual FMOD_RESULT F_API setPaused(bool paused);
        virtual FMOD_RESULT F_API getPaused(bool *paused);
        virtual FMOD_RESULT F_API setMute(bool paused);
        virtual FMOD_RESULT F_API getMute(bool *paused);
        virtual FMOD_RESULT F_API set3DAttributes(const FMOD_VECTOR *position, const FMOD_VECTOR *velocity, const FMOD_VECTOR *orientation);
        virtual FMOD_RESULT F_API get3DAttributes(FMOD_VECTOR *position, FMOD_VECTOR *velocity, FMOD_VECTOR *orientation);
        virtual FMOD_RESULT F_API set3DOcclusion(float directocclusion, float reverbocclusion);
        virtual FMOD_RESULT F_API get3DOcclusion(float *directocclusion, float *reverbocclusion);
        virtual FMOD_RESULT F_API setReverbProperties(const FMOD_REVERB_CHANNELPROPERTIES *prop);
        virtual FMOD_RESULT F_API getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES *prop);
        virtual FMOD_RESULT F_API getState(FMOD_EVENT_STATE *openstate);

        virtual FMOD_RESULT F_API setCallback(FMOD_EVENT_CALLBACK callback, void *userdata);
        virtual FMOD_RESULT F_API getParentGroup(EventGroup **group);
        virtual FMOD_RESULT F_API getChannelGroup(ChannelGroup **channelgroup);

        virtual FMOD_RESULT F_API setUserData(void *userdata);
        virtual FMOD_RESULT F_API getUserData(void **userdata);

        virtual FMOD_RESULT F_API getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);
    };

    int dBToReverbLevel(float db);

    extern void         FMOD_Bezier     (FMOD_POINT *dest, FMOD_POINT *point, float t);
    extern float        envelopePowerLaw(float b, float c, float d, float x);
    extern void         calculateSpeakerMix(float *r, float *theta, SurroundMode surround_mode, float *speakermix);
    extern void         calculateSpeakerMixXY(float lrpan, float fbpan, float lfe, SurroundMode surround_mode, float *speakermix);
    extern FMOD_RESULT  EventSystem_CreateInternal(EventSystem **eventsystem);
}


#endif
