/*
    fmod_eventi.cpp - Implementation of data-driven event classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2006.
*/

#ifndef _FMOD_AUTOCLEANUP_H
#include "fmod_autocleanup.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTCATEGORYI_H__
#include "fmod_eventcategoryi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef _FMOD_MUSICSYSTEMI_H
#include "fmod_musicsystemi.h"
#endif
#ifndef _FMOD_3D_H
#include "fmod_3d.h"
#endif
#ifndef _FMOD_SYSTEMI_H
#include "fmod_systemi.h"
#endif
#ifndef _FMOD_ASYNC_H
#include "fmod_async.h"
#endif
#ifndef __FMOD_EVENTSOUND_H__
#include "fmod_eventsound.h"
#endif
#ifndef _FMOD_DSP_FILTER_H
#include "fmod_dsp_filter.h"
#endif
#ifndef __FMOD_EVENTINSTANCEPOOL_H__
#include "fmod_eventinstancepool.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif

#if defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWS64) || defined(PLATFORM_WINDOWSPHONE)
    #ifndef __MINGW32__
    #include "crtdbg.h"
    #endif
    #include "float.h"
    #include <io.h>
    #include <direct.h>
    #include <malloc.h>
    #include <windows.h>
#elif defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE)
    #include <assert.h>
    #include <dirent.h>
    #include <stdlib.h>
    #include <string.h>
    #include <sys/stat.h>
    #define _alloca(x) alloca(x)
    #define _ASSERT(x) assert(x)
#elif defined(PLATFORM_LINUX)
    #include <assert.h>
    #include <dirent.h>
    #include <malloc.h>
    #include <stdlib.h>
    #include <string.h>
    #include <sys/stat.h>
    #define _alloca(x) alloca(x)
    #define _ASSERT(x) assert(x)
#elif defined(PLATFORM_BLACKBERRY)
    #include <assert.h>
    #include <dirent.h>
    #include <malloc.h>
    #include <stdlib.h>
    #include <string.h>
    #include <sys/stat.h>
    #define _ASSERT(x) assert(x)    
#elif defined(PLATFORM_XENON)
    #include "crtdbg.h"
    #include "float.h"
    #include <direct.h>
    #include <io.h>
    #include <malloc.h>
    #include <xtl.h>
#elif defined(PLATFORM_WII)
    #include <assert.h>
    #include <dolphin.h>
    #include <stdlib.h>
    #include "../../../wii/src/fmodwii.h"
    #define _ASSERT(x) assert(x)
    #define _alloca(x) alloca(x)
    #ifdef __MWERKS__
    #include <alloca.h>
    #else
    #include <malloc.h>
    #endif
#elif defined(PLATFORM_PS3)
    #include <stdlib.h>
    #include <assert.h>
    #include <alloca.h>
    #define _alloca(x) alloca(x)
    #define _ASSERT(x) assert(x)
#elif defined(PLATFORM_PSP)
    #include <assert.h>
    #include <malloc.h>
    #define _alloca(x) alloca(x)
    #define _ASSERT(x) assert(x)
#elif defined(PLATFORM_3DS) || defined(PLATFORM_NGP) || defined(PLATFORM_ANDROID)
    #include <assert.h>
#elif defined(PLATFORM_NATIVE_CLIENT)
    #include <assert.h>
    #include <alloca.h>
    #define _alloca(x) alloca(x)
    #define _ASSERT(x) assert(x)
#elif defined(PLATFORM_WIIU)
    #include "../../../wiiu/src/fmodwiiu.h"
#elif defined(PLATFORM_ORBIS)
#elif defined(PLATFORM_DURANGO)
#else
  #error Error - add headers for this platform.
#endif

namespace FMOD
{

#define FOR_ALL_INSTANCES(__x, __y)                                                                 \
    if (event->useInstancePool())                                                                   \
    {                                                                                               \
        EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;    \
        int                 numinstances  = pool->get_numinstances();                               \
        EventI            **instancearray = pool->get_instancearray();                              \
                                                                                                    \
        for (int i=0; i < numinstances; i++)                                                        \
        {                                                                                           \
            if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE)) \
            {                                                                                       \
                CHECK_RESULT(instancearray[i]->__x(__y, false));                                    \
            }                                                                                       \
        }                                                                                           \
    }                                                                                               \
    else                                                                                            \
    {                                                                                               \
        for (int i=0; i < event->get_numinstances(); i++)                                           \
        {                                                                                           \
            if (event->get_instancearray() && event->get_instancearray()[i])                        \
            {                                                                                       \
                CHECK_RESULT(event->get_instancearray()[i]->__x(__y, false));                       \
            }                                                                                       \
        }                                                                                           \
    }


/*===================================================================*/

/*
    Surround pan functions
*/

typedef struct
{
    int left;
    int right;
} SpeakerIndexPair;

const float kWHOLECIRCLE         = 6.283185307179586f;
const float kHALFCIRCLE          = 3.141592653589793f;

const int   k5_1_PAIR_COUNT      = 5;
const int   k7_1_PAIR_COUNT      = 7;
const int   k5_1_ACTIVE_COUNT    = 6;
const int   k7_1_ACTIVE_COUNT    = 8;

const float k7_1_SPEAKERANGLE_LB = -2.35619449019234f;  // -135'
const float k7_1_SPEAKERANGLE_LS = -1.57079632679489f;  // -90'
const float k7_1_SPEAKERANGLE_L  = -0.78539816339745f;  // -45'
const float k7_1_SPEAKERANGLE_C  = 0.0f;                // 0'
const float k7_1_SPEAKERANGLE_R  = 0.78539816339745f;   // +45'
const float k7_1_SPEAKERANGLE_RS = 1.57079632679489f;   // +90'
const float k7_1_SPEAKERANGLE_RB = 2.35619449019234f;   // +135'

const float k5_1_SPEAKERANGLE_LB = -2.35619449019234f;  // -135'
const float k5_1_SPEAKERANGLE_L  = -0.78539816339745f;  // -45'
const float k5_1_SPEAKERANGLE_C  = 0.0f;                // 0'
const float k5_1_SPEAKERANGLE_R  = 0.78539816339745f;   // +45'
const float k5_1_SPEAKERANGLE_RB = 2.35619449019234f;   // +135'

static const SpeakerIndexPair speaker_index_pair[kPAN_MODE_COUNT][FMOD_SPEAKER_MAX] = 
{
    {
        { FMOD_SPEAKER_BACK_RIGHT,   FMOD_SPEAKER_BACK_LEFT },
        { FMOD_SPEAKER_BACK_LEFT,    FMOD_SPEAKER_FRONT_LEFT },
        { FMOD_SPEAKER_FRONT_LEFT,   FMOD_SPEAKER_FRONT_CENTER },
        { FMOD_SPEAKER_FRONT_CENTER, FMOD_SPEAKER_FRONT_RIGHT },
        { FMOD_SPEAKER_FRONT_RIGHT,  FMOD_SPEAKER_BACK_RIGHT },
        { 0, 0 },
        { 0, 0 },
        { 0, 0 }
    },

    {
        { FMOD_SPEAKER_BACK_RIGHT,   FMOD_SPEAKER_BACK_LEFT },
        { FMOD_SPEAKER_BACK_LEFT,    FMOD_SPEAKER_SIDE_LEFT },
        { FMOD_SPEAKER_SIDE_LEFT,    FMOD_SPEAKER_FRONT_LEFT },
        { FMOD_SPEAKER_FRONT_LEFT,   FMOD_SPEAKER_FRONT_CENTER },
        { FMOD_SPEAKER_FRONT_CENTER, FMOD_SPEAKER_FRONT_RIGHT },
        { FMOD_SPEAKER_FRONT_RIGHT,  FMOD_SPEAKER_SIDE_RIGHT },
        { FMOD_SPEAKER_SIDE_RIGHT,   FMOD_SPEAKER_BACK_RIGHT },
        { 0, 0 }
    },
    
    {
        { FMOD_SPEAKER_BACK_RIGHT,   FMOD_SPEAKER_BACK_LEFT },
        { FMOD_SPEAKER_BACK_LEFT,    FMOD_SPEAKER_FRONT_LEFT },
        { FMOD_SPEAKER_FRONT_LEFT,   0 },
        { 0,                         FMOD_SPEAKER_FRONT_RIGHT },
        { FMOD_SPEAKER_FRONT_RIGHT,  FMOD_SPEAKER_BACK_RIGHT },
        { 0, 0 },
        { 0, 0 },
        { 0, 0 }
    },

    {
        { FMOD_SPEAKER_BACK_RIGHT,   FMOD_SPEAKER_BACK_LEFT },
        { FMOD_SPEAKER_BACK_LEFT,    FMOD_SPEAKER_SIDE_LEFT },
        { FMOD_SPEAKER_SIDE_LEFT,    FMOD_SPEAKER_FRONT_LEFT },
        { FMOD_SPEAKER_FRONT_LEFT,   0 },
        { 0,                         FMOD_SPEAKER_FRONT_RIGHT },
        { FMOD_SPEAKER_FRONT_RIGHT,  FMOD_SPEAKER_SIDE_RIGHT },
        { FMOD_SPEAKER_SIDE_RIGHT,   FMOD_SPEAKER_BACK_RIGHT },
        { 0, 0 }
    }    
};

static const float speaker_angles[kPAN_MODE_COUNT][FMOD_SPEAKER_MAX] =
{
    {
        k5_1_SPEAKERANGLE_L,
        k5_1_SPEAKERANGLE_R,
        k5_1_SPEAKERANGLE_C,
        0.0f,
        k5_1_SPEAKERANGLE_LB,
        k5_1_SPEAKERANGLE_RB,
        0.0f,
        0.0f
    },

    {
        k7_1_SPEAKERANGLE_L,
        k7_1_SPEAKERANGLE_R,
        k7_1_SPEAKERANGLE_C,
        0.0f,
        k7_1_SPEAKERANGLE_LB,
        k7_1_SPEAKERANGLE_RB,
        k7_1_SPEAKERANGLE_LS,
        k7_1_SPEAKERANGLE_RS
    },

    {
        k5_1_SPEAKERANGLE_L,
        k5_1_SPEAKERANGLE_R,
        0.0f,
        0.0f,
        k5_1_SPEAKERANGLE_LB,
        k5_1_SPEAKERANGLE_RB,
        0.0f,
        0.0f
    },

    {
        k7_1_SPEAKERANGLE_L,
        k7_1_SPEAKERANGLE_R,
        0.0f,
        0.0f,
        k7_1_SPEAKERANGLE_LB,
        k7_1_SPEAKERANGLE_RB,
        k7_1_SPEAKERANGLE_LS,
        k7_1_SPEAKERANGLE_RS
    }};

static const int speaker_pan_active[kPAN_MODE_COUNT][FMOD_SPEAKER_MAX] =
{
    { true, true, true, true, true, true, false, false },
    { true, true, true, true, true, true, true,  true  },
    { true, true, false, true, true, true, false, false },
    { true, true, false, true, true, true, true,  true  }
};

static const int speaker_pair_count[kPAN_MODE_COUNT]       = { k5_1_PAIR_COUNT,   k7_1_PAIR_COUNT,  k5_1_PAIR_COUNT,   k7_1_PAIR_COUNT };
static const int speaker_pan_active_count[kPAN_MODE_COUNT] = { k5_1_ACTIVE_COUNT, k7_1_ACTIVE_COUNT, k5_1_ACTIVE_COUNT, k7_1_ACTIVE_COUNT };


static int findPanPair(SurroundMode mode, float angle, int *index_l, int * index_r)
{
    const float            *angles    = speaker_angles[mode];
    const SpeakerIndexPair *pairs     = speaker_index_pair[mode];
    int                     paircount = speaker_pair_count[mode];

    for(int i=0; i<paircount; i++)
    {
        if(angle < angles[pairs[i].right] )
        {
            *index_l = pairs[i].left;
            *index_r = pairs[i].right;     
		    return (angle == angles[pairs[i].left]) ? 1 : 2;
        }
    }

    // Revert to the first on exception
    *index_l = pairs[0].left;
    *index_r = pairs[0].right;     
	return (angle == angles[pairs[0].left]) ? 1 : 2;
}


void calculateSpeakerMix(float *r, float *theta, SurroundMode surround_mode, float *speakermix)
{
    int ix_l, ix_r, focus_count, focussed[FMOD_SPEAKER_MAX];
    FMOD_memset(focussed, 0, FMOD_SPEAKER_MAX * sizeof(int));
    
    // Divergence [0..1] is a log10 warped version of the pan radius [0..1], 
    // with max sensitivity at r=0, min sensitivity at r=1
    // The greater the divergence, the more directional the source is
    // The smaller the divergence, the more the source surrounds the listener
	float div = FMOD_LOG10(((*r) * 9.0f) + 1.0);                // (less sensitive near r=0)
	//float div = FMOD_LOG10(((*r) * 99999.0f) + 1.0)/ 5.0f;    // (more sensitive near r=0)

    // Pan angle limit
    if (*theta < -kHALFCIRCLE)
    {
        *theta = -kHALFCIRCLE;
    }
    else if (*theta > kHALFCIRCLE)
    {
        *theta = kHALFCIRCLE;
    }

    // Average level of focus (default 1, or 0.5 if count is 2)
	float b  = 1.0f; 

	// Set proximal pair/speaker focus. Left always. Right sometimes
	if ((focus_count = findPanPair( surround_mode, *theta, &ix_l, &ix_r )) == 2)
    {
		focussed[ix_r] = 1;
        b = 0.5f;
    }
	focussed[ix_l] = 1;


    // Calculate angle between proximal pair
    float angle_l    = speaker_angles[surround_mode][ix_l];
    float angle_r    = speaker_angles[surround_mode][ix_r];
    float pair_angle = (angle_r >= angle_l) ? angle_r - angle_l : angle_r + kWHOLECIRCLE - angle_l;
    
    // Calculate offset from focus left
    float angle_offset = (*theta >= angle_l) ? *theta - angle_l : *theta + kWHOLECIRCLE - angle_l;
    
    // Calculate global dispersion of energy discluding proximal pair
    float norm_position = angle_offset / pair_angle;
	
    // Proximal pair levels (linear)
    speakermix[ix_l] = (float)(1.0-norm_position);
    speakermix[ix_r] = (float)(norm_position);

	// Increase total for extra speakers
	float t1 = (float)(1.0f + (b * (1.0 - div) * (speaker_pan_active_count[surround_mode] - focus_count)));

	// Scale for divergence and constant 'power'
	for(int i=0; i < FMOD_SPEAKER_MAX; i++)
	{
        if (i != FMOD_SPEAKER_LOW_FREQUENCY)
        {
		    if (focussed[i])
            {
			    speakermix[i] = FMOD_SQRT(((speakermix[i] - b) * div + b) / t1);
            }
		    else if ((div!=1.0f) && speaker_pan_active[surround_mode][i] )
            {
			    speakermix[i] = FMOD_SQRT(b * (1.0f - div) / t1);
            }
            else
                speakermix[i] = 0.0f;
        }
	}
}


void calculateSpeakerMixXY(float lrpan, float fbpan, float lfe, SurroundMode surround_mode, float *speakermix)
{
    float my_x  = fbpan;    // rotate
    float my_y  = -lrpan;   // rotate
    float r     = FMOD_SQRT((my_x * my_x) + (my_y * my_y));
    float theta = (float)-atan2(my_y, my_x);

    if (r > 1.0f)
    {
        r = 1.0f;
    }
    
    calculateSpeakerMix(&r, &theta, surround_mode, speakermix);
}


/*===================================================================*/


void FMOD_Bezier(FMOD_POINT *dest, FMOD_POINT *point, float t)
{
    FMOD_POINT ab, bc, cd, abbc, bccd;

    ab.x = point[0].x + (point[1].x - point[0].x) * t;
    ab.y = point[0].y + (point[1].y - point[0].y) * t;
    bc.x = point[1].x + (point[2].x - point[1].x) * t;
    bc.y = point[1].y + (point[2].y - point[1].y) * t;
    cd.x = point[2].x + (point[3].x - point[2].x) * t;
    cd.y = point[2].y + (point[3].y - point[2].y) * t;
    abbc.x = ab.x + (bc.x - ab.x) * t;
    abbc.y = ab.y + (bc.y - ab.y) * t;
    bccd.x = bc.x + (cd.x - bc.x) * t;
    bccd.y = bc.y + (cd.y - bc.y) * t;
    dest->x = abbc.x + (bccd.x - abbc.x) * t;
    dest->y = abbc.y + (bccd.y - abbc.y) * t;
}

float envelopePowerLaw(float b, float c, float d, float x)
{
    return FMOD_POW(b, c * x) + d;
}


/*
[API]
[
	[DESCRIPTION]
    Event callback that is called when one of the events listed in FMOD_EVENT_CALLBACKTYPE occurs.

	[PARAMETERS]
    'event'         Event handle in question.
    'type'          Type of callback being issued.  See FMOD_EVENT_CALLBACKTYPE for the different reasons FMOD will generate a callback for an event.
    'param1'        Parameter 1 for the event callback.  See FMOD_EVENT_CALLBACKTYPE for different uses of param1.
    'param2'        Parameter 2 for the event callback.  See FMOD_EVENT_CALLBACKTYPE for different uses of param2.
    'userdata'      User specified value set when calling Event::setCallback.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>C++ Users</u>. Cast <b>FMOD_EVENT *</b> to <b>FMOD::Event *</b> inside the callback and use as normal.<br>
    <br>
    To avoid needing to process all messages simply switch on the messages you are interested in.<br>
    <br>
    When the event callback is called 'param1' and 'param2' mean different things depending on the type of callback. See FMOD_EVENT_CALLBACKTYPE for details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_EVENT_CALLBACKTYPE
    FMOD_EVENT_PROPERTY
    Event::setCallback
]
*/
/*
FMOD_RESULT F_CALLBACK FMOD_EVENT_CALLBACK(FMOD_EVENT *event, FMOD_EVENT_CALLBACKTYPE type, void *param1, void *param2, void *userdata)
{
#if 0
	 // here purely for documentation purposes.
#endif
}
*/


/*
[API]
[
	[DESCRIPTION]
    EventQueue callback that is called when one of the things listed in FMOD_EVENTQUEUE_CALLBACKTYPE occurs.

	[PARAMETERS]
    'type'                Type of callback being issued.  See FMOD_EVENTQUEUE_CALLBACKTYPE for the different reasons FMOD will generate a callback for an EventQueue.
    'queue'               The EventQueue that this callback relates to.
    'entry'               The EventQueueEntry that this callback relates to.
    'callbackuserdata'    User specified value set when calling EventQueue::setCallback.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>C++ Users</u>. Cast <b>FMOD_EVENTQUEUE *</b> to <b>FMOD::EventQueue *</b> inside the callback and use as normal.<br>
    <u>C++ Users</u>. Cast <b>FMOD_EVENTQUEUEENTRY *</b> to <b>FMOD::EventQueueEntry *</b> inside the callback and use as normal.<br>
    <br>
    To avoid needing to process all messages simply switch on the messages you are interested in.<br>
    <br>
    See FMOD_EVENTQUEUE_CALLBACKTYPE for details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_EVENTQUEUE_CALLBACKTYPE
    EventQueue::setCallback
]
*/
/*
FMOD_RESULT F_CALLBACK FMOD_EVENTQUEUE_CALLBACK(FMOD_EVENTQUEUE_CALLBACKTYPE type, FMOD_EVENTQUEUE *queue, FMOD_EVENTQUEUEENTRY *entry, void *callbackuserdata)
{
#if 0
	 // here purely for documentation purposes.
#endif
}
*/


