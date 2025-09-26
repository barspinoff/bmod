#ifndef _FMOD_COMPOSITIONCORE_H
#define _FMOD_COMPOSITIONCORE_H

#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#ifndef _FMOD_HPP
#include "fmod.hpp"
#endif

#include "fmod_types.h"
#include "fmod_event.h"
#include "fmod_memory.h"

#include <string.h>
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{

/* Composition chunk tags
   We use FMOD_SWAPENDIAN_DWORD so that the tags are readable in the FEV with
   a hex editor (FEV is little-endian)
*/
#define CHUNKTAG_COMPOSITION_CONTAINER      FMOD_SWAPENDIAN_DWORD('comp')
#define CHUNKTAG_MUSIC_SETTINGS             FMOD_SWAPENDIAN_DWORD('sett')
#define CHUNKTAG_LINK_CONTAINER             FMOD_SWAPENDIAN_DWORD('lnks')
#define CHUNKTAG_LINK_CONTAINER_HEADER      FMOD_SWAPENDIAN_DWORD('lnkh')
#define CHUNKTAG_LINK                       FMOD_SWAPENDIAN_DWORD('lnk ')
#define CHUNKTAG_LINK_DATA                  FMOD_SWAPENDIAN_DWORD('lnkd')
#define CHUNKTAG_LINKSFROMSEGMENT_HEADER    FMOD_SWAPENDIAN_DWORD('lfsh')
#define CHUNKTAG_LINKSFROMSEGMENT_DATA      FMOD_SWAPENDIAN_DWORD('lfsd')
#define CHUNKTAG_CUE_CONTAINER              FMOD_SWAPENDIAN_DWORD('cues')
#define CHUNKTAG_PARAMETER_CONTAINER        FMOD_SWAPENDIAN_DWORD('prms')
#define CHUNKTAG_PARAMETER_CONTAINER_HEADER FMOD_SWAPENDIAN_DWORD('prmh')
#define CHUNKTAG_PARAMETER_DATA             FMOD_SWAPENDIAN_DWORD('prmd')
#define CHUNKTAG_SCENE_CONTAINER            FMOD_SWAPENDIAN_DWORD('scns')
#define CHUNKTAG_SCENE_CONTAINER_HEADER     FMOD_SWAPENDIAN_DWORD('scnh')
#define CHUNKTAG_SCENE_DATA                 FMOD_SWAPENDIAN_DWORD('scnd')
#define CHUNKTAG_THEME_CONTAINER            FMOD_SWAPENDIAN_DWORD('thms')
#define CHUNKTAG_THEME_CONTAINER_HEADER     FMOD_SWAPENDIAN_DWORD('thmh')
#define CHUNKTAG_THEME                      FMOD_SWAPENDIAN_DWORD('thm ')
#define CHUNKTAG_THEME_DATA                 FMOD_SWAPENDIAN_DWORD('thmd')
#define CHUNKTAG_TIMELINE_CONTAINER         FMOD_SWAPENDIAN_DWORD('tlns')
#define CHUNKTAG_TIMELINE_CONTAINER_HEADER  FMOD_SWAPENDIAN_DWORD('tlnh')
#define CHUNKTAG_TIMELINE_DATA              FMOD_SWAPENDIAN_DWORD('tlnd')
#define CHUNKTAG_SEGMENT_CONTAINER          FMOD_SWAPENDIAN_DWORD('sgms')
#define CHUNKTAG_SEGMENT_CONTAINER_HEADER   FMOD_SWAPENDIAN_DWORD('sgmh')
#define CHUNKTAG_SEGMENT_DATA               FMOD_SWAPENDIAN_DWORD('sgmd')
#define CHUNKTAG_SAMPLE_CONTAINER           FMOD_SWAPENDIAN_DWORD('smps')
#define CHUNKTAG_SAMPLE_CONTAINER_HEADER    FMOD_SWAPENDIAN_DWORD('smph')
#define CHUNKTAG_SAMPLE                     FMOD_SWAPENDIAN_DWORD('smp ')
#define CHUNKTAG_SAMPLE_FILENAMES           FMOD_SWAPENDIAN_DWORD('smpf')
#define CHUNKTAG_SAMPLE_MAPPING             FMOD_SWAPENDIAN_DWORD('smpm')
#define CHUNKTAG_CONDITION_CONTAINER        FMOD_SWAPENDIAN_DWORD('cond')
#define CHUNKTAG_CONDITION_PARAMETER        FMOD_SWAPENDIAN_DWORD('cprm')
#define CHUNKTAG_CONDITION_MUSICSTATE       FMOD_SWAPENDIAN_DWORD('cms ')
#define CHUNKTAG_CONDITION_CONSTANT         FMOD_SWAPENDIAN_DWORD('cc  ')
#define CHUNKTAG_ENTITY_LISTING             FMOD_SWAPENDIAN_DWORD('entl')
#define CHUNKTAG_STRINGDATA                 FMOD_SWAPENDIAN_DWORD('str ')

class Condition;
class Quantization;

class TransitionType
{
private:
    static const unsigned int BEAT_FLAG;
    static const unsigned int BAR_FLAG;
    static const unsigned int END_FLAG;

public:
    TransitionType() : m_bits(0) { }

    static TransitionType fromQuantization(const Quantization &quantization);

    bool none() const { return m_bits == 0; }
    bool beat() const { return (m_bits & BEAT_FLAG) != 0; }
    bool bar() const { return (m_bits & BAR_FLAG) != 0; }
    bool end() const { return (m_bits & END_FLAG) != 0; }
    bool early() const { return beat() || bar(); }

    bool intersects(const TransitionType &t) const
    { return (m_bits & t.m_bits) != 0; }

    TransitionType &setBeat(bool b)
    {
        setBits(b, BEAT_FLAG);
        return *this;
    }

    TransitionType &setBar(bool b)
    {
        setBits(b, BAR_FLAG);
        return *this;
    }

    TransitionType &setEnd(bool b)
    {
        setBits(b, END_FLAG);
        return *this;
    }

    unsigned int value() const { return m_bits; }
    TransitionType &setValue(unsigned int value)
    {
        m_bits = value & (BEAT_FLAG | BAR_FLAG | END_FLAG);
        return *this;
    }

    bool operator==( const TransitionType& other ) const { return m_bits == other.m_bits; }
    bool operator!=( const TransitionType& other ) const { return !(*this == other); }

private:
    void setBits(bool set, unsigned int bits)
    {
        m_bits = set ? (m_bits | bits) : (m_bits & ~bits);
    }

    unsigned int m_bits;
};

class Link
{
public:
	Link( unsigned int id = 0 )
		: m_id( id )
	{ }

	virtual ~Link() { }

	unsigned int getID() const { return m_id; }

	virtual unsigned int getEndSegment() const = 0;
	virtual const Condition& getCondition() const = 0;
    virtual TransitionType getTransitionType() const = 0;

protected:
	void setID( unsigned int id ) { m_id = id; }

private:
	unsigned int m_id;
};

class Parameter
{
public:
	Parameter( unsigned int id = 0 )
		: m_id( id )
	{ }

	virtual ~Parameter() { }

	unsigned int getID() const { return m_id; }

	virtual void setValue( float value ) = 0;
	virtual float getValue() const = 0;

protected:
	void setID( unsigned int id ) { m_id = id; }

private:
	unsigned int m_id;
};

class Cue
{
public:
	Cue( unsigned int id = 0 )
		: m_id( id )
	{ }

	virtual ~Cue() { }

	unsigned int getID() const { return m_id; }

protected:
	void setID( unsigned int id ) { m_id = id; }

private:
	unsigned int m_id;
};

class Scene
{
    DECLARE_MEMORYTRACKER

public:
	Scene( unsigned int id = 0 )
		: m_id( id )
	{ }

	virtual ~Scene() { }

	unsigned int getID() const { return m_id; }

	virtual unsigned int getThemeForCue( unsigned int id ) const = 0;

protected:
	void setID( unsigned int id ) { m_id = id; }

private:
	unsigned int m_id;
};

#define FMOD_MUSIC_MAX_LINKS_PER_SEGMENT 32

class Theme
{
    DECLARE_MEMORYTRACKER

public:
    enum StartMode
    {
        Sequence,
        Overlay
    };

	enum SyncStyle
	{
		NoSync,
		SyncToBar,
		SyncToStepSequence
	};

    enum TransitionStyle
    {
        NoTransition,
        SegmentEnd,
        Crossfade
    };

	Theme( unsigned int id = 0 )
		: m_id( id )
	{ }

	virtual ~Theme() { }

	unsigned int getID() const { return m_id; }
	
	virtual FMOD_RESULT getStartSegments( unsigned int* segments, int& count ) const = 0;
	virtual FMOD_RESULT isStopSegment( unsigned int id, bool& result ) const = 0;
	virtual FMOD_RESULT getSegmentCondition( unsigned int id, Condition& condition ) const = 0;

    virtual StartMode getStartMode() const = 0;
    virtual TransitionStyle getTransitionStyle() const = 0;
    virtual unsigned int getCrossfadeLength() const = 0;
	virtual SyncStyle getSyncStyle() const = 0;
    virtual unsigned int getTimeout() const = 0;

protected:
	void setID( unsigned int id ) { m_id = id; }

private:
	unsigned int m_id;
};

class SegmentInstance;

class Timeline
{
public:
	Timeline( unsigned int id = 0 )
		: m_id( id ), m_start_time( 0 ), m_numinstances ( 0 ), m_controller(0)
	{ }

	virtual ~Timeline() { }

	unsigned int getID() const { return m_id; }

    /* The first SegmentInstance to call startInstance or adjustStart when
       there is no controller takes control of the timeline.
       A SegmentInstance surrenders control of the timeline by calling
       endInstance, allowing another SegmentInstance to take control of it.
    */
	void startInstance( FMOD_UINT64 start_time, SegmentInstance* instigator );
    void endInstance( SegmentInstance* instigator );
    void adjustStart( FMOD_UINT64 delta, SegmentInstance* instigator );
	FMOD_UINT64 getPosition( FMOD_UINT64 time ) const;

protected:
	void setID( unsigned int id ) { m_id = id; }

private:
	unsigned int m_id;
	FMOD_UINT64 m_start_time;
    int m_numinstances;
    SegmentInstance* m_controller;
};

class Segment;

class PlaybackHelper
{
public:
    virtual FMOD_RESULT     fireChannelCreated(unsigned int segment_id, Channel* channel) const = 0;
    virtual FMOD_RESULT     fireChannelDestroyed(unsigned int segment_id, Channel* channel) const = 0;
    virtual FMOD_RESULT     fireSegmentStart(unsigned int segment_id) const = 0;
    virtual FMOD_RESULT     fireSegmentEnd(unsigned int segment_id) const = 0;
    virtual FMOD_RESULT     fireSampleCreate(const FMOD_MUSIC_SAMPLE_INFO& info,
                                             Sound** sound) const = 0;
    virtual FMOD_RESULT     fireSampleRelease(const FMOD_MUSIC_SAMPLE_INFO& info,
                                              Sound* sound) const = 0;
    virtual FMOD_RESULT     firePositionChange(unsigned int segment_id,
                                               unsigned int position) const = 0;

    virtual bool            getPaused() const = 0;
    virtual FMOD_UINT64     getPauseTime() const = 0;

    virtual FMOD_UINT64     getLookAheadTime() const = 0;
    virtual FMOD_UINT64     getCacheTime() const = 0;
    virtual unsigned int    getMinimumDelay() const = 0;
    virtual unsigned int    getOutputRate() const = 0;
    virtual FMOD_UINT64     calcSamples(float time_sec) const = 0;
    virtual float           calcSeconds(FMOD_UINT64 samples) const = 0;

    virtual bool            getFadein() const = 0;
    virtual bool            getFadeout() const = 0;
    virtual FMOD_UINT64     getFadeStart() const = 0;
    virtual FMOD_UINT64     getFadeEnd() const = 0;

    virtual void            startFade(FMOD_UINT64 start_time) const = 0;
    virtual void            delaySyncStart(FMOD_UINT64 delta) = 0;
    virtual void            updateSync(FMOD_UINT64 start_time,
                                       const Segment *segment,
                                       bool force = false) const = 0;
    virtual FMOD_UINT64     getCurrentTime() const = 0;
    virtual FMOD_UINT64     getNextSyncTime(FMOD_UINT64 time) const = 0;
    virtual FMOD_RESULT     getDSPClock(FMOD_UINT64 *time) const = 0;
    virtual FMOD_RESULT     playSound(Sound *sound, Channel **channel) const = 0;
};

class SampleContainer;

class PlayModeState
{
public:
    PlayModeState() : m_refcount(0) { }

    void incRef() { ++m_refcount; }
    void decRef()
    {
        --m_refcount;

        if(m_refcount == 0)
        {
            release();
        }
    }

    virtual int index() const = 0;
    virtual int count() const = 0;
    virtual int parentID() const = 0;
    virtual FMOD_RESULT nextState() = 0;

protected:
    virtual void release() = 0;

    int m_refcount;
};

class SoundBank;

class SampleContainerInstance
{
public:
    SampleContainerInstance()
        : m_helper(0), m_state(0), m_channel(0),
          m_start_time(0), m_end_time(0), m_start_position(0),
          m_openstate(FMOD_OPENSTATE_READY), m_starving(false)
    { }
    virtual ~SampleContainerInstance() { }

    FMOD_RESULT release();

    void setState(PlayModeState *state);
    PlayModeState* getState() const { return m_state; }

    void setPlaybackHelper(const PlaybackHelper *helper) { m_helper = helper; }

    FMOD_RESULT cache(FMOD_UINT64 start_time, FMOD_UINT64 end_time,
                      FMOD_UINT64 start_position);
    FMOD_RESULT start(FMOD_UINT64 start_time, FMOD_UINT64 end_time,
                      FMOD_UINT64 start_position, unsigned int segment_id);
    FMOD_RESULT stop(unsigned int segment_id);
    FMOD_RESULT update();
    FMOD_RESULT pause();
    FMOD_RESULT unpause(FMOD_UINT64 unpause_time);
    FMOD_RESULT seek(FMOD_SINT64 delta, FMOD_UINT64 seek_time,
                     FMOD_UINT64 min_delay);
    FMOD_RESULT setEndTime(FMOD_UINT64 end_time);
    FMOD_RESULT getOpenState(FMOD_OPENSTATE *openstate, bool *starving);

    virtual void setSegmentID(unsigned int id) { }
    virtual bool isUsingSoundBank(SoundBank* soundbank) = 0;

    static const FMOD_MODE SOUND_MODE;

protected:
    virtual FMOD_RESULT releaseInternal(const PlaybackHelper *helper) = 0;
    virtual FMOD_RESULT cacheSound(const PlaybackHelper *helper,
                                   unsigned int startposition) = 0;
    virtual FMOD_RESULT updateSound(FMOD_OPENSTATE *openstate, bool *starving) = 0;
    virtual FMOD_RESULT playSound(const PlaybackHelper *helper,
                                  Channel **channel) const = 0;
    virtual FMOD_RESULT getSoundMode(FMOD_MODE *mode) const = 0;
    virtual FMOD_RESULT getSoundLength(unsigned int *length,
                                       FMOD_TIMEUNIT units) const = 0;
    virtual FMOD_RESULT getFrequency(float *frequency) const = 0;

private:
    const PlaybackHelper *m_helper;
    PlayModeState* m_state;
    Channel *m_channel;
    FMOD_UINT64 m_start_time;
    FMOD_UINT64 m_end_time;
    FMOD_UINT64 m_start_position;
    FMOD_OPENSTATE m_openstate;
    bool m_starving;
};

class SampleContainer;

class PlayMode
{
public:
    /* THIS IS WRITTEN TO THE FEV AND THE FDP!
       Don't change this list other than by adding things to the end!
    */
    enum ID
    {
        Sequential,
        Random,
        RandomNoRepeat,
        Shuffled,
        SequentialGlobal,
        RandomNoRepeatGlobal,
        ShuffleGlobal
    };

    static FMOD_RESULT create(int id, int sample_count, PlayMode** playmode);

    FMOD_RESULT createState(int sample_count, PlayModeState** state);

    virtual ID id() const = 0;
    virtual void release() = 0;
    virtual FMOD_RESULT reset() = 0;
    virtual FMOD_RESULT clone(PlayMode** copy) const = 0;

protected:
    // The calling code ensures sample_count > 0
    virtual FMOD_RESULT createStateImpl(int sample_count, PlayModeState** state) = 0;
};

class PlayModeSequential : public PlayMode
{
public:
    static PlayModeSequential* instance()
    {
        static PlayModeSequential s_instance;
        return &s_instance;
    }

    // PlayMode
    ID id() const { return PlayMode::Sequential; }
    void release() { } // this class is a singleton
    FMOD_RESULT reset() { return FMOD_OK; }
    FMOD_RESULT clone(PlayMode** copy) const;

protected:
    FMOD_RESULT createStateImpl(int sample_count, PlayModeState** state);

private:
    PlayModeSequential() { } // this class is a singleton
};

class PlayModeRandom : public PlayMode
{
public:
    static PlayModeRandom* instance()
    {
        static PlayModeRandom s_instance;
        return &s_instance;
    }

    // PlayMode
    ID id() const { return PlayMode::Random; }
    void release() { } // this class is a singleton
    FMOD_RESULT reset() { return FMOD_OK; }
    FMOD_RESULT clone(PlayMode** copy) const;

protected:
    FMOD_RESULT createStateImpl(int sample_count, PlayModeState** state);

private:
    PlayModeRandom() { } // this class is a singleton
};

class PlayModeRandomNoRepeat : public PlayMode
{
public:
    static PlayModeRandomNoRepeat* instance()
    {
        static PlayModeRandomNoRepeat s_instance;
        return &s_instance;
    }

    // PlayMode
    ID id() const { return PlayMode::RandomNoRepeat; }
    void release() { } // this class is a singleton
    FMOD_RESULT reset() { return FMOD_OK; }
    FMOD_RESULT clone(PlayMode** copy) const;

protected:
    FMOD_RESULT createStateImpl(int sample_count, PlayModeState** state);

private:
    PlayModeRandomNoRepeat() { } // this class is a singleton
};

class PlayModeShuffled : public PlayMode
{
public:
    static PlayModeShuffled* instance()
    {
        static PlayModeShuffled s_instance;
        return &s_instance;
    }

    // PlayMode
    ID id() const { return PlayMode::Shuffled; }
    void release() { } // this class is a singleton
    FMOD_RESULT reset() { return FMOD_OK; }
    FMOD_RESULT clone(PlayMode** copy) const;

protected:
    FMOD_RESULT createStateImpl(int sample_count, PlayModeState** state);

private:
    PlayModeShuffled() { } // this class is a singleton
};

#if defined(PLATFORM_WINDOWS) || defined(PLATFORM_XENON)
#pragma warning(push)
// "'this' : used in base member initializer list" is OK, as these classes'
// State constructors just store a parent reference without using it
#pragma warning(disable: 4355)
#endif

class PlayModeSequentialGlobal : public PlayMode
{
public:
    static FMOD_RESULT create(int sample_count,
                              PlayModeSequentialGlobal** playmode);

    // PlayMode
    ID id() const { return PlayMode::SequentialGlobal; }
    void release() { m_state.decRef(); }
    FMOD_RESULT reset();
    FMOD_RESULT clone(PlayMode** copy) const;

protected:
    FMOD_RESULT createStateImpl(int sample_count, PlayModeState** state);

private:
    // this is private to enforce use of the create method
    PlayModeSequentialGlobal() : m_state(*this) { }

    class State : public PlayModeState
    {
    public:
        State(PlayModeSequentialGlobal& parent)
            : m_index(0), m_count(0), m_parent(parent) { }

        // PlayModeState
        int index() const { return m_index; }
        int count() const { return m_count; }
        int parentID() const { return m_parent.id(); }
        FMOD_RESULT nextState();
        void release() { FMOD_Memory_Free(&m_parent); }

    private:
        int m_index;
        int m_count;

        PlayModeSequentialGlobal& m_parent;

        friend class PlayModeSequentialGlobal;
    };

    State m_state;
};

class PlayModeRandomNoRepeatGlobal : public PlayMode
{
public:
    static FMOD_RESULT create(int sample_count,
                              PlayModeRandomNoRepeatGlobal** playmode);

    // PlayMode
    ID id() const { return PlayMode::RandomNoRepeatGlobal; }
    void release() { m_state.decRef(); }
    FMOD_RESULT reset();
    FMOD_RESULT clone(PlayMode** copy) const;

protected:
    FMOD_RESULT createStateImpl(int sample_count, PlayModeState** state);

private:
    // this is private to enforce use of the create method
    PlayModeRandomNoRepeatGlobal() : m_state(*this) { }

    friend class State;

    class State : public PlayModeState
    {
    public:
        State(PlayModeRandomNoRepeatGlobal& parent)
            : m_index(0), m_count(0), m_parent(parent) { }

        // PlayModeState
        int index() const { return m_index; }
        int count() const { return m_count; }
        int parentID() const { return m_parent.id(); }
        FMOD_RESULT nextState();
        void release() { FMOD_Memory_Free(&m_parent); }

    private:
        int m_index;
        int m_count;

        PlayModeRandomNoRepeatGlobal& m_parent;

        friend class PlayModeRandomNoRepeatGlobal;
    };

    State m_state;
};

class PlayModeShuffleGlobal : public PlayMode
{
public:
    static FMOD_RESULT create(int sample_count,
                              PlayModeShuffleGlobal** playmode);

    // PlayMode
    ID id() const { return PlayMode::ShuffleGlobal; }
    void release() { m_state.decRef(); }
    FMOD_RESULT reset();
    FMOD_RESULT clone(PlayMode** copy) const;

protected:
    FMOD_RESULT createStateImpl(int sample_count, PlayModeState** state);

private:
    // this is private to enforce use of the create method
    PlayModeShuffleGlobal() : m_state(*this) { }

    class State : public PlayModeState
    {
    public:
        State(PlayModeShuffleGlobal& parent)
            : m_index(0), m_count(0), m_shuffle_table(0), m_parent(parent) { }

        // PlayModeState
        int index() const;
        int count() const { return m_count; }
        int parentID() const { return m_parent.id(); }
        FMOD_RESULT nextState();
        void release();

    private:
        int m_index;
        int m_count;
        int* m_shuffle_table;

        PlayModeShuffleGlobal& m_parent;

        friend class PlayModeShuffleGlobal;
    };

    State m_state;
};

#ifdef PLATFORM_WINDOWS
#pragma warning(pop) // re-enable warning 4355
#endif

class SampleContainer
{
public:
    SampleContainer() : m_playmode(PlayModeRandom::instance()) { }
    virtual ~SampleContainer() { }

    virtual FMOD_RESULT init(PlayMode* playmode);
    virtual FMOD_RESULT release()
    {
        if(m_playmode)
        {
            m_playmode->release();
        }

        return FMOD_OK;
    }

    virtual PlayMode*       getPlayMode() const { return m_playmode; }
    virtual FMOD_RESULT     createInstance(SampleContainerInstance **instance,
                                           PlayModeState *state) const;

    virtual bool            isEmpty() const = 0;
    virtual int             sampleCount() const = 0;

protected:
    virtual FMOD_RESULT     createInstance(int sample_index,
                                           SampleContainerInstance **instance) const = 0;

    PlayMode*               m_playmode;
};

class Quantization
{
private:
    static const unsigned int BEAT_FLAG;
    static const unsigned int BAR_FLAG;
    static const unsigned int FREE_FLAG;

public:
    Quantization() : m_bits(0) { }

    static Quantization fromTransitionType(const TransitionType &transition);

    bool beat() const { return (m_bits & BEAT_FLAG) != 0; }
    bool bar() const { return (m_bits & BAR_FLAG) != 0; }
    bool free() const { return (m_bits & FREE_FLAG) != 0; }

    Quantization &setBeat(bool b)
    {
        setBits(b, BEAT_FLAG);

        return *this;
    }

    Quantization &setBar(bool b)
    {
        setBits(b, BAR_FLAG);

        return *this;
    }

    Quantization &setFree(bool b)
    {
        setBits(b, FREE_FLAG);

        return *this;
    }

private:
    void setBits(bool set, unsigned int bits)
    {
        m_bits = set ? (m_bits | bits) : (m_bits & ~bits);
    }

    unsigned int m_bits;
};

class TransitionInfo
{
public:
    TransitionInfo() : m_type(), m_time(0) { }
    TransitionInfo(const TransitionType &type, FMOD_UINT64 time)
        : m_type(type), m_time(time)
    { }

    const TransitionType &type() const { return m_type; }
    FMOD_UINT64 time() const { return m_time; }

private:
    TransitionType m_type;
    FMOD_UINT64 m_time;
};

class SegmentInstance
{
public:
    SegmentInstance();

    FMOD_RESULT cache(FMOD_UINT64 time);
    FMOD_RESULT update(const SegmentInstance *prev);

    virtual FMOD_RESULT init(const PlaybackHelper *helper,
                             const Segment *segment,
                             SampleContainerInstance *container);
    virtual FMOD_RESULT release();

    enum State
    {
        Empty,
        Loading,
        ScheduledToPlay,
        Playing,
        ZeroLength,
        Ending,
        Finished
    };

    FMOD_RESULT getPosition(FMOD_UINT64 current_time,
                            FMOD_UINT64 &position) const;
    FMOD_RESULT getLength(FMOD_UINT64 &length);
    FMOD_RESULT pause();
    FMOD_RESULT stop();
    FMOD_RESULT unpause(FMOD_UINT64 unpause_time);
    FMOD_RESULT seek(FMOD_SINT64 delta, FMOD_UINT64 seek_time,
                     FMOD_UINT64 min_delay);
    FMOD_RESULT setEndTime(FMOD_UINT64 end_time);

    const SampleContainerInstance *getContainer() const { return m_container; }
    FMOD_RESULT     getStarving(bool *starving) const;
    State           getState() const        { return m_state; }
    const Segment  *getSegment() const      { return m_segment; }
    FMOD_UINT64     getStartTime() const    { return m_start_time; }
    TransitionInfo  getTransition() const;

    bool isUsingSoundBank(SoundBank* soundbank);

private:
    const PlaybackHelper *m_helper;
    SampleContainerInstance *m_container;
    const Segment      *m_segment;
    FMOD_UINT64         m_start_time;
    FMOD_UINT64         m_end_time;
    FMOD_UINT64         m_start_position;
    State               m_state;

    FMOD_RESULT start(const SegmentInstance *prev);
    void        syncToEnd(const SegmentInstance *prev);
    FMOD_RESULT startTimeline();
    FMOD_RESULT endTimeline();
};

class Segment
{
public:
	struct TimeSignature
	{
        TimeSignature()
            : upper(0), lower(0)
        { }

        TimeSignature(unsigned char u, unsigned char l)
            : upper(u), lower(l)
        { }

        bool operator!=(const TimeSignature &other)
        {
            return upper != other.upper || lower != other.lower;
        }

		unsigned char upper;
		unsigned char lower;
	};

	Segment( unsigned int id = 0 )
		: m_id( id )
	{ }

	virtual ~Segment() { }

    virtual FMOD_RESULT init();
    virtual FMOD_RESULT release();

	unsigned int getID() const { return m_id; }
    bool hasLength() const { return getLengthInSeconds() > 0; }
    bool isEmpty() const { return getContainer()->isEmpty(); }
    FMOD_RESULT reset();

    virtual FMOD_RESULT createInstance(const PlaybackHelper *helper,
                                       SegmentInstance **instance,
                                       const SegmentInstance *prev) const;

	virtual TimeSignature getTimeSignature() const = 0;
	virtual float getBeatsPerMinute() const = 0;
	virtual float getLengthInSeconds() const = 0;
	virtual unsigned int getStepSequence() const = 0;
    virtual unsigned int getTheme() const = 0;
	virtual unsigned int getTimeline() const = 0;

    static FMOD_UINT64 F_API quantizeTime(bool next, FMOD_UINT64 time,
                                          Quantization quantization,
                                          FMOD_UINT64 start_time,
                                          float beatsperminute,
                                          unsigned int outputrate,
                                          const TimeSignature &time_signature,
                                          unsigned int stepsequence,
                                          Quantization *matches = 0);

protected:
	void setID( unsigned int id ) { m_id = id; }

    virtual const SampleContainer *getContainer() const = 0;

private:
	unsigned int m_id;
};

class MusicEntityListing
{
public:
    MusicEntityListing()
        : m_count(0), m_listing(0)
    { }

	MusicEntityListing( int count, const FMOD_MUSIC_ENTITY* listing )
		: m_count(count), m_listing(listing)
	{ }

    void initialize();

    bool isEmpty() const { return m_count == 0; }

    bool validate( const FMOD_MUSIC_ENTITY* entity ) const;
	
    const FMOD_MUSIC_ENTITY* findFirst( const char* filter = 0 ) const { return find(first(), filter); }
    const FMOD_MUSIC_ENTITY* findNext( const FMOD_MUSIC_ENTITY* start,  const char* filter = 0 ) const { return find(start+1, filter); }

private:
    const FMOD_MUSIC_ENTITY* at( int index ) const { return m_listing + index; }
    const FMOD_MUSIC_ENTITY* first() const { return at(0); }
    const FMOD_MUSIC_ENTITY* last() const { return at(m_count); }
    const FMOD_MUSIC_ENTITY* find( const FMOD_MUSIC_ENTITY* start, const char* filter = 0 ) const;

	int m_count;
	const FMOD_MUSIC_ENTITY *m_listing;
};

class CueRepository
{
    DECLARE_MEMORYTRACKER

public:
    virtual ~CueRepository() { }

    virtual bool cueExists(unsigned int id) const = 0;
    virtual MusicEntityListing getMusicEntityListing() const { return MusicEntityListing(); }

    static CueRepository* repository();

protected:
    CueRepository() { }
};

class ParameterRepository
{
    DECLARE_MEMORYTRACKER

public:
	virtual ~ParameterRepository() { }

	virtual Parameter* getParameter( unsigned int id ) const = 0;
    virtual MusicEntityListing getMusicEntityListing() const { return MusicEntityListing(); }

	static ParameterRepository* repository();

protected:
	ParameterRepository() { }
};

class SceneRepository
{
    DECLARE_MEMORYTRACKER

public:
	virtual ~SceneRepository() { }

	virtual Scene* getScene( unsigned int id ) const = 0;

	static SceneRepository* repository();

protected:
	SceneRepository() { }
};

class ThemeRepository
{
    DECLARE_MEMORYTRACKER

public:
	virtual ~ThemeRepository() { }

	virtual Theme* getTheme( unsigned int id ) const = 0;

	static ThemeRepository* repository();

protected:
	ThemeRepository() { }
};

class TimelineRepository
{
    DECLARE_MEMORYTRACKER

public:
	virtual ~TimelineRepository() { }

	virtual Timeline* getTimeline( unsigned int id ) const = 0;

	static TimelineRepository* repository();

protected:
	TimelineRepository() { }
};

class SegmentRepository
{
    DECLARE_MEMORYTRACKER

public:
	virtual ~SegmentRepository() { }

	virtual Segment* getSegment( unsigned int id ) const = 0;

    virtual FMOD_RESULT loadSoundData(FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE mode) = 0;
    virtual FMOD_RESULT freeSoundData(bool waituntilready) = 0;

    virtual FMOD_RESULT reset() = 0;

    virtual FMOD_RESULT getInfo(FMOD_MUSIC_INFO* info) = 0;

	static SegmentRepository* repository();

protected:
	SegmentRepository() { }
};

class LinkRepository
{
    DECLARE_MEMORYTRACKER

public:
	virtual ~LinkRepository() { }

	virtual Link* getLink( unsigned int id ) const = 0;
	virtual FMOD_RESULT getLinksFromSegment( unsigned int id, unsigned int* links, int& count ) const = 0;

	static LinkRepository* repository();

protected:
	LinkRepository() { }
};

class CoreFactory
{
public:
	virtual ~CoreFactory() { }

    virtual CueRepository* getCueRepository() const = 0;
	virtual ParameterRepository* getParameterRepository() const = 0;
	virtual SceneRepository* getSceneRepository() const = 0;
	virtual ThemeRepository* getThemeRepository() const = 0;
	virtual TimelineRepository *getTimelineRepository() const = 0;
	virtual SegmentRepository* getSegmentRepository() const = 0;
	virtual LinkRepository* getLinkRepository() const = 0;
};

void Composition_SetCoreFactory( CoreFactory* factory );
CoreFactory* Composition_GetCoreFactory();

}

#endif

#endif // _FMOD_COMPOSITIONCORE_H