/*
[API]
[
	[DESCRIPTION]
    Music callback that is called when one of the events listed in FMOD_MUSIC_CALLBACKTYPE occurs.

	[PARAMETERS]
    'type'          Type of callback being issued.  see FMOD_MUSIC_CALLBACKTYPE for the different reasons FMOD will generate a callback for the music system.
    'param1'        Parameter 1 for the event callback.  See remarks for different uses of param1.
    'param2'        Parameter 2 for the event callback.  See remarks for different uses of param2.
    'userdata'      User specified value set when calling MusicSystem::setCallback.
 
	[RETURN_VALUE]

	[REMARKS]
    To avoid needing to process all messages simply use a switch statement to select the messages you are interested in.<br />
    <br />
    'param1' and 'param2' mean different things depending on the type of callback.<br />
    The contents of param1 and param2 are listed below.<br>
    The parameters are void *, but should be cast to the listed C type to get the correct value.<br />
    <ul>
    <li> FMOD_MUSIC_CALLBACKTYPE_CHANNEL_CREATED <br/>
        <b>param1:</b> (FMOD_MUSIC_SEGMENT_INFO*) info about the segment that is being played.<br/>
        <b>param2:</b> (FMOD::Channel*) the channel that was created.<br/>
        This callback is fired when a segment is scheduled to play, just after
        the channel is created for the segment.
    </li>
    <li> FMOD_MUSIC_CALLBACKTYPE_CHANNEL_DESTROYED <br/>
        <b>param1:</b> (FMOD_MUSIC_SEGMENT_INFO*) info about the segment that was being played.<br/>
        <b>param2:</b> (FMOD::Channel*) the channel that was destroyed.<br/>
        This callback is fired when a segment channel is being destroyed, after
        the segment has finished playing.
    </li>
    <li> FMOD_MUSIC_CALLBACKTYPE_SEGMENT_START <br/>
        <b>param1:</b> (unsigned int) ID of segment being started.<br/>
        <b>param2:</b> Unused.<br/>
    </li>
    <li> FMOD_MUSIC_CALLBACKTYPE_SEGMENT_END <br/>
        <b>param1:</b> (unsigned int) ID of segment being stopped.<br/>
        <b>param2:</b> Unused.<br/>
    </li>
    <li> FMOD_MUSIC_CALLBACKTYPE_SAMPLE_CREATE <br/>
        <b>param1:</b> (FMOD_MUSIC_SAMPLE_INFO*) Info about sample being created.<br/>
        <b>param2 [out]:</b> (FMOD::Sound**) pointer to a valid low level FMOD Sound handle.
        The sound must be created with FMOD_SOFTWARE set. It is also recommended to
        set FMOD_2D | FMOD_NONBLOCKING | FMOD_CREATESTREAM.<br/>
    </li>
    <li> FMOD_MUSIC_CALLBACKTYPE_SAMPLE_RELEASE <br/>
        <b>param1:</b> (FMOD_MUSIC_SAMPLE_INFO*) Info about sample being released.<br/>
        <b>param2:</b> (FMOD::Sound*) the low level FMOD Sound handle that was previously returned by FMOD_MUSIC_CALLBACKTYPE_SAMPLE_CREATE.<br/>
    </li>
    <li> FMOD_MUSIC_CALLBACKTYPE_RESET <br/>
        <b>param1:</b> Unused.<br/>
        <b>param2:</b> Unused.<br/>
    </li>
    <li> FMOD_MUSIC_CALLBACKTYPE_BEAT <br/>
        <b>param1:</b> (int) bar number (starting at 1).<br/>
        <b>param2:</b> (int) beat number (starting at 1).<br/>
    </li>
    </ul>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_MUSIC_CALLBACKTYPE
    FMOD_MUSIC_SAMPLE_INFO
    FMOD_MUSIC_SEGMENT_INFO
    MusicSystem::setCallback
]
*/
/*
FMOD_RESULT F_CALLBACK FMOD_MUSIC_CALLBACK(FMOD_MUSIC_CALLBACKTYPE type, void *param1, void *param2, void *userdata)
{
#if 0
	 // here purely for documentation purposes.
#endif
}
*/


EventI::EventI()
{
//AJS    m_data_base     = 0;
    m_data_parent   = 0;
    m_data_instance = 0;
//AJS    m_data_3d       = 0;
//AJS    m_data_2d       = 0;
}


FMOD_RESULT EventI::init()
{
    /*
        Be smart about what we set here so we can avoid putting null checks in accessor functions just to
        handle this case
    */
    if (m_data_parent)
    {
        set_numinstances(0);
        set_instancearray(0);
        set_lastinstanceindex(0);
        set_systemid(0);
        set_projectid(0);
        if(get_guid())
        {
            FMOD_memset(get_guid(), 0, sizeof(*get_guid()));
        }
        set_name(0);
        set_numsoundbanks(0);
        set_soundbank(0);
        set_numsoundbankrefs(0);
        set_soundbankname(0);
        set_bankentry_array(0);
        set_soundbankloadingflags(0);
        set_bankinfosize(0);
        set_waveformcount(0);
        set_waveformarray(0);

#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        set_mempoolsize(0);
#endif
    }

    if (m_data_instance)
    {
        set_original(0);
        set_refcnt(0);
        set_last_update_time(0);
        set_channelgroup(0);

#ifdef FMOD_EVENT_SUPPORT_FADE
        set_fadetime(0);
#endif
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        set_mempool(0);
#endif
    }

    set_asyncresult(FMOD_OK);
    set_usereventhandle(0);
    set_eventgroupi(0);
    set_primary_parameteri(0);
    set_volume(1.0f);
    set_uservolume(1.0f);
    set_pitch(0.0f);
    set_pitch_offset(0.0f);
    set_priority(128);
    set_mode((FMOD_MODE)0);
    set_mindistance(1.0f);
    set_maxdistance(10000.0f);
    set_reverbproperties(0);
    FMOD_UINT64P _t;
    _t.mValue = 0;
    set_initialdspclock(_t);
    set_lastdspclock(_t);
    set_dspclockelapsed(_t);
    FMOD_Vector_Set(get_pos(),         0,0,0);
    FMOD_Vector_Set(get_vel(),         0,0,0);
    FMOD_Vector_Set(get_orientation(), 0,0,1);
    FMOD_memcpy(get_speakerlevels(), DEFAULT_SPEAKERLEVELS, sizeof(float) * FMOD_SPEAKER_MAX);
    set_flags(0);
    set_exflags(0);
    set_soundbankloadedflags(0);
    set_categoryi(0);
    set_eventcallback(0);
    set_eventcallbackdata(0);
    set_userdata(0);

#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    set_pitch_randomization(0.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    set_volume_randomization(0.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
    set_stealpriority(DEFAULT_STEAL_PRIORITY);
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
	set_rndpos_radius_min(0);
	set_rndpos_radius_max(0);
#endif
#ifdef FMOD_EVENT_SUPPORT_CONES
    set_cone_inside_angle(360.0f);
    set_cone_outside_angle(360.0f);
    set_cone_outside_volume(1.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
    set_doppler_factor(1.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
    set_reverbdrylevel_db(0);
    set_reverbwetlevel_db(0);
#endif
#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
    set_occlusion_direct(0.0f);
    set_occlusion_reverb(0.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
    set_speakerspread(0.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
    set_3dpanlevel(1.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
    set_auto_distance_filtering(false);
    set_distance_filter_center_freq(1500.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
    set_timeoffset(0.0f);
#endif
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
    set_spawn_intensity(1.0f);
    set_spawn_intensity_randomization(0.0f);
    set_spawn_intensity_final(get_spawn_intensity());
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
	FMOD_Vector_Set(get_pos0(), 0,0,0);
#endif
#ifdef FMOD_EVENT_SUPPORT_FADE
    set_fadein(0);
    set_fadeout(0);
#endif
#ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
    {
        FMOD_UINT64P clockstart;
        clockstart.mHi = 0;
        clockstart.mLo = 0;
        set_dspclockstart(clockstart);
    }
#endif

    return FMOD_OK;
}


/*
    Note: This constructor is only used by the tool so we can make certain assumptions
*/
FMOD_RESULT EventI::init(EventI *that)
{
    set_numinstances(that->get_numinstances());
    set_instancearray(0);
    set_original(0);
    set_lastinstanceindex(0);
    set_usereventhandle(0);
    set_eventgroupi(0);
    set_systemid(0);
    set_projectid(0);
    set_refcnt(0);
    if (that->get_name())
    {
        set_name(EventSystem_strdup(that->get_name()));
        if (!get_name())
        {
            return FMOD_ERR_MEMORY;
        }
    }
    else
    {
        set_name(0);
    }
    set_primary_parameteri(0);
    set_volume(that->get_volume());
    set_uservolume(1.0f);
    set_pitch(that->get_pitch());
    set_pitch_offset(that->get_pitch_offset());
    set_priority(that->get_priority());
    set_mode(that->get_mode());
    FMOD_memcpy(get_pos(),         that->get_pos(),         sizeof(FMOD_VECTOR));
    FMOD_memcpy(get_vel(),         that->get_vel(),         sizeof(FMOD_VECTOR));
    FMOD_memcpy(get_orientation(), that->get_orientation(), sizeof(FMOD_VECTOR));
    set_mindistance(that->get_mindistance());
    set_maxdistance(that->get_maxdistance());
    set_reverbproperties(0);
    FMOD_UINT64P _t;
    _t.mValue = 0;
    set_initialdspclock(_t);
    set_lastdspclock(_t);
    set_dspclockelapsed(_t);
    FMOD_memcpy(get_speakerlevels(), that->get_speakerlevels(), sizeof(float) * FMOD_SPEAKER_MAX);
    set_flags(that->get_flags());
    set_last_update_time(0);
    set_exflags(that->get_exflags());
    set_asyncresult(FMOD_OK);
    set_categoryi(0);
    set_eventcallback(that->get_eventcallback());
    set_eventcallbackdata(that->get_eventcallbackdata());
    set_channelgroup(0);
    set_numsoundbanks(that->get_numsoundbanks());
    set_soundbankloadedflags(0);
    set_bankinfosize(that->get_bankinfosize());

    if (that->get_soundbank())
    {
        char *bigbuf = (char *)EventSystem_Memory_Alloc(get_bankinfosize());
        if (!bigbuf)
        {
            return FMOD_ERR_MEMORY;
        }

        FMOD_memcpy(bigbuf, that->get_soundbank(), get_bankinfosize());

        set_soundbank((SoundBank **)bigbuf);
        bigbuf += ((char *)that->get_numsoundbankrefs() - (char *)that->get_soundbank());

        set_numsoundbankrefs((int *)bigbuf);
        bigbuf += ((char *)that->get_soundbankname() - (char *)that->get_numsoundbankrefs());

        set_soundbankname((char **)bigbuf);
        bigbuf += ((char *)that->get_bankentry_array() - (char *)that->get_soundbankname());

        set_bankentry_array((int **)bigbuf);

        for (int i=0; i < get_numsoundbanks(); i++)
        {
            get_bankentry_array()[i] = (int *)((char *)get_bankentry_array() + ((char *)that->get_bankentry_array()[i] - (char *)that->get_bankentry_array()));
        }
    }
    else
    {
        set_soundbank(0);
        set_soundbankname(0);
        set_numsoundbankrefs(0);
        set_bankentry_array(0);
        set_soundbankloadingflags(0);
    }

    set_waveformcount(0);
    set_waveformarray(0);
    set_userdata(that->get_userdata());

#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    set_pitch_randomization(that->get_pitch_randomization());
#endif
#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    set_volume_randomization(that->get_volume_randomization());
#endif
#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
    set_stealpriority(that->get_stealpriority());
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
	set_rndpos_radius_min(that->get_rndpos_radius_min());
	set_rndpos_radius_max(that->get_rndpos_radius_max());
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
	FMOD_memcpy(get_pos0(), that->get_pos0(), sizeof(FMOD_VECTOR));
#endif
#ifdef FMOD_EVENT_SUPPORT_CONES
    set_cone_inside_angle(that->get_cone_inside_angle());
    set_cone_outside_angle(that->get_cone_outside_angle());
    set_cone_outside_volume(that->get_cone_outside_volume());
#endif
#ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
    set_doppler_factor(that->get_doppler_factor());
#endif
#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
    set_reverbdrylevel_db(that->get_reverbdrylevel_db());
    set_reverbwetlevel_db(that->get_reverbwetlevel_db());
#endif
#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
    set_occlusion_direct(that->get_occlusion_direct());
    set_occlusion_reverb(that->get_occlusion_reverb());
#endif
#ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
    set_speakerspread(that->get_speakerspread());
#endif
#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
    set_3dpanlevel(that->get_3dpanlevel());
#endif
#ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
    set_auto_distance_filtering(that->get_auto_distance_filtering());
    set_distance_filter_center_freq(that->get_distance_filter_center_freq());
#endif
#ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
    set_timeoffset(that->get_timeoffset());
#endif
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
    set_spawn_intensity(that->get_spawn_intensity());
    set_spawn_intensity_randomization(that->get_spawn_intensity_randomization());
    set_spawn_intensity_final(that->get_spawn_intensity_final());
#endif
#ifdef FMOD_EVENT_SUPPORT_FADE
    set_fadein(that->get_fadein());
    set_fadeout(that->get_fadeout());
    set_fadetime(0);
#endif
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    set_mempool(0);
    set_mempoolsize(0);
#endif
#ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
    {
        FMOD_UINT64P clockstart;
        clockstart.mHi = 0;
        clockstart.mLo = 0;
        set_dspclockstart(clockstart);
    }
#endif

    return FMOD_OK;
}

FMOD_RESULT EventI::loggedRelease(EventMemPool* pool, bool waituntilready, bool freethis)
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventI::release", "[%s]\n", get_name() ? get_name() : ""));

    return release(pool, waituntilready, freethis);
}

FMOD_RESULT EventI::release(EventMemPool* pool, bool waituntilready, bool freethis)
{
    FMOD_RESULT result;

    if (get_flags() & EVENT_FLAGS_RELEASING)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventI::release", "Warning! Tried to recursively release event.  Returning.\n"));
        return FMOD_OK;
    }

    set_flags(get_flags() | EVENT_FLAGS_RELEASING);

    FLOG_INDENT(4);
    
    stop(true);

    result = releaseDSPNetwork();
    if (result != FMOD_OK)
    {
        set_flags(get_flags() & ~EVENT_FLAGS_RELEASING);
        FLOG_INDENT(-4);
        return result;
    }

    result = releaseStreams(waituntilready);
    if (result != FMOD_OK)
    {
        FLOG_INDENT(-4);
        return result;
    }

    if (isParent())
    {
        if (get_instancearray())
        {
            /*
                Disown any instances - user still needs to free them
            */
            for (int i=0; i < get_numinstances(); i++)
            {
                if (get_instancearray()[i])
                {
                    get_instancearray()[i]->set_original(0);
                    get_instancearray()[i] = 0;
                }
            }

            EventSystem_Memory_Free(get_instancearray());
        }
    }

    result = m_impl->releaseData(pool);
    if (result != FMOD_OK)
    {
        set_flags(get_flags() & ~EVENT_FLAGS_RELEASING);
        FLOG_INDENT(-4);
        return result;
    }

    get_category_node()->removeNode();

    /*
        Be careful using accessor funcs - we don't want to free stuff twice!
    */
    if (isParent())
    {
        /*
            This also frees m_numsoundbankrefs and m_soundbankname etc.
        */
        if (get_soundbank())
        {
            EventSystem_Memory_Free(get_soundbank());
        }

        if (get_waveformarray())
        {
            EventSystem_Memory_Free(get_waveformarray());
        }

        if (get_name())
        {
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
            if (!get_mempool())
#endif
            {
                EventProjectI* project = 0;

                if(get_eventgroupi())
                {
                    project = get_eventgroupi()->m_project;
                }

                if(project)
                {
                    project->stringRepository().free(pool, get_name());
                }
                else
                {
                    EventMemPool_free(pool, get_name());
                }
            }
        }

        if (get_guid())
        {
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
            if (!get_mempool())
#endif
            {
                EventSystem_Memory_Free(get_guid());
            }
        }
    }

    if (get_original())
    {
        get_original()->releaseInstance(this);
    }

    if (get_reverbproperties())
    {
        EventSystem_Memory_Free(get_reverbproperties());
    }

    /*
        Only null the eventtable entry if this is a parent event, not an instance
    */
    if (!get_original())
    {
        g_eventsystemi->setEventTableEntry(g_eventsystemi->m_num_eventtable_entries, get_systemid(), 0);
    }

    removeNode();

    /*
        We're freeing the EventData_xxx objects here so that means all our data members will disappear - don't try to use them any more in this function!
        Cache mempool so we don't lose track of it when the members are freed
    */
#ifdef __FMOD_EVENT_TOOL
    SimpleMemPool *mempool = 0;
#else
    SimpleMemPool *mempool = get_mempool();
#endif

    result = m_impl->release(pool);
    if (result != FMOD_OK)
    {
        set_flags(get_flags() & ~EVENT_FLAGS_RELEASING);
        FLOG_INDENT(-4);
        return result;
    }

    if (m_data_parent)
    {
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        if (!mempool)
#endif
        {
            EventSystem_Memory_Free(m_data_parent);
        }
    }

    if (m_data_instance)
    {
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        if (!mempool)
#endif
        {
            EventSystem_Memory_Free(m_data_instance);
        }
    }

    if (freethis)
    {
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
        if (mempool)
        {
            mempool->release();
        }
        else
        {
            EventMemPool_free(pool, this);
        }
#else
        EventMemPool_free(pool, this);
#endif
    }

    FLOG_INDENT(-4);
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventI::release", "done\n"));

    return FMOD_OK;
}


FMOD_RESULT EventI::setupInstance()
{
    /*
        Set all propertiees to parent values
    */
    EventI *original = get_original();

    set_volume(original->get_volume());
    set_uservolume(original->get_uservolume());
    set_pitch(original->get_pitch());
    set_pitch_offset(original->get_pitch_offset());
    set_mindistance(original->get_mindistance());
    set_maxdistance(original->get_maxdistance());
    set_flags(get_flags() & ~EVENT_FLAGS_PAUSED);
    set_flags(get_flags() | (original->get_flags() & EVENT_FLAGS_PAUSED));
    bool originalmute;
    CHECK_RESULT(original->getMute(&originalmute));
    setMute(originalmute);
    set_flags(get_flags() | EVENT_FLAGS_UPDATE_DISTANCEPARAM);
    unsigned int keepmask = (EVENT_EXFLAGS_POOLEDINSTANCE | EVENT_EXFLAGS_INSTANCEINUSE);
    unsigned int exflags = get_exflags() & keepmask;
    exflags |= original->get_exflags() & ~keepmask;
    set_exflags(exflags);
    set_eventcallback(0);
    set_eventcallbackdata(0);
    set_userdata(0);
	FMOD_memcpy(get_pos(),         original->get_pos(),         sizeof(FMOD_VECTOR));
    FMOD_memcpy(get_vel(),         original->get_vel(),         sizeof(FMOD_VECTOR));
	FMOD_memcpy(get_orientation(), original->get_orientation(), sizeof(FMOD_VECTOR));

#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    set_pitch_randomization(original->get_pitch_randomization());
#endif
#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    set_volume_randomization(original->get_volume_randomization());
#endif
#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
    set_3dpanlevel(original->get_3dpanlevel());
#endif
#ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
    set_auto_distance_filtering(original->get_auto_distance_filtering());
    set_distance_filter_center_freq(original->get_distance_filter_center_freq());
#endif
#ifdef FMOD_EVENT_SUPPORT_FADE
    set_fadein(original->get_fadein());
    set_fadeout(original->get_fadeout());
#endif
#ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
    set_timeoffset(0);
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
	set_rndpos_radius_min(original->get_rndpos_radius_min());
	set_rndpos_radius_max(original->get_rndpos_radius_max());
#endif
#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
    CHECK_RESULT(set3DOcclusionInternal(original->get_occlusion_direct(),
                                        original->get_occlusion_reverb(), true));
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
	FMOD_memcpy(get_pos0(), original->get_pos0(), sizeof(FMOD_VECTOR));
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
	/*
		Add position randomization
	*/
	calculatePositionRandomization();
	if (get_rndpos_radius_max())
	{
		get_pos()->x += get_rndpos()->x;
		get_pos()->y += get_rndpos()->y;
		get_pos()->z += get_rndpos()->z;
	}
#endif
#ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
    {
        FMOD_UINT64P clockstart;
        clockstart.mHi = 0;
        clockstart.mLo = 0;
        set_dspclockstart(clockstart);
    }
#endif

    CHECK_RESULT(get_impl()->setupInstance());

    return FMOD_OK;
}


FMOD_RESULT EventI::releaseInstance(EventI *instance)
{
    if (get_instancearray())
    {
        for (int i=0; i < get_numinstances(); i++)
        {
            if (get_instancearray()[i] == instance)
            {
                get_instancearray()[i] = 0;
                return FMOD_OK;
            }
        }
    }

    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT EventI::setNumInstances(int numinstances)
{
    /*
       Hard limit number of instances
    */
    if(numinstances >= (1<<EVENTHANDLE_INSTANCE_BITS) )
    {
        numinstances = (1<<EVENTHANDLE_INSTANCE_BITS) - 1;
    }

    if (get_instancearray())
    {
        EventSystem_Memory_Free(get_instancearray());
        set_instancearray(0);
    }

    if (!useInstancePool())
    {
        set_instancearray((EventI **)EventSystem_Memory_Calloc(numinstances * sizeof(EventI *)));
        if (!get_instancearray())
        {
            return FMOD_ERR_MEMORY;
        }
    }

    set_numinstances(numinstances);

    return FMOD_OK;
}


FMOD_RESULT EventI::createStreams(FMOD_EVENT_MODE eventmode)
{
    /*
        If this is the original event, just createstreams for all the instances
    */
    if (isParent() && !useInstancePool())
    {
        for (int i=0; i < get_numinstances(); i++)
        {
            CHECK_RESULT(get_instancearray()[i]->createStreams(eventmode));
        }

        return FMOD_OK;
    }

    CHECK_RESULT(m_impl->createStreams(eventmode));

    return FMOD_OK;
}


FMOD_RESULT EventI::releaseStreams(bool waituntilready)
{
    FMOD_RESULT  result;
    EventI      *parentevent = get_original() ? get_original() : this;

    if (get_original() || (!get_original() && useInstancePool()))
    {
        if (parentevent->get_soundbank())
        {
            for (int i=0; i < parentevent->get_numsoundbanks(); i++)
            {
                SoundBank *soundbank = parentevent->get_soundbank()[i];
                if ((soundbank->m_mode & FMOD_CREATESTREAM) && getBankLoaded(i))
                {
                    int numsoundbankrefs_sw = parentevent->get_numsoundbankrefs()[i] & 0xffff;
                    int numsoundbankrefs_hw = (parentevent->get_numsoundbankrefs()[i] >> 16) & 0xffff;

                    // AJS should pass in whether it's hw or sw here...?

                    result = soundbank->releaseStreamInstances(numsoundbankrefs_sw + numsoundbankrefs_hw, waituntilready);
                    if (result != FMOD_OK)
                    {
                        /*
                            If releaseStreamInstance failed because a sound was not ready then bail out now and
                            don't continue releasing this event instance
                        */
                        set_flags(get_flags() & ~EVENT_FLAGS_RELEASING);
                        return result;
                    }

                    setBankLoaded(i, false);
                }
            }
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getInfo(int *index, char **name, FMOD_EVENT_INFO *info)
{
    FMOD_RESULT result;
    EventI     *event = get_original() ? get_original() : this;

    if (index)
    {
        if (event->useInstancePool())
        {
            *index = -1;
        }
        else
        {
            *index = get_eventgroupi()->m_eventhead.getNodeIndex(event);
        }
    }

    if (name)
    {
        *name = event->get_name();
    }

    if (info)
    {
        /*
            Deprecated
        */
        info->memoryused = -1;

        CHECK_RESULT(getLengthMs(&info->lengthms));
        CHECK_RESULT(getChannelsPlaying(&info->channelsplaying));
        CHECK_RESULT(getInstancesActive(&info->instancesactive));

        if (info->maxwavebanks > 1000 || (info->maxwavebanks && !info->wavebankinfo) || (!info->maxwavebanks && info->wavebankinfo))
        {
            return FMOD_ERR_INVALID_PARAM;  /* Just in case they didnt FMOD_memset the struct. */
        }

        if (info->maxwavebanks && info->wavebankinfo)
        {
            for (int i = 0; i < event->get_numsoundbanks() && i < info->maxwavebanks; i++)
            {
                (event->get_soundbank()[i])->getInfo(&info->wavebankinfo[i]);
            }
        }

        info->maxwavebanks = event->get_numsoundbanks();

        CHECK_RESULT(getPositionMs((unsigned int *)&info->positionms));

        info->systemid   = get_systemid();
        info->projectid  = get_projectid();
        if (get_original())
        {                
            result = getAudibility(&info->audibility);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
        else
        {
            result = estimateAudibility(&info->audibility);
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        /*
            Make an array of instance handles
        */
        int actualnuminstances = 0;

        if (event->useInstancePool())
        {
            EventInstancePool *pool = event->get_eventgroupi()->m_project->m_instancepool;

            if (pool)
            {
                int      numinstances  = pool->get_numinstances();
                EventI **instancearray = pool->get_instancearray();

                for (int i=0; i < numinstances; i++)
                {
                    if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                    {
                        if (info->instances && (actualnuminstances < info->numinstances))
                        {
                            info->instances[actualnuminstances] = (FMOD_EVENT *)(instancearray[i]->get_usereventhandle());
                        }

                        actualnuminstances++;
                    }
                }
            }
        }
        else
        {
            if (event->get_instancearray())
            {
                for (int i=0; i < event->get_numinstances(); i++)
                {
                    if (event->get_instancearray()[i])
                    {
                        if (info->instances && (actualnuminstances < info->numinstances))
                        {
                            info->instances[actualnuminstances] = (FMOD_EVENT *)(event->get_instancearray()[i]->get_usereventhandle());
                        }

                        actualnuminstances++;
                    }
                }
            }
        }

        info->numinstances = actualnuminstances;

        if(info->guid && event->get_guid())
        {
            *info->guid = *event->get_guid();
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventI::createDSPNetwork()
{
    FMOD_RESULT         result;
    FMOD::DSP           *dsp = 0;
    FMOD::ChannelGroup  *_c;

    if (get_channelgroup())
    {
        return FMOD_OK;
    }

#if 1
    if (!(get_flags() & EVENT_FLAGS_USESDSP))
    {
//AJS        result = ((FMOD::SystemI *)g_eventsystemi->m_system)->createChannelGroupInternal(get_name(), (FMOD::ChannelGroupI **)&_c, false, false);
        result = ((FMOD::SystemI *)g_eventsystemi->m_system)->createChannelGroupInternal(0, (FMOD::ChannelGroupI **)&_c, false, false);
    }
    else
#endif
    {
        result = g_eventsystemi->m_system->createChannelGroup(0, &_c);
    }

    if (result != FMOD_OK)
    {
        return result;
    }

    set_channelgroup((FMOD::ChannelGroup *)_c);

    /*
        Stop it from being thrown into ChannelGroupTarget and using heaps of cpu.
    */
    result = get_channelgroup()->getDSPHead(&dsp);
    if (result == FMOD_OK && dsp)
    {
        dsp->disconnectFrom(0);
    }

    float randomized_volume = get_volume();
#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    if (get_volume_randomization() != 0.0f)
    {  
        randomized_volume *= ((1.0f - get_volume_randomization()) + (get_volume_randomization() * ((float)rand() / (float)RAND_MAX)));
    }
#endif
    result = get_channelgroup()->setVolume(randomized_volume);
    if (result != FMOD_OK)
    {
        return result;
    }

    set_pitch_offset(getPitchRandomDelta());

    result = get_channelgroup()->setPitch(OCTAVES_TO_LINEAR(get_pitch() + get_pitch_offset()));
    if (result != FMOD_OK)
    {
        return result;
    }

    return m_impl->createDSPNetwork();
}


FMOD_RESULT EventI::releaseDSPNetwork()
{
    FMOD_RESULT result;

    /*
        In the tool we don't create instances, we play the parent event to audition etc.
    */
#ifndef __FMOD_EVENT_TOOL
    if (isParent())
    {
        return FMOD_OK;
    }
#endif

    if (!get_channelgroup())
    {
        return FMOD_OK;
    }

    result = m_impl->releaseDSPNetwork();
    if (result != FMOD_OK)
    {
        return result;
    }

    result = get_channelgroup()->release();
    if (result != FMOD_OK)
    {
        return result;
    }

    set_channelgroup(0);

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::copyProperties(EventI *dstevent)
{
    dstevent->set_eventgroupi(get_eventgroupi());
    dstevent->set_refcnt(0);
    dstevent->set_volume(get_volume());
    dstevent->set_uservolume(1.0f);
    dstevent->set_pitch(get_pitch());
    dstevent->set_pitch_offset(get_pitch_offset());
    dstevent->set_priority(get_priority());
	FMOD_memcpy(dstevent->get_pos(),  get_pos(),  sizeof(FMOD_VECTOR));
    FMOD_memcpy(dstevent->get_vel(),  get_vel(),  sizeof(FMOD_VECTOR));
    dstevent->set_mode(get_mode());
    dstevent->set_mindistance(get_mindistance());
    dstevent->set_maxdistance(get_maxdistance());
    dstevent->set_reverbproperties(0);
    FMOD_UINT64P _t;
    _t.mValue = 0;
    dstevent->set_initialdspclock(_t);
    dstevent->set_lastdspclock(_t);
    dstevent->set_dspclockelapsed(_t);
    FMOD_memcpy(dstevent->get_speakerlevels(), get_speakerlevels(), sizeof(float) * FMOD_SPEAKER_MAX);
    dstevent->set_flags(get_flags() & ~(EVENT_FLAGS_PLAYING | EVENT_FLAGS_PAUSED | EVENT_FLAGS_MUTE | EVENT_FLAGS_CREATEDSTREAMS));
    dstevent->set_exflags(get_exflags());
    dstevent->set_categoryi(get_categoryi());
    dstevent->set_eventcallback(get_eventcallback());
    dstevent->set_eventcallbackdata(get_eventcallbackdata());
    if (!useInstancePool())
    {
        dstevent->set_channelgroup(0);
    }
    dstevent->get_updatetimeparameter_node()->initNode();
    dstevent->set_original(this);

#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    dstevent->set_pitch_randomization(get_pitch_randomization());
#endif
#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    dstevent->set_volume_randomization(get_volume_randomization());
#endif
#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
    dstevent->set_stealpriority(get_stealpriority());
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
	dstevent->set_rndpos_radius_min(get_rndpos_radius_min());
	dstevent->set_rndpos_radius_max(get_rndpos_radius_max());
#endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
    FMOD_memcpy(dstevent->get_pos0(), get_pos0(), sizeof(FMOD_VECTOR));
#endif
#ifdef FMOD_EVENT_SUPPORT_CONES
    dstevent->set_cone_inside_angle(get_cone_inside_angle());
    dstevent->set_cone_outside_angle(get_cone_outside_angle());
    dstevent->set_cone_outside_volume(get_cone_outside_volume());
#endif
#ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
    dstevent->set_doppler_factor(get_doppler_factor());
#endif
#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
    dstevent->set_reverbdrylevel_db(get_reverbdrylevel_db());
    dstevent->set_reverbwetlevel_db(get_reverbwetlevel_db());
#endif
#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
    dstevent->set_occlusion_direct(get_occlusion_direct());
    dstevent->set_occlusion_reverb(get_occlusion_reverb());
#endif
#ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
    dstevent->set_speakerspread(get_speakerspread());
#endif
#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
    dstevent->set_3dpanlevel(get_3dpanlevel());
#endif
#ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
    dstevent->set_auto_distance_filtering(get_auto_distance_filtering());
    dstevent->set_distance_filter_center_freq(get_distance_filter_center_freq());
#endif
#ifdef FMOD_EVENT_SUPPORT_FADE
    dstevent->set_fadein(get_fadein());
    dstevent->set_fadeout(get_fadeout());
#endif
#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
    dstevent->set_spawn_intensity(get_spawn_intensity());
    dstevent->set_spawn_intensity_randomization(get_spawn_intensity_randomization());
    dstevent->set_spawn_intensity_final(get_spawn_intensity_final());
#endif
#ifdef FMOD_EVENT_SUPPORT_FADE
    dstevent->set_fadetime(0);
#endif

    CHECK_RESULT(get_impl()->copyProperties(dstevent));

    return FMOD_OK;
}


int EventI::getBankIndex(const SoundBank *bank)
{
    EventI *original = isInstance() ? get_original() : this;

    for(int i = 0; i < original->get_numsoundbanks(); ++i)
    {
        if(original->get_soundbank()[i] == bank)
        {
            return i;
        }
    }

    return -1;
}


bool EventI::allBanksLoaded()
{
    return get_soundbankloadedflags() == ((1U << get_numsoundbanks()) - 1);
}


bool EventI::anyBanksLoaded()
{
    if(isParent())
    {
        EventInstancePool *pool = useInstancePool() ? get_eventgroupi()->m_project->m_instancepool : 0;
        int                numinstances = pool ? pool->get_numinstances() : get_numinstances();
        EventI           **instancearray = pool ? pool->get_instancearray() : get_instancearray();

        if(instancearray == 0)
        {
            numinstances = 0;
        }

        for(int i = 0; i < numinstances; i++)
        {
            EventI *instance = 0;
            if(pool)
            {
                if(instancearray[i] && (instancearray[i]->get_original() == this)
                   && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    instance = instancearray[i];
                }
            }
            else
            {
                instance = instancearray[i];
            }
            if(instance && instance->anyBanksLoaded())
            {
                return true;
            }
        }
    }

    return get_soundbankloadedflags() != 0;
}


bool EventI::getBankLoaded(int soundbank)
{
    EventI *parent = isParent() ? this : get_original();
    if(soundbank < 0 || soundbank >= parent->get_numsoundbanks())
    {
        return false;
    }

    return (get_soundbankloadedflags() & (1 << soundbank)) != 0;
}


void EventI::setBankLoaded(int soundbank, bool loaded)
{
    EventI *parent = isParent() ? this : get_original();
    if(soundbank < 0 || soundbank >= parent->get_numsoundbanks())
    {
        return;
    }

    if(loaded)
    {
        set_soundbankloadedflags(get_soundbankloadedflags() | (1 << soundbank));
    }
    else
    {
        set_soundbankloadedflags(get_soundbankloadedflags() & ~(1 << soundbank));
    }
}


bool EventI::anyBanksLoading()
{
    return get_soundbankloadingflags() != 0;
}


bool EventI::getBankLoading(int soundbank)
{
    if(soundbank < 0 || soundbank >= get_numsoundbanks())
    {
        return false;
    }

    return (get_soundbankloadingflags() & (1 << soundbank)) != 0;
}


void EventI::setBankLoading(int soundbank, bool loading)
{
    if(soundbank < 0 || soundbank >= get_numsoundbanks())
    {
        return;
    }

    if(loading)
    {
        set_soundbankloadingflags(get_soundbankloadingflags() | (1 << soundbank));
    }
    else
    {
        set_soundbankloadingflags(get_soundbankloadingflags() & ~(1 << soundbank));
    }
}


bool EventI::isSampleAccurate() const
{
    return (get_flags() & EVENT_FLAGS_SAMPLEACCURATE) != 0;
}


void EventI::setSampleAccurate(bool accurate)
{
    if(accurate)
    {
        set_flags(get_flags() | EVENT_FLAGS_SAMPLEACCURATE);
    }
    else
    {
        set_flags(get_flags() & ~EVENT_FLAGS_SAMPLEACCURATE);
    }
}


bool EventI::useInstancePool()
{
    return ((get_exflags() & EVENT_EXFLAGS_USEINSTANCEPOOL) != 0);
}


bool EventI::isReallyPaused() const
{
    EventCategoryI *category = get_categoryi();

    if (get_flags() & EVENT_FLAGS_PAUSED)
    {
        return true;
    }

    if (category)
    {
        return get_categoryi()->isReallyPaused();
    }    

    return false;
}


void EventI::incRefcnt(bool pooled)
{
    set_refcnt(get_refcnt() + 1);

    if (pooled)
    {
        if (get_refcnt() > EVENTHANDLE_POOL_REFCNT_MASK)
        {
            set_refcnt(1);       // For pooled instances, 0 is reserved to signify INFOONLY
        }
    }
    else
    {
        if (get_refcnt() > EVENTHANDLE_REFCNT_MASK)
        {
            set_refcnt(1); // wrap around to 1 so handles can never be 0
        }
    }
}


FMOD_RESULT EventI::hasRelativeVelocity(bool *has_vel)
{
    FMOD_VECTOR vel = {0, 0, 0};

    CHECK_RESULT(g_eventsystemi->m_system->get3DListenerAttributes(0, 0, &vel, 0, 0));

    FMOD_Vector_Subtract(&vel, get_vel(), &vel);

    if(vel.x != 0 || vel.y != 0 || vel.z != 0)
    {
        *has_vel = true;
    }
    else
    {
        *has_vel = false;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::callEventCallback(FMOD_EVENT_CALLBACKTYPE type, void *param1, void *param2)
{
    if (!get_eventcallback())
    {
        return FMOD_OK;
    }
    set_flags(get_flags() | EVENT_FLAGS_INCALLBACK);
    FMOD_RESULT result = get_eventcallback()((FMOD_EVENT *)((FMOD_UINT_NATIVE)get_usereventhandle()), type, param1, param2, get_eventcallbackdata());
    set_flags(get_flags() & ~EVENT_FLAGS_INCALLBACK);

    return result;
}


FMOD_RESULT EventI::getProject(EventProjectI **project)
{
    if (!project)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *project = 0;

    if (!get_eventgroupi())
    {
        return FMOD_ERR_INTERNAL;
    }

    *project = get_eventgroupi()->m_project;

    return (*project != 0) ? FMOD_OK : FMOD_ERR_INTERNAL;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::userRelease(bool freeeventdata, bool waituntilready)
{
    if (useInstancePool())
    {
        if (freeeventdata)
        {
            /*
                Free eventdata for a single event instance. This calls freeInstanceData internally
            */
            CHECK_RESULT(get_eventgroupi()->freeEventDataInternal(this, waituntilready, true));
        }
        else
        {
            /*
                Just free the instance data
            */
            CHECK_RESULT(get_eventgroupi()->freeInstanceData(this, waituntilready));
        }
    }
    else
    {
        /*
            Free eventdata for all instances of this event
        */
//AJS        CHECK_RESULT(get_eventgroupi()->freeEventDataInternal(this, waituntilready, true));
        return FMOD_ERR_EVENT_NEEDSSIMPLE;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
int EventI::getNumInstancesInUse()
{
    if (useInstancePool())
    {
        EventInstancePool *pool = get_eventgroupi()->m_project->m_instancepool;
        if (pool)
        {
            int numinstanceinuse = 0;
            CHECK_RESULT(pool->getNumInstancesInUse(this, &numinstanceinuse));
            return numinstanceinuse;
        }
    }

    return 0;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::start()
{
    FMOD_RESULT      result;
    FMOD_EVENT_STATE state;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventI::start", "%p\n", this));

#ifndef __FMOD_EVENT_TOOL

    if (!get_original())
    {
        return FMOD_ERR_EVENT_INFOONLY;
    }

#endif

    if (get_flags() & EVENT_FLAGS_PLAYING)
    {
        if (get_flags() & EVENT_FLAGS_FADINGOUT)
        {
            result = stopInternal(true, false);
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        result = getState(&state);
        if (result != FMOD_OK)
        {
            return result;
        }

        if (state & FMOD_EVENT_STATE_CHANNELSACTIVE)
        {
            return FMOD_OK;
        }
        else
        {
            result = stopInternal(true, false);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    /*
        When we get to here we're going to restart the event so EventI::stop() *must* have been called
    */

    if (get_categoryi())
    {
        /*
            Try to make space for this event in the category
        */
        result = get_categoryi()->stealEvent(this);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    if (!get_channelgroup())
    {
        result = createDSPNetwork();
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    result = connectChannelGroup();
    if (result != FMOD_OK)
    {
        return result;
    }

    result = get_channelgroup()->setPaused((get_flags() & EVENT_FLAGS_PAUSED) == EVENT_FLAGS_PAUSED);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
    // randomize spawn intensity
    set_spawn_intensity_final(getRandomSpawnIntensity());
#endif

    result = m_impl->start();
    if (result != FMOD_OK)
    {
        return result;
    }

    set_last_update_time(0);

    /*
        Increment play counts on +ve transition
    */
    if(!(get_flags() & EVENT_FLAGS_PLAYING))
    {
        if(get_eventgroupi())
        {
            get_eventgroupi()->m_playcount++;
            get_eventgroupi()->m_flags |= EVENT_FLAGS_PLAYING;
        }
        if (get_categoryi())
        {
            get_categoryi()->m_playcount++;
        }
    }
    set_flags(get_flags() | EVENT_FLAGS_PLAYING);

    set_flags(get_flags() & ~EVENT_FLAGS_FADINGOUT);
    set_flags(get_flags() & ~EVENT_FLAGS_PARAMSTOP_PENDING);
    
    FMOD_UINT64P dspclockMs;
    CHECK_RESULT(getDSPClockMs(&dspclockMs));

    set_initialdspclock(dspclockMs);
    set_lastdspclock(get_initialdspclock());
    FMOD_UINT64P _t;
    _t.mValue = 0;
    set_dspclockelapsed(_t);

#ifdef FMOD_EVENT_SUPPORT_FADE
    if (get_fadein())
    {
        set_flags(get_flags() | EVENT_FLAGS_FADINGIN);
        set_fadetime(get_fadein());
    }
    else
    {
        set_fadetime(0);
    }
#endif

#ifndef __FMOD_EVENT_TOOL

    get_updatetimeparameter_node()->setData(this);
    get_updatetimeparameter_node()->addBefore(&get_eventgroupi()->m_project->m_updatetimeparameter_head);

#endif

    if (get_eventcallback())
    {
        callEventCallback(FMOD_EVENT_CALLBACKTYPE_EVENTSTARTED, 0, 0);
    }

    return update();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::stop(bool immediate)
{
    return stopInternal(immediate, true);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::stopInternal(bool immediate, bool stopcallback)
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventI::stopInternal", "%p %d\n", this, immediate ? 1 : 0));

#ifndef __FMOD_EVENT_TOOL

    if (!get_original())
    {
        return FMOD_ERR_EVENT_INFOONLY;
    }

#endif

#ifdef FMOD_EVENT_SUPPORT_FADE
    if (!immediate && (get_fadeout() || get_fadein()) && (get_flags() & EVENT_FLAGS_PLAYING))
    {
        if (!(get_flags() & EVENT_FLAGS_FADINGOUT))
        {
            if (get_flags() & EVENT_FLAGS_FADINGIN)
            {                       
                if (get_fadein() && get_fadetime())
                {
                    set_fadetime(get_fadeout() - (int)((float)get_fadeout() * ((float)get_fadetime() / (float)get_fadein())));
                }
                else
                {
                    set_fadetime(get_fadeout());
                }

                set_flags(get_flags() & ~EVENT_FLAGS_FADINGIN);
            }
            else
            {
                set_fadetime(get_fadeout());
            }

            set_flags(get_flags() | EVENT_FLAGS_FADINGOUT);
        }

        if (get_fadetime())
        {
            return FMOD_OK;
        }
    }
#endif

#ifdef FMOD_EVENT_SUPPORT_FADE
    set_fadetime(0);
#endif
    set_flags(get_flags() & ~(EVENT_FLAGS_FADINGOUT | EVENT_FLAGS_FADINGIN));

    /*
        Decrement play counts on -ve transition
    */
    if (get_flags() & EVENT_FLAGS_PLAYING)
    {
        if (get_eventgroupi())
        {
            get_eventgroupi()->m_playcount--;
            if (!get_eventgroupi()->m_playcount)
            {
                get_eventgroupi()->m_flags &= ~(EVENT_FLAGS_PLAYING);
            }

            if (get_eventcallback() && stopcallback)
            {
                callEventCallback(FMOD_EVENT_CALLBACKTYPE_EVENTFINISHED, 0, 0);
            }
        }
        if (get_categoryi())
        {
            get_categoryi()->m_playcount--;
        }
    }
    set_flags(get_flags() & ~EVENT_FLAGS_PLAYING);
   
    get_updatetimeparameter_node()->removeNode();

    return m_impl->stop();
}



FMOD_RESULT EventI::playSound(EventSound *sound, int elapsed_time, bool *dontplay)
{
    FMOD_RESULT   result;
    FMOD_MODE     mode;
    float         frequency, volume, pan, timeoffset;
    int           priority;
    bool          usesoftware = false, haspanenvelope, hasspeakerlevelenvelope;
    ChannelGroup *channelgroup;

    sound->m_channel = 0;
    sound->m_previous_sound = 0;

    result = m_impl->useSoftware(sound, &usesoftware);
    if (result != FMOD_OK)
    {
        return result;
    }

    usesoftware |= ((get_flags() & EVENT_FLAGS_FORCESOFTWARE) != 0);

    result = sound->load((FMOD_MODE)(get_mode() | (usesoftware ? FMOD_SOFTWARE : FMOD_HARDWARE)), dontplay);
    if (result != FMOD_OK)
    {
        if (result == FMOD_ERR_NOTREADY)
        {
            set_flags(get_flags() | EVENT_FLAGS_LOADING);

            return FMOD_ERR_NOTREADY;
        }
        else
        {
            return result;
        }
    }

    Sound *tmpsound = sound->m_sound;

    if (tmpsound)
    {     
#ifdef __FMOD_EVENT_TOOL
        // get the first subsound if it's an FSB
        int numsubsounds;
        CHECK_RESULT(tmpsound->getNumSubSounds(&numsubsounds));

        if(numsubsounds > 0)
        {
            CHECK_RESULT(tmpsound->getSubSound(0, &tmpsound));
        }
#endif

        FMOD::SoundI *soundi = (FMOD::SoundI *)tmpsound;
        if (soundi->isStream())
        {
            FMOD::Stream *stream = (FMOD::Stream *)soundi;
            
            if (stream->mFlags & FMOD_SOUND_FLAG_WANTSTOFLUSH || stream->mSubSoundIndex != stream->mCodec->mSubSoundIndex)
            {
                if (stream->mSubSoundParent)
                {
                    stream->mSubSoundParent->getSubSound(stream->mSubSoundIndex, &soundi);
                    if (stream->mOpenState == FMOD_OPENSTATE_SEEKING)
                    {
                        return FMOD_ERR_NOTREADY;
                    }
                }
                else
                {
                    soundi = stream;
                }
            }            
        }
        
        /*
            Set priority in defaults so the sound is played at the right priority initially
        */
        result = tmpsound->getDefaults(&frequency, &volume, &pan, 0);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = m_impl->getPriority(sound, &priority);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = tmpsound->setDefaults(frequency, volume, pan, priority);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = tmpsound->setMode(rolloffCurve());
        if (result != FMOD_OK)
        {
            return result;
        }

        #ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
        CHECK_RESULT(m_impl->getTimeOffset(sound, &timeoffset));
        #else
        timeoffset = 0.0f;
        #endif

        sound->m_stream_time  = (int)(0.5f + 1000.0f * timeoffset);
        sound->m_rampdowntime = 0xffffffff;

        /*
            Always set the loop count, as a previous user of this sound 
            may have set it to a non-default value
        */
        result = tmpsound->setLoopCount(sound->m_def->m_loopcount);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = g_eventsystemi->m_system->playSound(FMOD_CHANNEL_FREE, tmpsound, true, &sound->m_channel);
        if (result != FMOD_OK)
        {
            return result;
        }

        sound->m_flags |= EVENTSOUND_FLAGS_PLAYING;

        result = m_impl->soundJustPlayed(sound);
        if (result != FMOD_OK)
        {
            return result;
        }
    }
    else if (sound->m_dsp)
    {
        /*
            Set priority in defaults so the dsp is played at the right priority initially
        */
        result = sound->m_dsp->getDefaults(&frequency, &volume, &pan, 0);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = m_impl->getPriority(sound, &priority);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = sound->m_dsp->setDefaults(frequency, volume, pan, priority);
        if (result != FMOD_OK)
        {
            return result;
        }

        sound->m_rampdowntime = 0xffffffff;

        result = g_eventsystemi->m_system->playDSP(FMOD_CHANNEL_FREE, sound->m_dsp, true, &sound->m_channel);
    }
    else
    {
        /*
            No sound or dsp - sound is still loading or must be an empty sound definition or a "don't play" entry
        */
        sound->m_rampdowntime = 0xffffffff;
        return FMOD_OK;
    }

    if (result != FMOD_OK)
    {
        return result;
    }

#if defined(PLATFORM_WII)
    if (get_exflags() & EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_ENABLED)
    {
        FMOD_WII_CONTROLLER controller = (FMOD_WII_CONTROLLER)((get_exflags() & EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK) >> EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_SHIFT);

        result = FMOD_Channel_SetControllerSpeaker((FMOD_CHANNEL *)sound->m_channel, controller);
        if (result != FMOD_OK)
        {
            return result;
        }
    }
#elif defined(PLATFORM_WIIU)
    FMOD_WIIU_CONTROLLER controller = (FMOD_WIIU_CONTROLLER)((get_exflags() & EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK) >> EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_SHIFT);
    result = FMOD_WiiU_SetControllerSpeaker((FMOD_CHANNEL *)sound->m_channel, controller);
    CHECK_RESULT(result);
#endif

#ifdef __FMOD_EVENT_TOOL
    result = sound->m_channel->setUserData((void *)this);
#else
    result = sound->m_channel->setUserData((void *)get_usereventhandle());
#endif
    if (result != FMOD_OK)
    {
        return result;
    }

	if (get_eventcallback())
    {
        if (tmpsound)
        {
            int numsyncpoints = 0;
    
            result = tmpsound->getNumSyncPoints(&numsyncpoints);
            if (result == FMOD_OK && numsyncpoints)
            {
                result = sound->m_channel->setCallback(channelCallback);
                if (result != FMOD_OK)
                {
                    return result;
                }
            }
        }

        EventSound *s = sound->m_parentsound ? sound->m_parentsound : sound;
        callEventCallback(FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_START, s->m_def->m_sounddef->m_name, (void *)((FMOD_SINT_NATIVE)s->m_lastentryindex));
   }

    result = sound->m_channel->setCallback(channelCallback);
    if (result != FMOD_OK)
    {
        return result;
    }

    result = m_impl->getChannelGroup(sound, &channelgroup);
    if (result != FMOD_OK)
    {
        return result;
    }

    result = sound->m_channel->setChannelGroup(channelgroup);
    if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
    {
        return result;
    }
       
    result = sound->m_channel->setMute((get_flags() & EVENT_FLAGS_MUTE) ? true : false);
    if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
    {
        return result;
    }

    mode = get_mode();

    if (sound->m_flags & EVENTSOUND_FLAGS_LOOP_ONESHOT)
    {
        mode |= FMOD_LOOP_OFF;
        mode &= ~FMOD_LOOP_NORMAL;
        mode &= ~FMOD_LOOP_BIDI;
    }
   
    result = sound->m_channel->setMode(mode);
    if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
    {
        return result;
    }

    result = sound->m_channel->getMode(&mode);
    if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
    {
        return result;
    }

    if (mode & FMOD_3D)
    {
        result = sound->m_channel->set3DMinMaxDistance(get_mindistance(), get_maxdistance());
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }

#ifdef FMOD_EVENT_SUPPORT_CONES
        if ((get_cone_inside_angle() != 360.0f) || (get_cone_outside_angle() != 360.0f) || (get_cone_outside_volume() != 1.0f))
        {
            result = sound->m_channel->set3DConeSettings(get_cone_inside_angle(), get_cone_outside_angle(), get_cone_outside_volume());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
            {
                return result;
            }

            result = sound->m_channel->set3DConeOrientation(get_orientation());
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
            {
                return result;
            }
        }
#endif

#ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
        result = sound->m_channel->set3DDopplerLevel(get_doppler_factor());
#else
        result = sound->m_channel->set3DDopplerLevel(1.0f);
#endif
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }

        sound->m_sounddefoffset = sound->m_def->m_sounddef->getOffset();

        FMOD_VECTOR pos;
        FMOD_Vector_Add(get_pos(), &sound->m_sounddefoffset, &pos);

        result = sound->m_channel->set3DAttributes(&pos, get_vel());
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }

#ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
        result = sound->m_channel->set3DDistanceFilter(!get_auto_distance_filtering(), 0, get_distance_filter_center_freq());
#else
        result = sound->m_channel->set3DDistanceFilter(true, 0, 0);
#endif
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }

#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
        if ((!get_reverbproperties() && (get_occlusion_direct() != 0.0f)) || (get_occlusion_reverb() != 0.0f))
        {
            result = set3DOcclusionInternal(get_occlusion_direct(), get_occlusion_reverb(), true);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
#endif

        {
#ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
            result = sound->m_channel->set3DSpread(get_speakerspread());
#else
            result = sound->m_channel->set3DSpread(0.0f);
#endif
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
            {
                return result;
            }

#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
            result = sound->m_channel->set3DPanLevel(get_3dpanlevel());
#else
            result = sound->m_channel->set3DPanLevel(1.0f);
#endif
            if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
            {
                return result;
            }
        }
    }

    {
#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
        int userwet = dBToReverbLevel(get_reverbwetlevel_db());
        int userdry = dBToReverbLevel(get_reverbdrylevel_db());
#else
        int userwet = dBToReverbLevel(0.0f);
        int userdry = dBToReverbLevel(0.0f);
#endif

        FMOD::DSP *dsp = 0;

        if (get_flags() & EVENT_FLAGS_USESDSP && get_exflags() & EVENT_EXFLAGS_EFFECTS_AFFECT_REVERB)
        {            
            channelgroup->getDSPHead(&dsp);    
        }
                  
        if (get_reverbproperties())
        {
            int instance;

            for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
            {
                FMOD_REVERB_CHANNELPROPERTIES prop;

                FMOD_memset(&prop, 0, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
         
                prop.Room            = (int)userwet + get_reverbproperties()[instance].Room;
                prop.Direct          = (int)userdry + get_reverbproperties()[instance].Direct;
                prop.Flags           = get_reverbproperties()[instance].Flags;
                if (!get_reverbproperties()[instance].ConnectionPoint)
                {
                    get_reverbproperties()[instance].ConnectionPoint = (FMOD_DSP *)dsp;
                }
                prop.ConnectionPoint = get_reverbproperties()[instance].ConnectionPoint;

                result = sound->m_channel->setReverbProperties(&prop);
                if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE && result != FMOD_ERR_UNSUPPORTED && result != FMOD_ERR_REVERB_INSTANCE)
                {
                    return result;
                }
            }
        }
        else
        {
            FMOD_REVERB_CHANNELPROPERTIES prop;

            FMOD_memset(&prop, 0, sizeof(FMOD_REVERB_CHANNELPROPERTIES));

            prop.Room   = (int)userwet;
            prop.Direct = (int)userdry;
            prop.Flags  = FMOD_REVERB_CHANNELFLAGS_INSTANCE0 |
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

    EventSound *parentsound = (sound->m_parentsound) ? sound->m_parentsound : sound;

    sound->m_sounddefvolume = sound->m_def->m_sounddef->getVolume();
    if ((sound->m_def->m_sounddef->m_def->getPitchRecalculateMode() == RECALCULATE_ALWAYS) || (parentsound->m_flags & EVENTSOUND_FLAGS_RECALCULATE_PITCH))
    {
        sound->m_sounddefpitch = sound->m_def->m_sounddef->getPitch();
        if (sound->m_def->m_sounddef->m_def->getPitchRecalculateMode() != RECALCULATE_ALWAYS)
        {
            parentsound->m_sounddefpitch = sound->m_sounddefpitch;
        }
        parentsound->m_flags &= ~EVENTSOUND_FLAGS_RECALCULATE_PITCH;
    }
    else
    {
        if (sound->m_def->m_sounddef->m_def->getPitchRecalculateMode() != RECALCULATE_ALWAYS)
        {
            sound->m_sounddefpitch = parentsound->m_sounddefpitch;
        }
    }

    result = m_impl->hasPanEnvelope(sound, &haspanenvelope);
    if (result != FMOD_OK)
    {
        return result;
    }

	result = m_impl->hasSpeakerLevelEnvelope(sound, &hasspeakerlevelenvelope);
	if (result != FMOD_OK)
    {
        return result;
    }

    if (!(haspanenvelope || hasspeakerlevelenvelope))
    {
        result = sound->m_channel->setSpeakerMix(get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                                                 get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],  
                                                 get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER], 
                                                 get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                                                 get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],    
                                                 get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],   
                                                 get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],    
                                                 get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT]);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }
    }

    if (tmpsound && sound->m_stream_time)
    {
        /*
            This stream was virtual - seek it forward to where it should be
        */
        unsigned int len;

        sound->m_stream_time += (elapsed_time * 2);

        FLOG((FMOD_DEBUG_USER_ANDREW, __FILE__, __LINE__, "EventI::playSound", "seek ms %d\n", sound->m_stream_time));

        result = tmpsound->getLength(&len, FMOD_TIMEUNIT_MS);
        if (result != FMOD_OK)
        {
            return result;
        }

        if (sound->m_stream_time >= (int)len)
        {
            sound->m_stream_time = sound->m_stream_time % len;
        }

        result = sound->m_channel->setPosition(sound->m_stream_time, FMOD_TIMEUNIT_MS);
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
        {
            return result;
        }

        sound->m_stream_time = 0;   /* This signifies that the sound was actually played. */
    }
    
#ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
    if (get_dspclockstart().mHi || get_dspclockstart().mLo)
    {
        sound->m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_START, get_dspclockstart().mHi, get_dspclockstart().mLo);
    }
#endif
    

//    sound->m_last_reverbwetlevel_mb = -666;
//    sound->m_last_reverbdrylevel_mb = -666;

    if (!usesoftware)
    {
        sound->m_triggerdelay_timer = sound->m_def->m_sounddef->m_def->calculateTriggerDelay();

        int system_frequency;
        CHECK_RESULT(g_eventsystemi->m_system->getSoftwareFormat(&system_frequency, 0, 0, 0, 0, 0));

        // convert to milliseconds
        sound->m_triggerdelay_timer /= (system_frequency / 1000);
        
        sound->m_flags |= EVENTSOUND_FLAGS_JUST_PLAYED;
    }

    sound->m_flags |= EVENTSOUND_FLAGS_ACTIVE;

    return FMOD_OK;
}


FMOD_RESULT EventI::updateElapsedTime()
{
    EventCategoryI *cat = get_categoryi();

    if (isReallyPaused())
    {
        return FMOD_OK;
    }

    FMOD_UINT64P dspclockMs;
    CHECK_RESULT(getDSPClockMs(&dspclockMs));

	if (get_pitch())
	{
		FMOD_UINT64P pitch;
		
		pitch.mValue = (FMOD_UINT64)(OCTAVES_TO_LINEAR(get_pitch()) * 4294967296.0f);

        FMOD_UINT64P _t;
        _t.mValue = get_dspclockelapsed().mValue + (((dspclockMs.mValue - get_lastdspclock().mValue) >> 32) * pitch.mValue);
		set_dspclockelapsed(_t);
	}
	else
	{
        FMOD_UINT64P _t;
        _t.mValue = get_dspclockelapsed().mValue + (dspclockMs.mValue - get_lastdspclock().mValue);
		set_dspclockelapsed(_t);
	}

    set_lastdspclock(dspclockMs);

    return FMOD_OK;
}


FMOD_RESULT EventI::updateFade(int elapsed_time)
{
#ifdef FMOD_EVENT_SUPPORT_FADE
    EventCategoryI *cat = get_categoryi();

    if (!isReallyPaused())
    {
        /*
            Update fadein/out
        */
        if (get_fadetime())
        {
            set_fadetime(get_fadetime() - elapsed_time);

            if (get_fadetime() <= 0)
            {
                set_fadetime(0);

                if (get_channelgroup())
                {
                    float new_volume = (get_flags() & EVENT_FLAGS_FADINGOUT) ?
                                            0.0f : get_volume() * get_uservolume();
                    CHECK_RESULT(get_channelgroup()->setVolume(new_volume));
                }

                if (get_flags() & EVENT_FLAGS_FADINGOUT)
                {
                    stop(true);
                    return FMOD_OK;
                }
            }
        }
    }

    if (get_fadetime() > 0)
    {
        if (get_channelgroup())
        {
            float oldvolume;
            CHECK_RESULT(get_channelgroup()->getVolume(&oldvolume));

            float newvolume = get_volume() * getFadeVolume() * get_uservolume();

            if(newvolume != oldvolume)
            {
                CHECK_RESULT(get_channelgroup()->setVolume(newvolume));
            }
        }
    }
#endif

    return FMOD_OK;
}


FMOD_RESULT EventI::updateTimeParameters(unsigned int delta)
{
    /*
        AFAIK this will never be called for a parent nowadays? Only actual instances are put into the 
        updatetimeparameters list (not parents) which means we don't need to interate over instances here
        and we don't need special code for iterating over pooled instances. Anyway, for now pooled instances
        must be simple events which means they won't have parameters to be updated.
    */
    if (isParent())
    {
        for (int i=0; i < get_numinstances(); i++)
        {
            if (get_instancearray()[i])
            {
                CHECK_RESULT(get_instancearray()[i]->updateTimeParameters(delta));
            }
        }
    }

    return m_impl->updateTimeParameters(delta);
}


FMOD_RESULT EventI::update()
{
    unsigned int        this_time;
    int                 elapsed_time;

    /*
        Grab a copy of the updateflags - if we use m_flags directly we may get flags being set halfway through
        the update which means only half the stuff will be updated - this way the update may be up to a frame 
        late but it will be complete
    */
    unsigned int updateflags = (get_flags() & EVENT_FLAGS_UPDATE_FLAGS);

    /*
        Reset loading flag - it'll be set again if any sound is still loading
    */
    set_flags(get_flags() & ~EVENT_FLAGS_LOADING);

    if (!(get_flags() & EVENT_FLAGS_PLAYING))
    {
        return FMOD_OK;
    }

    CHECK_RESULT(FMOD_OS_Time_GetMs(&this_time));

    if (!get_last_update_time())
    {
        set_last_update_time(this_time);
    }
    elapsed_time = (int)(this_time - get_last_update_time());
    if (elapsed_time < 0)
    {
        elapsed_time = 0;
    }
    set_last_update_time(this_time);

    if(isSampleAccurate())
    {
        bool has_vel = false;
        CHECK_RESULT(hasRelativeVelocity(&has_vel));

        if(has_vel)
        {
            CHECK_RESULT(m_impl->rescheduleSounds());
        }
    }

    CHECK_RESULT(updateFade(elapsed_time));
    /*
        The event might have been stopped in updateFade if the fadeout just finished. If so,
        exit now and don't do another m_impl->update.
    */
    if (!(get_flags() & EVENT_FLAGS_PLAYING))
    {
        return FMOD_OK;
    }

    /*
        Update event time for EVENT_INFO positionms
    */
    CHECK_RESULT(updateElapsedTime());

    return m_impl->update(elapsed_time, updateflags);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getParameter(const char *name, EventParameter **parameter)
{
    if (!parameter || !name)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *parameter = 0;

    return m_impl->getParameter(name, parameter);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getParameterByIndex(int index, EventParameter **parameter)
{
    if (!parameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *parameter = 0;

    return m_impl->getParameterByIndex(index, parameter);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getNumParameters(int *numparameters)
{
    if (!numparameters)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return m_impl->getNumParameters(numparameters);
}


FMOD_RESULT EventI::connectChannelGroup()
{
    FMOD_RESULT  result;
    EventI      *originalevent = get_original() ? get_original() : this;

    if (originalevent->get_categoryi())
    {
        result = originalevent->get_categoryi()->m_channelgroup->addGroup(get_channelgroup());
        if (result != FMOD_OK)
        {
            return result;
        }
    }
    else
    {
        result = g_eventsystemi->m_mastercategory->m_channelgroup->addGroup(get_channelgroup());
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    /*
        Set volume and pitch again so the "real" values are propagated properly from this group's
        parent through to all it's children
    */
    float randomized_volume = get_volume() * get_uservolume();
#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    if (get_volume_randomization() != 0.0f)
    {  
        randomized_volume *= ((1.0f - get_volume_randomization()) + (get_volume_randomization() * ((float)rand() / (float)RAND_MAX)));
    }
#endif
    result = get_channelgroup()->setVolume(randomized_volume);
    if (result != FMOD_OK)
    {
        return result;
    }

    set_pitch_offset(getPitchRandomDelta());

    result = get_channelgroup()->setPitch(OCTAVES_TO_LINEAR(get_pitch() + get_pitch_offset()));
    if (result != FMOD_OK)
    {
        return result;
    }

    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
FMOD_RESULT EventI::setPitchRandomizationInternal(float value, bool allinstances, FMOD_EVENT_PITCHUNITS units)
{
    EventI *event = this;

    // Convert from specified units
    switch(units)
    {
    case FMOD_EVENT_PITCHUNITS_RAW:
        break;
    case FMOD_EVENT_PITCHUNITS_OCTAVES:
        value = value / PITCH_ENVELOPE_OCTAVE_RANGE;
        break;
    case FMOD_EVENT_PITCHUNITS_SEMITONES:
        value = value / (12 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    case FMOD_EVENT_PITCHUNITS_TONES:
        value = value / (6 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    default:
        break;
    }

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_pitch_randomization(value);
        FOR_ALL_INSTANCES(setPitchRandomizationInternal, value);
    }
    else
    {
        event->set_pitch_randomization(value);
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
FMOD_RESULT EventI::setVolumeRandomizationInternal(float value, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_volume_randomization(value);
        FOR_ALL_INSTANCES(setVolumeRandomizationInternal, value);
    }
    else
    {
        event->set_volume_randomization(value);
    }

    return FMOD_OK;
}
#endif


FMOD_RESULT EventI::setPriorityInternal(int priority, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_priority(priority);
        FOR_ALL_INSTANCES(setPriorityInternal, priority);
    }
    else
    {
        event->set_priority(priority);
    }

    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
FMOD_RESULT EventI::setStealPriorityInternal(int stealpriority, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_stealpriority(stealpriority);
        FOR_ALL_INSTANCES(setStealPriorityInternal, stealpriority);
    }
    else
    {
        event->set_stealpriority(stealpriority);
    }

    return FMOD_OK;
}
#endif


FMOD_RESULT EventI::setFlagsInternal(unsigned int flags, unsigned int exflags, bool allinstances)
{
    FMOD_RESULT  result;
    EventI      *event = this;

    if (!flags && !exflags)
    {
        return FMOD_OK;
    }
    
    flags &= ~EVENT_FLAGS_INSTANCEUNIQUE;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        if (flags)
        {
            event->set_flags(flags | (event->get_flags() & EVENT_FLAGS_INSTANCEUNIQUE));
        }
        if (exflags)
        {
            event->set_exflags(exflags | event->get_exflags());
        }

        for (int i=0; i < event->get_numinstances(); i++)
        {
            if (event->get_instancearray())
            {
                if (event->get_instancearray()[i])
                {
                    result = event->get_instancearray()[i]->setFlagsInternal(flags, exflags, false);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }
                }
            }
        }
    }
    else
    {
        if (flags)
        {
            event->set_flags(flags | (event->get_flags() & EVENT_FLAGS_INSTANCEUNIQUE));
        }
        if (exflags)
        {
            event->set_exflags(exflags | event->get_exflags());
        }
    }

    return FMOD_OK;
}


FMOD_RESULT EventI::setModeInternal(FMOD_MODE mode, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_mode(mode);
        FOR_ALL_INSTANCES(setModeInternal, mode);
    }
    else
    {
        event->set_mode(mode);
        CHECK_RESULT(event->m_impl->setMode());
    }

    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
FMOD_RESULT EventI::set3DPosRandomizationMinInternal(unsigned int radius, bool allinstances)
{
	EventI *event = this;

	if (allinstances)
	{
		if (get_original())
		{
			event = get_original();
		}

		event->set_rndpos_radius_min(radius);
		event->calculatePositionRandomization();
        FOR_ALL_INSTANCES(set3DPosRandomizationMinInternal, radius);
	}
	else
	{
		set_rndpos_radius_min(radius);
		calculatePositionRandomization();
	}

	return FMOD_OK;
}


FMOD_RESULT EventI::set3DPosRandomizationMaxInternal(unsigned int radius, bool allinstances)
{
	EventI *event = this;

	if (allinstances)
	{
		if (get_original())
		{
			event = get_original();
		}

		event->set_rndpos_radius_max(radius);
		event->calculatePositionRandomization();
        FOR_ALL_INSTANCES(set3DPosRandomizationMaxInternal, radius);
	}
	else
	{
		set_rndpos_radius_max(radius);
		calculatePositionRandomization();
	}

	return FMOD_OK;
}
#endif


FMOD_RESULT EventI::setMinMaxDistanceInternal(float min, float max, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        if (!(get_mode() & FMOD_3D_CUSTOMROLLOFF))
        {
            event->set_mindistance(min);
            event->set_maxdistance(max);
        }

        if (event->useInstancePool())
        {
            EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
            int                 numinstances  = pool->get_numinstances();
            EventI            **instancearray = pool->get_instancearray();

            for (int i=0; i < numinstances; i++)
            {
                if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    CHECK_RESULT(instancearray[i]->setMinMaxDistanceInternal(min, max, false));
                }
            }
        }
        else
        {
            for (int i=0; i < event->get_numinstances(); i++)
            {
                if (event->get_instancearray() && event->get_instancearray()[i])
                {
                    CHECK_RESULT(event->get_instancearray()[i]->setMinMaxDistanceInternal(min, max, false));
                }
            }
        }
    }
    else
    {
        if ((get_mode() & FMOD_3D_CUSTOMROLLOFF) && get_original())
        {
            /*
                If this is event has custom rolloff we scale the max range of all distance parameters by the maxdistance passed in
                e.g. distance param max range = 100.0, maxdistance passed in = 2.0, new distance param max range = 200.0
                We only do this for instances, not the original event - we need to keep the original event value as a baseline for our scaling.
                All this allows users to change rolloff maxdistance for custom rolloff the same as for linear/log rolloff.
            */
            event->set_maxdistance(event->get_original()->get_maxdistance() * max);
        }
        else
        {
            event->set_mindistance(min);
            event->set_maxdistance(max);
        }

        CHECK_RESULT(event->m_impl->setMinMaxDistance());
    }

    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_CONES
FMOD_RESULT EventI::set3DConeSettingsInternal(float i_angle, float o_angle, float o_volume, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_cone_inside_angle(i_angle);
        event->set_cone_outside_angle(o_angle);
        event->set_cone_outside_volume(o_volume);

        if (event->useInstancePool())
        {
            EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
            int                 numinstances  = pool->get_numinstances();
            EventI            **instancearray = pool->get_instancearray();

            for (int i=0; i < numinstances; i++)
            {
                if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    CHECK_RESULT(instancearray[i]->set3DConeSettingsInternal(i_angle, o_angle, o_volume, false));
                }
            }
        }
        else
        {
            for (int i=0; i < event->get_numinstances(); i++)
            {
                if (event->get_instancearray() && event->get_instancearray()[i])
                {
                    CHECK_RESULT(event->get_instancearray()[i]->set3DConeSettingsInternal(i_angle, o_angle, o_volume, false));
                }
            }
        }
    }
    else
    {
        event->set_cone_inside_angle(i_angle);
        event->set_cone_outside_angle(o_angle);
        event->set_cone_outside_volume(o_volume);

        CHECK_RESULT(event->m_impl->set3DConeSettings());
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
FMOD_RESULT EventI::set3DDopplerScaleInternal(float value, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_doppler_factor(value);
        FOR_ALL_INSTANCES(set3DDopplerScaleInternal, value);
    }
    else
    {
        event->set_doppler_factor(value);
        CHECK_RESULT(event->m_impl->set3DDopplerScale());
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
FMOD_RESULT EventI::setAutoDistanceFilteringInternal(int value, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_auto_distance_filtering(value != 0);
        FOR_ALL_INSTANCES(setAutoDistanceFilteringInternal, value);
    }
    else
    {
        event->set_auto_distance_filtering(value != 0);
    }

    return FMOD_OK;
}


FMOD_RESULT EventI::setDistanceFilterCenterFrequencyInternal(float value, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_distance_filter_center_freq(value);
        FOR_ALL_INSTANCES(setDistanceFilterCenterFrequencyInternal, value);
    }
    else
    {
        event->set_distance_filter_center_freq(value);
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
FMOD_RESULT EventI::setReverbWetLevelDBInternal(float db, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_reverbwetlevel_db(db);

        FOR_ALL_INSTANCES(setReverbWetLevelDBInternal, db);
    }
    else
    {
        event->set_reverbwetlevel_db(db);
        CHECK_RESULT(event->m_impl->setReverbWetLevelDB());
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
FMOD_RESULT EventI::setReverbDryLevelDBInternal(float db, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_reverbdrylevel_db(db);
        FOR_ALL_INSTANCES(setReverbDryLevelDBInternal, db);
    }
    else
    {
        event->set_reverbdrylevel_db(db);
        CHECK_RESULT(event->m_impl->setReverbDryLevelDB());
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
FMOD_RESULT EventI::setSpeakerSpread(float angle)
{
    return setSpeakerSpreadInternal(angle, false);
}
#endif


#ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
FMOD_RESULT EventI::setSpeakerSpreadInternal(float angle, bool allinstances)
{
    EventI *event = this;

    if (angle > 360.0f)
    {
        angle = 360.0f;
    }
    if (angle < 0.0f)
    {
        angle = 0.0f;
    }

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_speakerspread(angle);
        FOR_ALL_INSTANCES(setSpeakerSpreadInternal, angle);
    }
    else
    {
        event->set_speakerspread(angle);
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
FMOD_RESULT EventI::set3DPanLevel(float level)
{
    return set3DPanLevelInternal(level, false);
}
#endif


#ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
FMOD_RESULT EventI::set3DPanLevelInternal(float level, bool allinstances)
{
    EventI *event = this;

    if (level > 1.0f)
    {
        level = 1.0f;
    }
    if (level < 0.0f)
    {
        level = 0.0f;
    }

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_3dpanlevel(level);
        FOR_ALL_INSTANCES(set3DPanLevelInternal, level);
    }
    else
    {
        event->set_3dpanlevel(level);
    }

    return FMOD_OK;
}
#endif


FMOD_RESULT EventI::setSpeakerMixInternal(float frontleft, float frontright, float center, float lfe, float backleft, float backright, float sideleft, float sideright, bool allinstances)
{
    FMOD_RESULT result;
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT]    = frontleft;
        event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT]   = frontright;
        event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER]  = center;
        event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY] = lfe;
        event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT]     = backleft;
        event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT]    = backright;
        event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT]     = sideleft;
        event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT]    = sideright;
        event->set_flags(event->get_flags() | EVENT_FLAGS_PANMODE_SPEAKERMIX);

        if (event->useInstancePool())
        {
            EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
            int                 numinstances  = pool->get_numinstances();
            EventI            **instancearray = pool->get_instancearray();

            for (int i=0; i < numinstances; i++)
            {
                if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    CHECK_RESULT(instancearray[i]->setSpeakerMixInternal(frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright, false));
                }
            }
        }
        else
        {
            for (int i=0; i < event->get_numinstances(); i++)
            {
                if (event->get_instancearray() && event->get_instancearray()[i])
                {
                    CHECK_RESULT(event->get_instancearray()[i]->setSpeakerMixInternal(frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright, false));
                }
            }
        }
    }
    else
    {
        event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT]    = frontleft;
        event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT]   = frontright;
        event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER]  = center;
        event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY] = lfe;
        event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT]     = backleft;
        event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT]    = backright;
        event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT]     = sideleft;
        event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT]    = sideright;
        event->set_flags(event->get_flags() | EVENT_FLAGS_PANMODE_SPEAKERMIX);

        if (event->get_channelgroup())
        {
            result = event->get_channelgroup()->overrideSpeakerMix(
                         event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                         event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],  
                         event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER], 
                         event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                         event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],    
                         event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],   
                         event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],    
                         event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT]);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_FADE
FMOD_RESULT EventI::setFadeInOutInternal(short int fadein, short int fadeout, bool allinstances)
{
    EventI *event = this;

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        if (event->useInstancePool())
        {
            EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
            int                 numinstances  = pool->get_numinstances();
            EventI            **instancearray = pool->get_instancearray();
            int                 i;

            // make sure no instances are playing
            for (i=0; i < numinstances; i++)
            {
                if (instancearray[i] && (instancearray[i]->get_original() == event)
                    && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE)
                    && (instancearray[i]->get_flags() & EVENT_FLAGS_PLAYING))
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                          "EventI::setFadeInOutInternal",
                          "Attempted to set fade time while an instance is playing"));
                    return FMOD_ERR_UNSUPPORTED;
                }
            }

            for (i=0; i < numinstances; i++)
            {
                if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    CHECK_RESULT(instancearray[i]->setFadeInOutInternal(fadein, fadeout, false));
                }
            }
        }
        else
        {
            int i;

            // make sure no instances are playing
            for (i=0; i < event->get_numinstances(); i++)
            {
                if (event->get_instancearray() && event->get_instancearray()[i]
                    && (event->get_instancearray()[i]->get_flags() & EVENT_FLAGS_PLAYING))
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                          "EventI::setFadeInOutInternal",
                          "Attempted to set fade time while an instance is playing"));
                    return FMOD_ERR_UNSUPPORTED;
                }
            }

            for (i=0; i < event->get_numinstances(); i++)
            {
                if (event->get_instancearray() && event->get_instancearray()[i])
                {
                    CHECK_RESULT(event->get_instancearray()[i]->setFadeInOutInternal(fadein, fadeout, false));
                }
            }
        }

        event->set_fadein(fadein);
        event->set_fadeout(fadeout);
    }
    else
    {
        if (get_flags() & EVENT_FLAGS_PLAYING)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "EventI::setFadeInOutInternal",
                  "Attempted to set fade time while an instance is playing"));
            return FMOD_ERR_UNSUPPORTED;
        }

        event->set_fadein(fadein);
        event->set_fadeout(fadeout);
        event->set_fadetime(0);
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
FMOD_RESULT EventI::set3DOcclusionInternal(float directocclusion, float reverbocclusion, bool forceupdate)
{
    FMOD_RESULT result;

    if ((get_occlusion_direct() == directocclusion) && (get_occlusion_reverb() == reverbocclusion) && !forceupdate)
    {
        return FMOD_OK;
    }

    directocclusion = FMOD_MAX(0, FMOD_MIN(directocclusion, 1));
    reverbocclusion = FMOD_MAX(0, FMOD_MIN(reverbocclusion, 1));

    set_occlusion_direct(directocclusion);
    set_occlusion_reverb(reverbocclusion);

    if (get_channelgroup())
    {
        result = get_channelgroup()->set3DOcclusion(get_occlusion_direct(), get_occlusion_reverb());
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
FMOD_RESULT EventI::setTimeOffsetInternal(float timeoffset, bool allinstances)
{
    EventI *event = this;

    if (timeoffset < 0.0f)
    {
        timeoffset = 0.0f;
    }

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_timeoffset(timeoffset);
        FOR_ALL_INSTANCES(setTimeOffsetInternal, timeoffset);
    }
    else
    {
        event->set_timeoffset(timeoffset);
    }

    return FMOD_OK;
}
#endif


#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
FMOD_RESULT EventI::setSpawnIntensityInternal(float spawn_intensity, bool allinstances)
{
    EventI *event = this;

    if (spawn_intensity < 0.0f)
    {
        spawn_intensity = 0.0f;
    }

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        CHECK_RESULT(event->setSpawnIntensityInternal(spawn_intensity, false));
        FOR_ALL_INSTANCES(setSpawnIntensityInternal, spawn_intensity);
    }
    else
    {
        event->set_spawn_intensity(spawn_intensity);
        event->set_spawn_intensity_final(event->getRandomSpawnIntensity());
    }

    return FMOD_OK;
}


FMOD_RESULT EventI::setSpawnIntensityRandomizationInternal(float spawn_intensity_randomization, bool allinstances)
{
    EventI *event = this;

    if (spawn_intensity_randomization < 0.0f)
    {
        spawn_intensity_randomization = 0.0f;
    }

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_spawn_intensity_randomization(spawn_intensity_randomization);
        FOR_ALL_INSTANCES(setSpawnIntensityRandomizationInternal, spawn_intensity_randomization);
    }
    else
    {
        event->set_spawn_intensity_randomization(spawn_intensity_randomization);
    }

    return FMOD_OK;
}
#endif


FMOD_RESULT EventI::setWiiControllerSpeakerInternal(int controllerspeaker, bool allinstances)
{
    EventI *event = this;

#if defined(PLATFORM_WII)

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        if (controllerspeaker == FMOD_WII_CONTROLLER_NONE)
        {
            event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_ENABLED);
            event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK);
        }
        else
        {
            event->set_exflags(event->get_exflags() | EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_ENABLED);
            event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK);
            event->set_exflags(event->get_exflags() | (controllerspeaker << EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_SHIFT));
        }

        FOR_ALL_INSTANCES(setWiiControllerSpeakerInternal, controllerspeaker);
    }
    else
    {
        if (controllerspeaker == -1)
        {
            event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK);
            event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_ENABLED);
        }
        else
        {
            event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK);
            event->set_exflags(event->get_exflags() | (controllerspeaker << EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_SHIFT));
            event->set_exflags(event->get_exflags() | EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_ENABLED);
        }
    }

#elif defined(PLATFORM_WIIU)

    if (allinstances && get_original())
    {
        event = get_original();
    }

    event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK);
    event->set_exflags(event->get_exflags() | ((controllerspeaker << EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_SHIFT) & EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK));

    if (allinstances)
    {
        FOR_ALL_INSTANCES(setWiiControllerSpeakerInternal, controllerspeaker);
    }

#endif

    return FMOD_OK;
}


FMOD_RESULT EventI::getInstancesActive(int *instancesactive)
{
    FMOD_EVENT_STATE  openstate;
    EventI           *event  = get_original() ? get_original() : this;
    int               active = 0;

    if (!instancesactive)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *instancesactive = 0;

    if (event->useInstancePool())
    {
        EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
        int                 numinstances  = pool->get_numinstances();
        EventI            **instancearray = pool->get_instancearray();

        for (int i=0; i < numinstances; i++)
        {
            if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
            {
                CHECK_RESULT(instancearray[i]->getState(&openstate));

                if (openstate & FMOD_EVENT_STATE_PLAYING)
                {
                    active++;
                }
            }
        }
    }
    else
    {
        if (event->get_instancearray())
        {
            for (int i=0; i < event->get_numinstances(); i++)
            {
                if (event->get_instancearray()[i])
                {
                    CHECK_RESULT(event->get_instancearray()[i]->getState(&openstate));

                    if (openstate & FMOD_EVENT_STATE_PLAYING)
                    {
                        active++;
                    }
                }
            }
        }
    }

    *instancesactive = active;

    return FMOD_OK;
}


float EventI::getFadeVolume()
{
#ifdef FMOD_EVENT_SUPPORT_FADE
    float fadevolume;
    float fadetime = (get_fadetime() < 0) ? 0.0f : (float)get_fadetime();

    if (get_flags() & EVENT_FLAGS_FADINGOUT)
    {
        fadevolume = fadetime / (float)get_fadeout();
    }
    else if (get_flags() & EVENT_FLAGS_FADINGIN)
    {
        fadevolume = 1.0f - (fadetime / (float)get_fadein());
        fadevolume = 1.0f - (fadetime / (float)get_fadein());
    }
    else
    {
        fadevolume = 1.0f;
    }

    return fadevolume;
#else
    return 1.0f;
#endif
}


FMOD_RESULT EventI::estimateAudibility(float *volume)
{
	if(volume == 0)
	{
		return FMOD_ERR_INVALID_PARAM;
	}

	float tmpVol = 0;
	FMOD_RESULT result;

    result = m_impl->estimateAudibility(&tmpVol);
    if (result != FMOD_OK)
    {
        return result;
    }

	/* get 3D attenuated volume if necessary */
	if(!(get_mode() & FMOD_2D))
	{
		float vol3d;

		result = estimate3DVolume(&vol3d);
		if(result != FMOD_OK)
		{
			return result;
		}

		tmpVol *= vol3d;
	}

    if (get_categoryi() && get_categoryi()->m_channelgroup)
    {
        tmpVol *= ((ChannelGroupI *)(get_categoryi()->m_channelgroup))->mRealVolume;     // Use mRealVolume to get the final "mixed" volume of all categories
    }

	*volume = tmpVol * get_volume() * get_uservolume();

	return FMOD_OK;
}

int EventI::rolloffCurve() const
{
    return get_mode() & FMOD_3D_ROLLOFF_MASK;
}

void EventI::setRolloffCurve( int flag )
{
    set_mode((get_mode() & ~FMOD_3D_ROLLOFF_MASK) | (flag & FMOD_3D_ROLLOFF_MASK));
}

float EventI::scaledRolloffDistance( float distance ) const
{
    float rolloffScale;
	g_eventsystemi->m_system->get3DSettings(0, 0, &rolloffScale);

    return (distance > get_mindistance()) && (rolloffScale != 1.0f) ? 
        (distance - get_mindistance()) * rolloffScale + get_mindistance() : distance;
}

float EventI::distanceAttenuation( float distance ) const
{
	if(distance <= get_mindistance()) 
	{
        return 1.0f;
	}
	else if(distance > get_maxdistance())
	{
		distance = get_maxdistance();
	}

    switch(rolloffCurve())
    {
    case FMOD_3D_LINEARROLLOFF:
    case FMOD_3D_LINEARSQUAREROLLOFF:
        {
            float gain = (get_mindistance() < get_maxdistance()) ? (get_maxdistance() - distance) / (get_maxdistance() - get_mindistance()) : 1.0f;
            return (rolloffCurve() == FMOD_3D_LINEARROLLOFF) ? gain : gain * gain;
        }

    case FMOD_3D_INVERSEROLLOFF:
        return (distance > 0.0f) ? get_mindistance() / scaledRolloffDistance(distance) : 1.0f; 
    }

    return 1.0f;
}

FMOD_RESULT EventI::estimate3DVolume(float *volume)
{
	FMOD_RESULT      result;
	int              numlisteners;
	float            smallestdistance;
	float            vol3d = 1.0f, conevol = 1.0f, geomvol = 1.0f;

	if (volume == 0)
	{
		return FMOD_ERR_INVALID_PARAM;
	}

	result = g_eventsystemi->m_system->get3DNumListeners(&numlisteners);
	if (result != FMOD_OK)
	{
		return result;
	}

	smallestdistance = 999999999.0f;

	for (int count = 0; count < numlisteners; count++)
	{
		FMOD_VECTOR currdiff, listenerpos, listenervel;
		float       distance, distancescale, rolloffscale;

		result = g_eventsystemi->m_system->get3DListenerAttributes(count, &listenerpos, &listenervel, 0, 0);
		if (result != FMOD_OK)
		{
			return result;
		}

		result = g_eventsystemi->m_system->get3DSettings(0, &distancescale, &rolloffscale);
		if (result != FMOD_OK)
		{
			return result;
		}

		/*
		    Distance between emitter and listener this frame 
		*/
		if (get_mode() & FMOD_3D_HEADRELATIVE)
		{
            FMOD_memcpy(&currdiff, get_pos(), sizeof(FMOD_VECTOR));
		}
		else
		{
			FMOD_Vector_Subtract(get_pos(), &listenerpos, &currdiff);
		}

		distance = (float)FMOD_Vector_GetLengthFast(&currdiff);

		/*
		    VOLUME ATTENUATION
		*/
		if (distance < smallestdistance)
		{
			smallestdistance = distance;

            vol3d = distanceAttenuation(distance);

#ifdef FMOD_EVENT_SUPPORT_CONES
			/*
			Cone calculation.
			*/
			if (get_cone_outside_angle() < 360.0f || get_cone_inside_angle() < 360.0f)
			{     
				float angle;

				if (distance <= 0)
				{
					angle = 0;
				}
				else
				{
					float scale = 1.0f / distance;
					/*
					Normalize
					*/
					FMOD_Vector_Scale(&currdiff, scale, &currdiff);

					angle = -FMOD_Vector_DotProduct(&currdiff, get_orientation());
					angle = angle < -1.0f ? -1.0f : angle > 1.0f ? 1.0f : angle;    /* clamp just in case */
					angle = (1.0f - angle) * 180.0f;
				}

				if (angle < get_cone_inside_angle())
				{
					conevol = 1.0f;
				}
				else if (angle < get_cone_outside_angle())
				{
					float f;
					f = (angle - get_cone_inside_angle()) / (get_cone_outside_angle() - get_cone_inside_angle());
					conevol = (get_cone_outside_volume() * f) + (1.0f * (1.0f -f));
				}
				else
				{
					conevol = get_cone_outside_volume();
				}
			}
#endif

#ifdef FMOD_SUPPORT_GEOMETRY
            /*
                Geometry occlusion
            */
            {
                System *system = g_eventsystemi->m_system;
                float direct_occlusion;
                FMOD_VECTOR eventpos;

		        if (get_mode() & FMOD_3D_HEADRELATIVE)
		        {
                    FMOD_Vector_Add(get_pos(), &listenerpos, &eventpos);
		        }
		        else
		        {
                    FMOD_Vector_Copy(get_pos(), &eventpos);
		        }

                CHECK_RESULT(system->getGeometryOcclusion(&listenerpos, &eventpos,
                                                          &direct_occlusion, 0));

                geomvol = 1.0f - direct_occlusion;
            }
#endif //FMOD_SUPPORT_GEOMETRY
		}
	}

    vol3d *= conevol;
    vol3d *= geomvol;
#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
    vol3d *= (1.0f - get_occlusion_direct());
#endif

	*volume = vol3d;

	return FMOD_OK;
}


void EventI::calculatePositionRandomization()
{
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
    *get_rndpos() = FMOD_Random_Vector(static_cast<float>(get_rndpos_radius_min()),
                                       static_cast<float>(get_rndpos_radius_max()));
#endif
}


float EventI::getPitchRandomDelta()
{
#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    if (get_pitch_randomization() != 0.0f)
    {
        float pitch_delta = get_pitch_randomization() * (2.0f * (float)rand() / (float)RAND_MAX);

        // snap to tone or semitone boundaries
        switch(get_flags() & EVENT_FLAGS_PITCHRANDUNITS_MASK)
        {
        case EVENT_FLAGS_PITCHRANDUNITS_SEMITONES:
            {
                float range = 12.0f * PITCH_ENVELOPE_OCTAVE_RANGE;
                pitch_delta = ((int)(pitch_delta * range + 0.5f)) / range;
                break;
            }
        case EVENT_FLAGS_PITCHRANDUNITS_TONES:
            {
                float range = 6.0f * PITCH_ENVELOPE_OCTAVE_RANGE;
                pitch_delta = ((int)(pitch_delta * range + 0.5f)) / range;
                break;
            }
        case EVENT_FLAGS_PITCHRANDUNITS_OCTAVES:
        default:
            break;
        }

        return pitch_delta - get_pitch_randomization();
    }
    else
#endif
    {
        return 0;
    }
}


FMOD_RESULT EventI::getPitchRandomization(float *value, FMOD_EVENT_PITCHUNITS units)
{
    if (!value)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    *value = get_pitch_randomization();

    // Convert to specified units
    switch(units)
    {
    case FMOD_EVENT_PITCHUNITS_RAW:
        break;
    case FMOD_EVENT_PITCHUNITS_OCTAVES:
        *value = *value * PITCH_ENVELOPE_OCTAVE_RANGE;
        break;
    case FMOD_EVENT_PITCHUNITS_SEMITONES:
        *value = *value * (12 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    case FMOD_EVENT_PITCHUNITS_TONES:
        *value = *value * (6 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    default:
        break;
    }
#else
    *value = 0.0f;
#endif

    return FMOD_OK;
}


#ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
float EventI::getRandomSpawnIntensity()
{
    float spawn_intensity = get_spawn_intensity();

    if (get_spawn_intensity_randomization() != 0.0f)
    {
        /* scale by a value in the range:
           [1/(spawn_intensity_randomization + 1), (spawn_intensity_randomization + 1)]
        */
        float exponent = (2.0f * (float)rand() / (float)RAND_MAX) - 1.0f;

        spawn_intensity *= FMOD_POW(get_spawn_intensity_randomization() + 1.0f, exponent);
    }

    spawn_intensity = FMOD_MAX(spawn_intensity, 0);

    return spawn_intensity;
}
#endif


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getProperty(const char *propertyname, void *value, bool this_instance)
{
    EventI *event = this_instance ? this : (get_original() ? get_original() : this);

    if (!propertyname || !value)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return event->m_impl->getProperty(propertyname, value);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getPropertyByIndex(int propertyindex, void *value, bool this_instance)
{
    EventI *event = this_instance ? this : (get_original() ? get_original() : this);

    if ((propertyindex < 0) || !value)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    switch (propertyindex)
    {
        case FMOD_EVENTPROPERTY_NAME :
            *((char **)value) = event->get_name();
            break;

        case FMOD_EVENTPROPERTY_VOLUME :
            *((float *)value) = event->get_volume();
            break;

        case FMOD_EVENTPROPERTY_PITCH :
            *((float *)value) = event->get_pitch();
            break;

        case FMOD_EVENTPROPERTY_PITCH_OCTAVES :
            CHECK_RESULT(event->getPitch((float *)value, FMOD_EVENT_PITCHUNITS_OCTAVES));
            break;

        case FMOD_EVENTPROPERTY_PITCH_SEMITONES :
            CHECK_RESULT(event->getPitch((float *)value, FMOD_EVENT_PITCHUNITS_SEMITONES));
            break;

        case FMOD_EVENTPROPERTY_PITCH_TONES :
            CHECK_RESULT(event->getPitch((float *)value, FMOD_EVENT_PITCHUNITS_TONES));
            break;

        case FMOD_EVENTPROPERTY_PITCHRANDOMIZATION :
            #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
            *((float *)value) = event->get_pitch_randomization();
            #else
            *((float *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_PITCHRANDOMIZATION_OCTAVES :
            CHECK_RESULT(event->getPitchRandomization((float *)value, FMOD_EVENT_PITCHUNITS_OCTAVES));
            break;

        case FMOD_EVENTPROPERTY_PITCHRANDOMIZATION_SEMITONES :
            CHECK_RESULT(event->getPitchRandomization((float *)value, FMOD_EVENT_PITCHUNITS_SEMITONES));
            break;

        case FMOD_EVENTPROPERTY_PITCHRANDOMIZATION_TONES :
            CHECK_RESULT(event->getPitchRandomization((float *)value, FMOD_EVENT_PITCHUNITS_TONES));
            break;

        case FMOD_EVENTPROPERTY_VOLUMERANDOMIZATION :
            #ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
            *((float *)value) = event->get_volume_randomization();
            #else
            *((float *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_PRIORITY :
            *((int *)value) = event->get_priority();
            break;

        case FMOD_EVENTPROPERTY_MAX_PLAYBACKS :
            *((int *)value) = event->get_original() ? event->get_original()->get_numinstances() : event->get_numinstances();
            break;

        case FMOD_EVENTPROPERTY_MAX_PLAYBACKS_BEHAVIOR :
            if (event->get_flags() & EVENT_FLAGS_STEALOLDEST)
            {
                *((int *)value) = 1;
            }
            else if (event->get_flags() & EVENT_FLAGS_STEALNEWEST)
            {
                *((int *)value) = 2;
            }
            else if (event->get_flags() & EVENT_FLAGS_STEALQUIETEST)
            {
                *((int *)value) = 3;
            }
            else if (event->get_flags() & EVENT_FLAGS_STEALFAIL)
            {
                *((int *)value) = 4;
            }            
			else if (event->get_flags() & EVENT_FLAGS_STEALFAILIFQUIETEST)
			{
                *((int *)value) = 5;
			}
            else
            {
                *((int *)value) = 1;
            }            
            break;

        case FMOD_EVENTPROPERTY_STEAL_PRIORITY :
            #ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
            *((int *)value) = event->get_stealpriority();
            #else
            *((int *)value) = 0;
            #endif
            break;

        case FMOD_EVENTPROPERTY_MODE :
            *((unsigned int *)value) = event->get_mode() & (FMOD_2D | FMOD_3D);
            break;

        case FMOD_EVENTPROPERTY_3D_IGNORE_GEOMETRY :
            *((int *)value) = ((event->get_mode() & FMOD_3D_IGNOREGEOMETRY) != 0);
            break;

        case FMOD_EVENTPROPERTY_3D_ROLLOFF :
            *((unsigned int *)value) = event->rolloffCurve();
            break;

        case FMOD_EVENTPROPERTY_3D_MINDISTANCE :
            *((float *)value) = event->get_mindistance();
            break;

        case FMOD_EVENTPROPERTY_3D_MAXDISTANCE :
            *((float *)value) = event->get_maxdistance();
            break;

        case FMOD_EVENTPROPERTY_3D_POSITION :
            *((unsigned int *)value) = event->get_mode() & (FMOD_3D_HEADRELATIVE | FMOD_3D_WORLDRELATIVE);
            break;

		case FMOD_EVENTPROPERTY_3D_POSRANDOMIZATION_MIN:
            #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
			*((unsigned int *)value) = event->get_rndpos_radius_min();
            #else
			*((unsigned int *)value) = 0;
            #endif
            break;

		case FMOD_EVENTPROPERTY_3D_POSRANDOMIZATION_MAX:
            #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
			*((unsigned int *)value) = event->get_rndpos_radius_max();
            #else
			*((unsigned int *)value) = 0;
            #endif
            break;

        case FMOD_EVENTPROPERTY_3D_CONEINSIDEANGLE:   /* Type : float     - Event cone inside angle.  0 to 360. */
            #ifdef FMOD_EVENT_SUPPORT_CONES
            *((float *)value) = event->get_cone_inside_angle();
            #else
            *((float *)value) = 360.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_3D_CONEOUTSIDEANGLE:  /* Type : float     - Event cone outside angle.  0 to 360. */
            #ifdef FMOD_EVENT_SUPPORT_CONES
            *((float *)value) = event->get_cone_outside_angle();
            #else
            *((float *)value) = 360.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_3D_CONEOUTSIDEVOLUME: /* Type : float     - Event cone outside volume.  0 to 1.0f. */
            #ifdef FMOD_EVENT_SUPPORT_CONES
            *((float *)value) = event->get_cone_outside_volume();
            #else
            *((float *)value) = 1.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_3D_DOPPLERSCALE:      /* Type : float     - Event cone outside volume.  0 to 1.0f. */
            #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
            *((float *)value) = event->get_doppler_factor();
            #else
            *((float *)value) = 1.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_3D_SPEAKERSPREAD:     /* Type : float     - Angle of spread for stereo/mutlichannel source. 0 to 360. */
            #ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
            *((float *)value) = event->get_speakerspread();
            #else
            *((float *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_3D_PANLEVEL:          /* Type : float     - 0 = sound pans according to speaker levels, 1 = sound pans according to 3D position. */
            #ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
            *((float *)value) = event->get_3dpanlevel();
            #else
            *((float *)value) = 1.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_3D_AUTO_DISTANCE_FILTERING: /* Type : int */
            #ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
            *((int *)value) = event->get_auto_distance_filtering();
            #else
            *((int *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_3D_AUTO_DISTANCE_CENTER_FREQ: /* Type : float */
            #ifdef FMOD_EVENT_SUPPORT_DISTANCE_FILTER
            *((float *)value) = event->get_distance_filter_center_freq();
            #else
            *((float *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_SPEAKER_L:            /* Type : float     - 2D event volume for front left speaker. */
            *((float *)value) = event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT];
            break;

        case FMOD_EVENTPROPERTY_SPEAKER_C:            /* Type : float     - 2D event volume for front left speaker. */
            *((float *)value) = event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER];
            break;

        case FMOD_EVENTPROPERTY_SPEAKER_R:            /* Type : float     - 2D event volume for front left speaker. */
            *((float *)value) = event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT];
            break;

        case FMOD_EVENTPROPERTY_SPEAKER_LS:           /* Type : float     - 2D event volume for front left speaker. */
            *((float *)value) = event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT];
            break;

        case FMOD_EVENTPROPERTY_SPEAKER_RS:           /* Type : float     - 2D event volume for front left speaker. */
            *((float *)value) = event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT];
            break;

        case FMOD_EVENTPROPERTY_SPEAKER_LR:           /* Type : float     - 2D event volume for front left speaker. */
            *((float *)value) = event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT];
            break;

        case FMOD_EVENTPROPERTY_SPEAKER_RR:           /* Type : float     - 2D event volume for front left speaker. */
            *((float *)value) = event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT];
            break;

        case FMOD_EVENTPROPERTY_SPEAKER_LFE:          /* Type : float     - 2D event volume for front left speaker. */
            *((float *)value) = event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY];
            break;

        case FMOD_EVENTPROPERTY_REVERBWETLEVEL:          /* Type : float     - Event reverb level.  0 to 1.0f. */
            #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
            *((float *)value) = event->get_reverbwetlevel_db();
            #else
            *((float *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_REVERBDRYLEVEL:          /* Type : float     - Event dry level.  0 to 1.0f. */
            #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
            *((float *)value) = event->get_reverbdrylevel_db();
            #else
            *((float *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_ONESHOT :             /* Type : int       - Oneshot event - stops when no channels playing */
            *((int *)value) = event->get_flags() & EVENT_FLAGS_ONESHOT ? 1 : 0;
            break;

        case FMOD_EVENTPROPERTY_FADEIN :              /* Type : int       - Time in milliseconds over which to fade this event in when programmer starts it. 0 = no fade in. */
            #ifdef FMOD_EVENT_SUPPORT_FADE
            *((int *)value) = event->get_fadein();
            #else
            *((int *)value) = 0;
            #endif
            break;

        case FMOD_EVENTPROPERTY_FADEOUT :             /* Type : int       - Time in milliseconds over which to fade this event out when programmer stops it. 0 = no fade out. */
            #ifdef FMOD_EVENT_SUPPORT_FADE
            *((int *)value) = event->get_fadeout();
            #else
            *((int *)value) = 0;
            #endif
            break;

        case FMOD_EVENTPROPERTY_TIMEOFFSET :           /* Type : float     - Event time offset in seconds (0 to 60.0f) */
            #ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
            *((float *)value) = event->get_timeoffset();
            #else
            *((float *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_SPAWNINTENSITY :       /* Type : float     - Multiplier for spawn frequency of all sounds in this event. */
            #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
            *((float *)value) = event->get_spawn_intensity();
            #else
            *((float *)value) = 1.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_SPAWNINTENSITY_RANDOMIZATION :       /* Type : float     - Random deviation in spawn intensity of event. */
            #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
            *((float *)value) = event->get_spawn_intensity_randomization();
            #else
            *((float *)value) = 0.0f;
            #endif
            break;

        case FMOD_EVENTPROPERTY_WII_CONTROLLERSPEAKERS : /* Type : int       - Wii/WiiU only. Use FMOD_WII_CONTROLLER or FMOD_WIIU_CONTROLLER flags to specify a Wii controller(s) speaker to play this event on. */
#if defined(PLATFORM_WII)
            *((int *)value) = (event->get_exflags() & EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_ENABLED) ? (int)((event->get_exflags() & EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK) >> EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_SHIFT) : 88;
#elif defined(PLATFORM_WIIU)
            *((int *)value) = (int)((event->get_exflags() & EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_MASK) >> EVENT_EXFLAGS_WII_CONTROLLERSPEAKER_SHIFT);
#endif
            break;

		case FMOD_EVENTPROPERTY_EVENTTYPE :
            {
                if (event->get_exflags() & EVENT_EXFLAGS_TYPE_SIMPLE)
                {
                    *((int *)value) = 0;
                }
                else
                {
                    *((int *)value) = 1;
                }
            }
            break;

		case FMOD_EVENTPROPERTY_EFFECTS_AFFECT_REVERB :
            {
                if (event->get_exflags() & EVENT_EXFLAGS_EFFECTS_AFFECT_REVERB)
                {
                    *((int *)value) = 0;
                }
                else
                {
                    *((int *)value) = 1;
                }
            }
            break;

        case FMOD_EVENTPROPERTY_WILL_TERMINATE:
            CHECK_RESULT(event->get_impl()->willTerminate((int*)value));
            break;
        case FMOD_EVENTPROPERTY_DSPCLOCKSTART_HI:
            #ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
            *((unsigned int *)value) = event->get_dspclockstart().mHi;
            #else
            *((unsigned int *)value) = 0;
            #endif
            break;
        case FMOD_EVENTPROPERTY_DSPCLOCKSTART_LO:
            #ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
            *((unsigned int *)value) = event->get_dspclockstart().mLo;
            #else
            *((unsigned int *)value) = 0;
            #endif
            break;

        default :
            CHECK_RESULT(event->m_impl->getPropertyByIndex(propertyindex, value));
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setProperty(const char *propertyname, void *value, bool this_instance)
{
    EventI *event = this_instance ? this : (get_original() ? get_original() : this);

    if (!propertyname || !value)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return event->m_impl->setProperty(propertyname, value);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setPropertyByIndex(int propertyindex, void *value, bool this_instance)
{
    EventI *event = this_instance ? this : (get_original() ? get_original() : this);

    if ((propertyindex < 0) || !value)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    switch (propertyindex)
    {
        case FMOD_EVENTPROPERTY_NAME :
            return FMOD_ERR_UNIMPLEMENTED;

        case FMOD_EVENTPROPERTY_VOLUME :
            return event->setVolumeInternal(*((float *)value), !this_instance);

        case FMOD_EVENTPROPERTY_PITCH :
            return event->setPitchInternal(*((float *)value), !this_instance);

        case FMOD_EVENTPROPERTY_PITCH_OCTAVES :
            return event->setPitchInternal(*((float *)value), !this_instance, FMOD_EVENT_PITCHUNITS_OCTAVES);

        case FMOD_EVENTPROPERTY_PITCH_SEMITONES :
            return event->setPitchInternal(*((float *)value), !this_instance, FMOD_EVENT_PITCHUNITS_SEMITONES);

        case FMOD_EVENTPROPERTY_PITCH_TONES :
            return event->setPitchInternal(*((float *)value), !this_instance, FMOD_EVENT_PITCHUNITS_TONES);

        case FMOD_EVENTPROPERTY_PITCHRANDOMIZATION :
            #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
            return event->setPitchRandomizationInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_PITCHRANDOMIZATION_OCTAVES :
            #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
            return event->setPitchRandomizationInternal(*((float *)value), !this_instance, FMOD_EVENT_PITCHUNITS_OCTAVES);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_PITCHRANDOMIZATION_SEMITONES :
            #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
            return event->setPitchRandomizationInternal(*((float *)value), !this_instance, FMOD_EVENT_PITCHUNITS_SEMITONES);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_PITCHRANDOMIZATION_TONES :
            #ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
            return event->setPitchRandomizationInternal(*((float *)value), !this_instance, FMOD_EVENT_PITCHUNITS_TONES);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_VOLUMERANDOMIZATION :
            #ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
            return event->setVolumeRandomizationInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_PRIORITY :
            return event->setPriorityInternal(*((int *)value), !this_instance);

        case FMOD_EVENTPROPERTY_MAX_PLAYBACKS :
            return FMOD_ERR_UNIMPLEMENTED;

        case FMOD_EVENTPROPERTY_MAX_PLAYBACKS_BEHAVIOR :
        {
			event->set_flags(event->get_flags() & ~(EVENT_FLAGS_STEALOLDEST | EVENT_FLAGS_STEALNEWEST | EVENT_FLAGS_STEALQUIETEST | EVENT_FLAGS_STEALFAIL | EVENT_FLAGS_STEALFAILIFQUIETEST));

            switch (*((int *)value))
            {
                case 1 :
                    event->set_flags(event->get_flags() | EVENT_FLAGS_STEALOLDEST);
                    break;

                case 2 :
                    event->set_flags(event->get_flags() | EVENT_FLAGS_STEALNEWEST);
                    break;

                case 3 :
                    event->set_flags(event->get_flags() | EVENT_FLAGS_STEALQUIETEST);
                    break;

                case 4 :
                    event->set_flags(event->get_flags() | EVENT_FLAGS_STEALFAIL);
                    break;

				case 5:
					event->set_flags(event->get_flags() | EVENT_FLAGS_STEALFAILIFQUIETEST);
					break;

                default :
                    event->set_flags(event->get_flags() | EVENT_FLAGS_STEALOLDEST);
                    break;
            }

            return event->setFlagsInternal(event->get_flags(), 0, !this_instance);
        }

        case FMOD_EVENTPROPERTY_STEAL_PRIORITY :
            #ifdef FMOD_EVENT_SUPPORT_STEALPRIORITY
            return event->setStealPriorityInternal(*((int *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_MODE :
        {
            FMOD_MODE m = *((FMOD_MODE *)value);
            
            event->set_mode(event->get_mode() & ~(FMOD_2D | FMOD_3D));
            event->set_mode(event->get_mode() | (m & (FMOD_2D | FMOD_3D)));

            return event->setModeInternal(event->get_mode(), !this_instance);
        }

        case FMOD_EVENTPROPERTY_3D_IGNORE_GEOMETRY :
        {
            FMOD_MODE m = event->get_mode();
            m = (*((int *)value)) ? m | FMOD_3D_IGNOREGEOMETRY : m & ~FMOD_3D_IGNOREGEOMETRY;

            return event->setModeInternal(m, !this_instance);
        }

        case FMOD_EVENTPROPERTY_3D_ROLLOFF :
        {
            event->setRolloffCurve(*((FMOD_MODE *)value));

            return event->setModeInternal(event->get_mode(), !this_instance);
        }

        case FMOD_EVENTPROPERTY_3D_MINDISTANCE :
            return setMinMaxDistanceInternal(*((float *)value), event->get_maxdistance(), !this_instance);

        case FMOD_EVENTPROPERTY_3D_MAXDISTANCE :
            return setMinMaxDistanceInternal(event->get_mindistance(), *((float *)value), !this_instance);

        case FMOD_EVENTPROPERTY_3D_AUTO_DISTANCE_FILTERING :
            event->setAutoDistanceFilteringInternal(*((int *)value), !this_instance);
            return FMOD_OK;

        case FMOD_EVENTPROPERTY_3D_AUTO_DISTANCE_CENTER_FREQ :
            event->setDistanceFilterCenterFrequencyInternal(*((float *)value), !this_instance);
            return FMOD_OK;

        case FMOD_EVENTPROPERTY_3D_POSITION :
        {
            FMOD_MODE m = *((FMOD_MODE *)value);
            
            event->set_mode(event->get_mode() & ~(FMOD_3D_HEADRELATIVE | FMOD_3D_WORLDRELATIVE));
            event->set_mode(event->get_mode() | (m & (FMOD_3D_HEADRELATIVE | FMOD_3D_WORLDRELATIVE)));

            return event->setModeInternal(event->get_mode(), !this_instance);
        }

		case FMOD_EVENTPROPERTY_3D_POSRANDOMIZATION_MIN :
            #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
			return set3DPosRandomizationMinInternal(*((unsigned int *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

		case FMOD_EVENTPROPERTY_3D_POSRANDOMIZATION_MAX :
            #ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
			return set3DPosRandomizationMaxInternal(*((unsigned int *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_3D_CONEINSIDEANGLE :
            #ifdef FMOD_EVENT_SUPPORT_CONES
            return set3DConeSettingsInternal(*((float *)value), event->get_cone_outside_angle(), event->get_cone_outside_volume(), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_3D_CONEOUTSIDEANGLE :
            #ifdef FMOD_EVENT_SUPPORT_CONES
            return set3DConeSettingsInternal(event->get_cone_inside_angle(), *((float *)value), event->get_cone_outside_volume(), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_3D_CONEOUTSIDEVOLUME :
            #ifdef FMOD_EVENT_SUPPORT_CONES
            return set3DConeSettingsInternal(event->get_cone_inside_angle(), event->get_cone_outside_angle(), *((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_3D_DOPPLERSCALE :
            #ifdef FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
            return event->set3DDopplerScaleInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_3D_SPEAKERSPREAD :
            #ifdef FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
            return event->setSpeakerSpreadInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_3D_PANLEVEL :
            #ifdef FMOD_EVENT_SUPPORT_PAN_LEVEL
            return event->set3DPanLevelInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_SPEAKER_L :
            return event->setSpeakerMixInternal(*((float *)value),
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER],
                                                event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT],
                                                !this_instance);

        case FMOD_EVENTPROPERTY_SPEAKER_C :
            return event->setSpeakerMixInternal(event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],
                                                *((float *)value),
                                                event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT],
                                                !this_instance);

        case FMOD_EVENTPROPERTY_SPEAKER_R :
            return event->setSpeakerMixInternal(event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                                                *((float *)value),
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER],
                                                event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT],
                                                !this_instance);

        case FMOD_EVENTPROPERTY_SPEAKER_LS :
            return event->setSpeakerMixInternal(event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER],
                                                event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],
                                                *((float *)value),
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT],
                                                !this_instance);

        case FMOD_EVENTPROPERTY_SPEAKER_RS :
            return event->setSpeakerMixInternal(event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER],
                                                event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],
                                                *((float *)value),
                                                !this_instance);

        case FMOD_EVENTPROPERTY_SPEAKER_LR :
            return event->setSpeakerMixInternal(event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER],
                                                event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                                                *((float *)value),
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT],
                                                !this_instance);

        case FMOD_EVENTPROPERTY_SPEAKER_RR :
            return event->setSpeakerMixInternal(event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER],
                                                event->get_speakerlevels()[FMOD_SPEAKER_LOW_FREQUENCY],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],
                                                *((float *)value),
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT],
                                                !this_instance);

        case FMOD_EVENTPROPERTY_SPEAKER_LFE :
            return event->setSpeakerMixInternal(event->get_speakerlevels()[FMOD_SPEAKER_FRONT_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_FRONT_CENTER],
                                                *((float *)value),
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_BACK_RIGHT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_LEFT],
                                                event->get_speakerlevels()[FMOD_SPEAKER_SIDE_RIGHT],
                                                !this_instance);

        case FMOD_EVENTPROPERTY_REVERBWETLEVEL :
            #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
            return event->setReverbWetLevelDBInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_ONESHOT :
            if (*((int *)value))
            {
                event->set_flags(event->get_flags() | EVENT_FLAGS_ONESHOT);
            }
            else
            {
                event->set_flags(event->get_flags() & ~EVENT_FLAGS_ONESHOT);
            }
            return event->setFlagsInternal(event->get_flags(), 0, !this_instance);

        case FMOD_EVENTPROPERTY_FADEIN :
            #ifdef FMOD_EVENT_SUPPORT_FADE
            return event->setFadeInOutInternal(*((int *)value), event->get_fadeout(), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_FADEOUT :
            #ifdef FMOD_EVENT_SUPPORT_FADE
            return event->setFadeInOutInternal(event->get_fadein(), *((int *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_REVERBDRYLEVEL :
            #ifdef FMOD_EVENT_SUPPORT_REVERB_LEVEL
            return event->setReverbDryLevelDBInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_TIMEOFFSET :
            #ifdef FMOD_EVENT_SUPPORT_TIME_OFFSET
            return event->setTimeOffsetInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_SPAWNINTENSITY :
            #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
            return event->setSpawnIntensityInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_SPAWNINTENSITY_RANDOMIZATION :
            #ifdef FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
            return event->setSpawnIntensityRandomizationInternal(*((float *)value), !this_instance);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif

        case FMOD_EVENTPROPERTY_WII_CONTROLLERSPEAKERS :
            return event->setWiiControllerSpeakerInternal(*((int *)value), !this_instance);

		case FMOD_EVENTPROPERTY_EVENTTYPE :
            return FMOD_ERR_UNIMPLEMENTED;

        case FMOD_EVENTPROPERTY_EFFECTS_AFFECT_REVERB : 
            if (*((int *)value))
            {
                event->set_exflags(event->get_exflags() | EVENT_EXFLAGS_EFFECTS_AFFECT_REVERB);
            }
            else
            {
                event->set_exflags(event->get_exflags() & ~EVENT_EXFLAGS_EFFECTS_AFFECT_REVERB);
            }
            return event->setFlagsInternal(0, event->get_exflags(), !this_instance);

        case FMOD_EVENTPROPERTY_WILL_TERMINATE:
            return FMOD_ERR_UNIMPLEMENTED; // this property is read-only

        case FMOD_EVENTPROPERTY_DSPCLOCKSTART_HI:
        {
            #ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
            FMOD_UINT64P clockstart = event->get_dspclockstart();
            clockstart.mHi = *((unsigned int *)value);
            event->set_dspclockstart(clockstart);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif
            break;
        }

        case FMOD_EVENTPROPERTY_DSPCLOCKSTART_LO:
        {
            #ifdef FMOD_EVENT_SUPPORT_DSPCLOCKSTART
            FMOD_UINT64P clockstart = event->get_dspclockstart();
            clockstart.mLo = *((unsigned int *)value);
            event->set_dspclockstart(clockstart);
            #else
            return FMOD_ERR_UNIMPLEMENTED;
            #endif
            break;
        }
        
        default :
            CHECK_RESULT(event->m_impl->setPropertyByIndex(propertyindex, value));
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getNumProperties(int *numproperties)
{
    EventI *event = get_original() ? get_original() : this;

    if (!numproperties)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    CHECK_RESULT(event->m_impl->getNumProperties(numproperties));

    *numproperties += FMOD_EVENTPROPERTY_USER_BASE;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getPropertyInfo(int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type)
{
    EventI *event = get_original() ? get_original() : this;

    if (!propertyindex || !propertyname)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    CHECK_RESULT(event->m_impl->getPropertyInfo(propertyindex, propertyname, type));

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getCategory(EventCategory **category)
{
    EventI *event = get_original() ? get_original() : this;

    if (!category)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *category = (EventCategory *)event->get_categoryi();

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setCallback(FMOD_EVENT_CALLBACK callback, void *userdata)
{
    if (isParent())
    {
        EventI *event = this;

        if (event->useInstancePool())
        {
            EventInstancePool  *pool          = event->get_eventgroupi()->m_project->m_instancepool;
            int                 numinstances  = pool->get_numinstances();
            EventI            **instancearray = pool->get_instancearray();

            for (int i=0; i < numinstances; i++)
            {
                if (instancearray[i] && (instancearray[i]->get_original() == event) && (instancearray[i]->get_exflags() & EVENT_EXFLAGS_INSTANCEINUSE))
                {
                    CHECK_RESULT(instancearray[i]->setCallback(callback, userdata));
                }
            }
        }
        else
        {
            for (int i=0; i < event->get_numinstances(); i++)
            {
                if (event->get_instancearray() && event->get_instancearray()[i])
                {
                    CHECK_RESULT(event->get_instancearray()[i]->setCallback(callback, userdata));
                }
            }
        }
    }

    set_eventcallback(callback);
    set_eventcallbackdata(userdata);

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setVolume(float volume)
{
    if (volume > 1.0f)
    {
        volume = 1.0f;
    }
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }

    set_uservolume(volume);

    return setVolumeInternal(get_volume(), false);
}


FMOD_RESULT EventI::setVolumeInternal(float volume, bool allinstances)
{
    EventI *event = this;

    if (volume > 1.0f)
    {
        volume = 1.0f;
    }
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_volume(volume);
        FOR_ALL_INSTANCES(setVolumeInternal, volume);
    }
    else
    {
        event->set_volume(volume);

        if (event->get_channelgroup())
        {
            float randomized_volume = event->get_volume() * event->getFadeVolume() * event->get_uservolume();
#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
            if (event->get_volume_randomization() != 0.0f)
            {
                randomized_volume *= ((1.0f - get_volume_randomization()) + (get_volume_randomization() * ((float)rand() / (float)RAND_MAX)));
            }
#endif

            CHECK_RESULT(event->get_channelgroup()->setVolume(randomized_volume));
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getVolume(float *volume)
{
    if (!volume)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *volume = get_uservolume();

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]
    Sets the relative pitch of an event category in octaves.

	[PARAMETERS]
    'pitch'        Pitch level of the category.  0.0 = normal pitch (default).  -1 = one octave lower, 1 = one octave higher.
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setPitch(float pitch, FMOD_EVENT_PITCHUNITS units)
{
    return setPitchInternal(pitch, false, units);
}


FMOD_RESULT EventI::setPitchInternal(float pitch, bool allinstances, FMOD_EVENT_PITCHUNITS units)
{
    FMOD_RESULT  result;
    EventI      *event = this;

    // Convert from specified units
    switch(units)
    {
    case FMOD_EVENT_PITCHUNITS_RAW:
        break;
    case FMOD_EVENT_PITCHUNITS_OCTAVES:
        pitch = pitch / PITCH_ENVELOPE_OCTAVE_RANGE;
        break;
    case FMOD_EVENT_PITCHUNITS_SEMITONES:
        pitch = pitch / (12 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    case FMOD_EVENT_PITCHUNITS_TONES:
        pitch = pitch / (6 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    default:
        break;
    }

    if (allinstances)
    {
        if (get_original())
        {
            event = get_original();
        }

        event->set_pitch(pitch);
        FOR_ALL_INSTANCES(setPitchInternal, pitch);
    }
    else
    {
        event->set_pitch(pitch);

        if (event->get_channelgroup())
        {
            result = event->get_channelgroup()->setPitch(OCTAVES_TO_LINEAR(event->get_pitch() + event->get_pitch_offset()));
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        if(event->get_impl() && event->isSampleAccurate())
        {
            CHECK_RESULT(event->get_impl()->rescheduleSounds());
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getPitch(float *pitch, FMOD_EVENT_PITCHUNITS units)
{
    if (!pitch)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *pitch = get_pitch();

    // Convert to specified units
    switch(units)
    {
    case FMOD_EVENT_PITCHUNITS_RAW:
        break;
    case FMOD_EVENT_PITCHUNITS_OCTAVES:
        *pitch = *pitch * PITCH_ENVELOPE_OCTAVE_RANGE;
        break;
    case FMOD_EVENT_PITCHUNITS_SEMITONES:
        *pitch = *pitch * (12 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    case FMOD_EVENT_PITCHUNITS_TONES:
        *pitch = *pitch * (6 * PITCH_ENVELOPE_OCTAVE_RANGE);
        break;
    default:
        break;
    }

    return FMOD_OK;
}


FMOD_RESULT EventI::setPitchRandomization(float pitchrandomization)
{
#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    set_pitch_randomization(pitchrandomization);
#endif

    return FMOD_OK;
}


FMOD_RESULT EventI::getPitchRandomization(float *pitchrandomization)
{
    if (!pitchrandomization)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

#ifdef FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    *pitchrandomization = get_pitch_randomization();
#else
    *pitchrandomization = 0.0f;
#endif

    return FMOD_OK;
}

FMOD_RESULT EventI::setVolumeRandomization(float volumerandomization)
{
#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    set_volume_randomization(volumerandomization);
#endif

    return FMOD_OK;
}


FMOD_RESULT EventI::getVolumeRandomization(float *volumerandomization)
{
    if (!volumerandomization)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

#ifdef FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    *volumerandomization = get_volume_randomization();
#else
    *volumerandomization = 0.0f;
#endif

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setPaused(bool paused)
{
    FMOD_RESULT result;

    if (get_channelgroup())
    {
        result = get_channelgroup()->setPaused(paused);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    if ((get_flags() & EVENT_FLAGS_PAUSED) && !paused)
    {
        /*
            If we're transitioning from paused to unpaused, bring m_lastdspclock up to date
        */
        FMOD_UINT64P dspclockMs;
        CHECK_RESULT(getDSPClockMs(&dspclockMs));
        set_lastdspclock(dspclockMs);
    }
    else if (!(get_flags() & EVENT_FLAGS_PAUSED) && paused)
    {
        /*
            If we're transitioning from unpaused to paused, update elapsed time now so we don't miss any of the dspclocks
            that have passed since the last EventSystem::update
        */
        result = updateElapsedTime();
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    set_flags(get_flags() & ~EVENT_FLAGS_PAUSED);
    if (paused)
    {
        set_flags(get_flags() | EVENT_FLAGS_PAUSED);
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getPaused(bool *paused)
{
    if (!paused)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *paused = (get_flags() & EVENT_FLAGS_PAUSED) ? true : false;

    return FMOD_OK;
}



/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setMute(bool mute)
{
    FMOD_RESULT result;

    if (get_channelgroup())
    {
        result = get_channelgroup()->setMute(mute);
        if (result != FMOD_OK)
        {
            return result;
        }
    }


    set_flags(get_flags() & ~EVENT_FLAGS_MUTE);
    if (mute)
    {
        set_flags(get_flags() | EVENT_FLAGS_MUTE);
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getMute(bool *mute)
{
    if (!mute)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *mute = (get_flags() & EVENT_FLAGS_MUTE) ? true : false;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
	A 'distance unit' is specified in the FMOD Designer tool and are the distance units used by the game (i.e. feet, meters, inches, centimeters etc).  
    An event has to be 3D to have its 3d position and velocity set.<br />
	<br />
	Before getting an event with 'just fail if quietest' max playbacks
	behaviour, this function should be called on an EVENT_INFOONLY event to
	allow the event system to estimate volume. The various getEvent* functions
	copy the 3D attributes from the EVENT_INFOONLY event to the event that is
	returned, so it is not necessary to set the 3D attributes again after
	getting a real event.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::set3DAttributes(const FMOD_VECTOR *position, const FMOD_VECTOR *velocity, const FMOD_VECTOR *orientation)
{
    if (position)
    {
        FMOD_VECTOR oldpos;

        oldpos.x = get_pos()->x;
        oldpos.y = get_pos()->y;
        oldpos.z = get_pos()->z;

        #ifdef DEBUG
        {
            FMOD_RESULT result;
            if ((result = FMOD_CHECKFLOAT(position->x)) != FMOD_OK) return result;
            if ((result = FMOD_CHECKFLOAT(position->y)) != FMOD_OK) return result;
            if ((result = FMOD_CHECKFLOAT(position->z)) != FMOD_OK) return result;
        }
        #endif
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
        get_pos()->x = get_pos0()->x = position->x;
        get_pos()->y = get_pos0()->y = position->y;
        get_pos()->z = get_pos0()->z = position->z;
#else
        get_pos()->x = position->x;
        get_pos()->y = position->y;
        get_pos()->z = position->z;
#endif

#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
		/*
			Add position randomization
		*/
		if (get_rndpos_radius_max())
		{
			get_pos()->x += get_rndpos()->x;
			get_pos()->y += get_rndpos()->y;
			get_pos()->z += get_rndpos()->z;
		}
#endif
        
        if (get_pos()->x != oldpos.x ||
            get_pos()->y != oldpos.y ||
            get_pos()->z != oldpos.z)
        {
            set_flags(get_flags() | EVENT_FLAGS_UPDATE_DISTANCEPARAM);
        }
    }
    if (velocity)
    {
        #ifdef DEBUG
        {
            FMOD_RESULT result;
            if ((result = FMOD_CHECKFLOAT(velocity->x)) != FMOD_OK) return result;
            if ((result = FMOD_CHECKFLOAT(velocity->y)) != FMOD_OK) return result;
            if ((result = FMOD_CHECKFLOAT(velocity->z)) != FMOD_OK) return result;
        }
        #endif
        get_vel()->x = velocity->x;
        get_vel()->y = velocity->y;
        get_vel()->z = velocity->z;
    }
    if (orientation)
    {
        #ifdef DEBUG
        {
            FMOD_RESULT result;
            if ((result = FMOD_CHECKFLOAT(orientation->x)) != FMOD_OK) return result;
            if ((result = FMOD_CHECKFLOAT(orientation->y)) != FMOD_OK) return result;
            if ((result = FMOD_CHECKFLOAT(orientation->z)) != FMOD_OK) return result;
        }
        #endif
        get_orientation()->x = orientation->x;
        get_orientation()->y = orientation->y;
        get_orientation()->z = orientation->z;
    }

    return m_impl->set3DAttributes();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::get3DAttributes(FMOD_VECTOR *position, FMOD_VECTOR *velocity, FMOD_VECTOR *orientation)
{
    if (position)
    {
#ifdef FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
        FMOD_memcpy(position, get_pos0(), sizeof(FMOD_VECTOR));
#else
        FMOD_memcpy(position, get_pos(), sizeof(FMOD_VECTOR));
#endif
    }

    if (velocity)
    {
        FMOD_memcpy(velocity, get_vel(), sizeof(FMOD_VECTOR));
    }

    if (orientation)
    {
        FMOD_memcpy(orientation, get_orientation(), sizeof(FMOD_VECTOR));
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::set3DOcclusion(float directocclusion, float reverbocclusion)
{
#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
    return set3DOcclusionInternal(directocclusion, reverbocclusion, false);
#else
    return FMOD_ERR_UNSUPPORTED;
#endif
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::get3DOcclusion(float *directocclusion, float *reverbocclusion)
{
#ifdef FMOD_EVENT_SUPPORT_OCCLUSION
    if (!directocclusion && !reverbocclusion)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (directocclusion)
    {
        *directocclusion = get_occlusion_direct();
    }

    if (reverbocclusion)
    {
        *reverbocclusion = get_occlusion_reverb();
    }
#else
    *directocclusion = 0.0f;
    *reverbocclusion = 0.0f;
#endif

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setReverbProperties(const FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    int instance, numinstances;

    if (!get_reverbproperties())
    {
        set_reverbproperties((FMOD_REVERB_CHANNELPROPERTIES *)EventSystem_Memory_Alloc(sizeof(FMOD_REVERB_CHANNELPROPERTIES) * FMOD_REVERB_MAXINSTANCES));
        if (!get_reverbproperties())
        {
            return FMOD_ERR_MEMORY;
        }

        for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
        {
            FMOD_REVERB_CHANNELPROPERTIES cprop = { 0, 0, FMOD_REVERB_CHANNELFLAGS_DEFAULT, 0 };

            cprop.Flags &= ~FMOD_REVERB_CHANNELFLAGS_INSTANCE0;  /* FMOD_REVERB_CHANNELFLAGS_DEFAULT has instance 0 set. */
            cprop.Flags |=  FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance;
            
            FMOD_memcpy(&get_reverbproperties()[instance], &cprop, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
        }
    }

    numinstances = 0;
    for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        if (prop->Flags & (FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance))
        {
            numinstances++;
        }
    }

    for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        if (prop->Flags & (FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance) || (!numinstances && !instance))
        {
            FMOD_memcpy(&get_reverbproperties()[instance], prop, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
            get_reverbproperties()[instance].Flags &= ~(FMOD_REVERB_CHANNELFLAGS_INSTANCE0|FMOD_REVERB_CHANNELFLAGS_INSTANCE1|FMOD_REVERB_CHANNELFLAGS_INSTANCE2|FMOD_REVERB_CHANNELFLAGS_INSTANCE3);
            get_reverbproperties()[instance].Flags |=   FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance;
        }
        else
        {
            // update direct mix on other instances
            get_reverbproperties()[instance].Direct = prop->Direct;
        }
    }

    return m_impl->setReverbProperties();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    if (!prop)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    int instance =  (prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE0) ? 0 :
                    (prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE1) ? 1 : 
                    (prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE2) ? 2 : 
                    (prop->Flags & FMOD_REVERB_CHANNELFLAGS_INSTANCE3) ? 3 : 
                    0;

    if (get_reverbproperties())
    {
        FMOD_memcpy(prop, &get_reverbproperties()[instance], sizeof(FMOD_REVERB_CHANNELPROPERTIES));
    }
    else
    {
        getDefaultReverbChannelProperties(prop);
        prop->Flags &= ~FMOD_REVERB_CHANNELFLAGS_INSTANCE0;
        prop->Flags |= FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getState(FMOD_EVENT_STATE *state)
{
    FMOD_RESULT result;

    if (!state)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *state = 0;

#ifndef __FMOD_EVENT_TOOL
    if (isParent())
    {
        *state = FMOD_EVENT_STATE_INFOONLY;

        if (get_instancearray())
        {
            for (int i=0; i < get_numinstances(); i++)
            {
                if (get_instancearray()[i] && (get_instancearray()[i]->get_flags() & EVENT_FLAGS_LOADING))
                {
                    *state = *state | FMOD_EVENT_STATE_LOADING;
                    break;
                }
            }
        }
        
        if (!allBanksLoaded())
        {
            *state |= FMOD_EVENT_STATE_NEEDSTOLOAD;
        }

        return FMOD_OK;
    }

    if (get_original()->get_asyncresult() != FMOD_OK || get_asyncresult() != FMOD_OK)
    {
        *state = FMOD_EVENT_STATE_ERROR;
        
        if (get_original()->get_asyncresult() != FMOD_OK)
        {
            return get_original()->get_asyncresult();
        }
        return get_asyncresult();
    }
#endif

    if (get_flags() & EVENT_FLAGS_LOADING)
    {
        *state |= FMOD_EVENT_STATE_LOADING;
    }

    /* Note! Streams are per-instance, but EventI::get_soundbankloadingflags() is not!
       This means *all* instances will report FMOD_EVENT_STATE_LOADING if *any*
       instance is loading streams. It was decided that this is good enough for now.
       - BB 20/02/2009
    */
    if (get_original() ? get_original()->anyBanksLoading() : anyBanksLoading())
    {
        *state |= FMOD_EVENT_STATE_LOADING;
    }

    result = m_impl->getState(state);
    if (result != FMOD_OK)
    {
        return result;
    }

    if (get_flags() & EVENT_FLAGS_PLAYING)
    {
        *state |= FMOD_EVENT_STATE_PLAYING;
    }

    if ((*state & (FMOD_EVENT_STATE_PLAYING | FMOD_EVENT_STATE_ERROR)) == 0)
    {
        *state |= FMOD_EVENT_STATE_READY;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getParentGroup(EventGroup **group)
{
    if (!group)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *group = (EventGroup *)get_eventgroupi();

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getChannelGroup(ChannelGroup **channelgroup)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *channelgroup = get_channelgroup();

    return FMOD_OK;
}


/*
[
    [DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::setUserData(void *userdata)
{
    set_userdata(userdata);
    
    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *userdata = get_userdata();
    
    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT EventI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
#endif
}


/*===================================================================*/


FMOD_RESULT EventSystem_CreateInternal(EventSystem **eventsystem)
{
    FMOD_RESULT   result;
    EventSystemI *es;

    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (g_eventsystemi)
    {
        return FMOD_ERR_INITIALIZED;
    }

    #ifdef FMOD_DEBUG
    SystemI::getGlobals(&gGlobal);
    FMOD::gGlobal->gDebugLevel = (FMOD_DEBUGLEVEL)(FMOD::gGlobal->gDebugLevel | FMOD_DEBUG_TYPE_EVENT);
    #else
    SystemI::getGlobals(&gGlobal);
    #endif

    es = FMOD_Object_Alloc(EventSystemI);
    if (!es)
    {
        return FMOD_ERR_MEMORY;
    }

    AutoRelease<EventSystemI> es_cleanup(es);

    es->m_pluginpath = FMOD_strdup(".\\");
    if (!es->m_pluginpath)
    {
        return FMOD_ERR_MEMORY;
    }

    result = FMOD::System_Create(&es->m_system);
    if (result != FMOD_OK)
    {
        return result;
    }

    #ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM
    es->m_musicsystem = EventSystem_Object_Alloc(MusicSystemI);
    if (!es->m_musicsystem)
    {
        return FMOD_ERR_MEMORY;
    }
    CHECK_RESULT(es->m_musicsystem->init(es->m_system));
    #endif

    *eventsystem = g_eventsystemi = es;

    es_cleanup.releasePtr();

    return FMOD_OK;
}


/*
    Wrapper functions
*/

FMOD_RESULT F_CALLBACK EventI::channelCallback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type, void *commanddata1, void *commanddata2)
{
    EventI      *eventi;

#ifdef __FMOD_EVENT_TOOL
    FMOD_Channel_GetUserData(channel, (void **)&eventi);
#else
    FMOD::Event *e;
    FMOD_Channel_GetUserData(channel, (void **)&e);
    FMOD_RESULT result = EventI::validate(e, &eventi);
    if (result != FMOD_OK)
    {
        return FMOD_OK;     // Event handle is no longer valid - just bail
    }
#endif

    if (type == FMOD_CHANNEL_CALLBACKTYPE_SYNCPOINT)
    {
        char            name[256];
        unsigned int    offset;
        FMOD_SYNCPOINT *syncpoint;
        FMOD_SOUND     *sound;

        FMOD_Channel_GetCurrentSound(channel, &sound);
        FMOD_Sound_GetSyncPoint(sound, (int)(FMOD_SINT_NATIVE)commanddata1, &syncpoint);
        FMOD_Sound_GetSyncPointInfo(sound, syncpoint, name, 256, &offset, FMOD_TIMEUNIT_PCM);

        if (eventi->get_eventcallback())
        {
            eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_SYNCPOINT, (void *)name, (void *)((FMOD_UINT_NATIVE)offset));
        }
    }
    else if (type == FMOD_CHANNEL_CALLBACKTYPE_OCCLUSION)
    {
        if (eventi->get_eventcallback())
        {
            eventi->callEventCallback(FMOD_EVENT_CALLBACKTYPE_OCCLUSION, (void *)commanddata1, (void *)commanddata2);
        }        
    }
         
    return FMOD_OK;
}


FMOD_RESULT EventI::validate(Event *event, EventI **eventi)
{
    EventI *e = 0;

	if (!event)
	{
		return FMOD_ERR_INVALID_HANDLE;
	}

    unsigned int id, instance, refcnt, projectid;
    unsigned int handle   = (unsigned int)((FMOD_UINT_NATIVE)event);
    bool         pool     = (((handle >> EVENTHANDLE_POOL_SHIFT) & EVENTHANDLE_POOL_MASK) != 0);
    bool         infoonly = false;

    if (pool)
    {
        EventProjectI *project = 0;
        FMOD_RESULT    result;

        projectid = (handle >> EVENTHANDLE_POOL_PROJECT_SHIFT)  & EVENTHANDLE_POOL_PROJECT_MASK;
        instance  = (handle >> EVENTHANDLE_POOL_INSTANCE_SHIFT) & EVENTHANDLE_POOL_INSTANCE_MASK;
        refcnt    = (handle >> EVENTHANDLE_POOL_REFCNT_SHIFT)   & EVENTHANDLE_POOL_REFCNT_MASK;

        result = g_eventsystemi->getProjectById(projectid, &project);
        if (result != FMOD_OK)
        {
    		return FMOD_ERR_INVALID_HANDLE;
        }

        if (project)
        {
            CHECK_RESULT(project->m_instancepool->getEventInstancePtr(instance, &e));
        }
    }
    else
    {
        id       = (handle >> EVENTHANDLE_ID_SHIFT)       & EVENTHANDLE_ID_MASK;
        instance = (handle >> EVENTHANDLE_INSTANCE_SHIFT) & EVENTHANDLE_INSTANCE_MASK;
        refcnt   = (handle >> EVENTHANDLE_REFCNT_SHIFT)   & EVENTHANDLE_REFCNT_MASK;

        if (id >= g_eventsystemi->m_num_eventtable_entries)
        {
            return FMOD_ERR_INVALID_HANDLE;
        }

        if (!g_eventsystemi->m_eventtable[id])
        {
            return FMOD_ERR_INVALID_HANDLE;
        }

        infoonly = ((int)instance == g_eventsystemi->m_eventtable[id]->get_numinstances());    /* special case.  instance = numinstances = 'parent' */

        if (infoonly)
        {
            e = g_eventsystemi->m_eventtable[id];
        }
        else
        {
            if ((int)instance >= g_eventsystemi->m_eventtable[id]->get_numinstances())
            {
                return FMOD_ERR_INVALID_HANDLE;
            }

            if (!g_eventsystemi->m_eventtable[id]->get_instancearray())
            {
                return FMOD_ERR_INVALID_HANDLE;
            }

            e = g_eventsystemi->m_eventtable[id]->get_instancearray()[instance];
        }
    }

    if (!e)
    {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if (!infoonly && (e->get_refcnt() != refcnt))
    {
        return FMOD_ERR_INVALID_HANDLE;
    }

    *eventi = e;

    return FMOD_OK;
}


FMOD_RESULT EventI::getDSPClockMs(FMOD_UINT64P* clockMs)
{
    CHECK_RESULT(g_eventsystemi->m_system->getDSPClock(&clockMs->mHi, &clockMs->mLo));
    int outputRate = 0;
    CHECK_RESULT(g_eventsystemi->m_system->getSoftwareFormat(&outputRate, 0, 0, 0, 0, 0));
    float ms = ((clockMs->mValue * 1000.f) / outputRate);
    clockMs->mValue = (FMOD_UINT64)(ms * 4294967296.0f);

    return FMOD_OK;
}


FMOD_RESULT EventParameterI::validate(EventParameter *eventparameter, EventParameterI **eventparameteri)
{
    EventI *e = 0;

    unsigned int handle   = (unsigned int)((FMOD_UINT_NATIVE)eventparameter);
    unsigned int id       = (handle >> PARAMETERHANDLE_ID_SHIFT)       & PARAMETERHANDLE_ID_MASK;
    unsigned int instance = (handle >> PARAMETERHANDLE_INSTANCE_SHIFT) & PARAMETERHANDLE_INSTANCE_MASK;
    unsigned int index    = (handle >> PARAMETERHANDLE_INDEX_SHIFT)    & PARAMETERHANDLE_INDEX_MASK;
    unsigned int refcnt   = (handle >> PARAMETERHANDLE_REFCNT_SHIFT)   & PARAMETERHANDLE_REFCNT_MASK;

    if (g_eventsystemi->m_eventtable[id])
    {
        if (id >= g_eventsystemi->m_num_eventtable_entries)
        {
            return FMOD_ERR_INVALID_PARAM;
        }
        if ((int)instance == g_eventsystemi->m_eventtable[id]->get_numinstances()) /* special case.  instance = numinstances = 'parent' */
        {
            e = g_eventsystemi->m_eventtable[id];
        }
        else
        {
            if ((int)instance >= g_eventsystemi->m_eventtable[id]->get_numinstances())
            {
                return FMOD_ERR_INVALID_HANDLE;
            }

            e = g_eventsystemi->m_eventtable[id]->get_instancearray()[instance];
        }
    }

    if (!e)
    {
        return FMOD_ERR_INVALID_HANDLE;
    }

    if ((e->get_refcnt() & PARAMETERHANDLE_REFCNT_MASK) != refcnt)
    {
        return FMOD_ERR_INVALID_HANDLE;
    }

    return e->get_impl()->getParameterByIndexInternal(index, eventparameteri);
}


FMOD_RESULT Event::getInfo(int *index, char **name, FMOD_EVENT_INFO *eventinfo)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getInfo(index, name, eventinfo);
    }
}


FMOD_RESULT Event::release(bool freeeventdata, bool waituntilready)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->userRelease(freeeventdata, waituntilready);
    }
}


FMOD_RESULT Event::start()
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->start();
    }
}


FMOD_RESULT Event::stop(bool immediate)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->stop(immediate);
    }
}


FMOD_RESULT Event::getParameter(const char *name, EventParameter **parameter)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getParameter(name, parameter);
    }
}


FMOD_RESULT Event::getParameterByIndex(int index, EventParameter **parameter)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getParameterByIndex(index, parameter);
    }
}

FMOD_RESULT Event::getNumParameters(int *numparameters)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getNumParameters(numparameters);
    }
}


FMOD_RESULT Event::getProperty(const char *propertyname, void *value, bool this_instance)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getProperty(propertyname, value, this_instance);
    }
}


FMOD_RESULT Event::getPropertyByIndex(int propertyindex, void *value, bool this_instance)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getPropertyByIndex(propertyindex, value, this_instance);
    }
}


FMOD_RESULT Event::setProperty(const char *propertyname, void *value, bool this_instance)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setProperty(propertyname, value, this_instance);
    }
}


FMOD_RESULT Event::setPropertyByIndex(int propertyindex, void *value, bool this_instance)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setPropertyByIndex(propertyindex, value, this_instance);
    }
}


FMOD_RESULT Event::getPropertyInfo(int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getPropertyInfo(propertyindex, propertyname, type);
    }
}


FMOD_RESULT Event::getNumProperties(int *numproperties)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getNumProperties(numproperties);
    }
}


FMOD_RESULT Event::getCategory(EventCategory **category)
{
    FMOD_RESULT result;
    EventI     *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getCategory(category);
    }
}


FMOD_RESULT Event::setCallback(FMOD_EVENT_CALLBACK callback, void *userdata)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setCallback(callback, userdata);
    }
}


FMOD_RESULT Event::setVolume(float volume)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setVolume(volume);
    }
}


FMOD_RESULT Event::getVolume(float *volume)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getVolume(volume);
    }
}


FMOD_RESULT Event::setPitch(float pitch, FMOD_EVENT_PITCHUNITS units)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setPitch(pitch, units);
    }
}


FMOD_RESULT Event::getPitch(float *pitch, FMOD_EVENT_PITCHUNITS units)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getPitch(pitch, units);
    }
}


FMOD_RESULT Event::setPaused(bool paused)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setPaused(paused);
    }
}


FMOD_RESULT Event::getPaused(bool *paused)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getPaused(paused);
    }
}


FMOD_RESULT Event::setMute(bool mute)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setMute(mute);
    }
}


FMOD_RESULT Event::getMute(bool *mute)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getMute(mute);
    }
}


FMOD_RESULT Event::set3DAttributes(const FMOD_VECTOR *position, const FMOD_VECTOR *velocity, const FMOD_VECTOR *orientation)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->set3DAttributes(position, velocity, orientation);
    }
}


FMOD_RESULT Event::get3DAttributes(FMOD_VECTOR *position, FMOD_VECTOR *velocity, FMOD_VECTOR *orientation)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->get3DAttributes(position, velocity, orientation);
    }
}


FMOD_RESULT Event::set3DOcclusion(float directocclusion, float reverbocclusion)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->set3DOcclusion(directocclusion, reverbocclusion);
    }
}


FMOD_RESULT Event::get3DOcclusion(float *directocclusion, float *reverbocclusion)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->get3DOcclusion(directocclusion, reverbocclusion);
    }
}


FMOD_RESULT Event::setReverbProperties(const FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setReverbProperties(prop);
    }
}


FMOD_RESULT Event::getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getReverbProperties(prop);
    }
}


FMOD_RESULT Event::setUserData(void *userdata)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->setUserData(userdata);
    }
}


FMOD_RESULT Event::getUserData(void **userdata)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getUserData(userdata);
    }
}


FMOD_RESULT Event::getState(FMOD_EVENT_STATE *state)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getState(state);
    }
}


FMOD_RESULT Event::getParentGroup(EventGroup **group)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getParentGroup(group);
    }
}


FMOD_RESULT Event::getChannelGroup(ChannelGroup **channelgroup)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        if (channelgroup)
        {
            *channelgroup = 0;
        }
        return result;
    }
    else
    {
        return eventi->getChannelGroup(channelgroup);
    }
}


FMOD_RESULT Event::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD_RESULT result;
    EventI *eventi;

    result = EventI::validate(this, &eventi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventi->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
    }
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT EventI::getMemoryUsedImpl(MemoryTracker *tracker)
{
#ifdef USE_SIMPLEMEMPOOL_DUPLICATEEVENT
    if (get_mempool())
    {
        // It's an instance so it's all pooled
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, get_mempoolsize());
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, sizeof(SimpleMemPool));
    }
    else
    {
        // It's a parent so it's not pooled
        tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, sizeof(*this));

        /*
            m_data_base
        */
        if (m_data_base.m_reverbproperties)
        {
            tracker->add(false, FMOD_MEMBITS_REVERBCHANNELPROPS, sizeof(*m_data_base.m_reverbproperties));
        }

        if (m_data_parent)
        {
            tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, sizeof(*m_data_parent));

            if (m_data_parent->m_instance)
            {
                tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, m_data_parent->m_numinstances * sizeof(EventI *));

                for (int i=0; i < m_data_parent->m_numinstances; i++)
                {
                    if (m_data_parent->m_instance[i])
                    {
                        CHECK_RESULT(m_data_parent->m_instance[i]->getMemoryUsed(tracker));
                    }
                }
            }

            if (m_data_parent->m_name)
            {
                tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_data_parent->m_name) + 1);
            }

            if (m_data_parent->m_soundbank)
            {
                tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDBANKLIST, m_data_parent->m_bankinfosize);                    // m_soundbank, m_soundbankname, m_numsoundbankrefs, m_bankentry_array
            }

            if (m_data_parent->m_waveformarray)
            {
                tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDBANKLIST, m_data_parent->m_waveformcount * sizeof(char *));   // m_waveformarray
            }
        }

        if (m_data_instance)
        {
            tracker->add(true, FMOD_EVENT_MEMBITS_EVENTINSTANCE, sizeof(*m_data_instance));

//        ChannelGroup      *m_channelgroup;    // Handled below...
        }
    }
#else
    //AJS tool...
#endif

    if (get_channelgroup())
    {
        CHECK_RESULT(((ChannelGroupI *)get_channelgroup())->getMemoryUsed(tracker));
    }

    CHECK_RESULT(m_impl->getMemoryUsed(tracker));

    return FMOD_OK;
}

#endif

int dBToReverbLevel(float db)
{
    if(db > -60.0f)
    {
        return (int)(db * 100.0f + (db < 0 ? -0.5f : 0.5f));
    }
    else
    {
        return -10000;
    }
}


}

