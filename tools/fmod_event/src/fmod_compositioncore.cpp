#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#include "fmod_autocleanup.h"
#include "fmod_compositioncore.h"
#include "fmod_debug.h"
#include "fmod_eventsystemi.h"

#include <stdlib.h>

namespace FMOD
{


static CoreFactory *g_corefactory = 0;

static bool channelValid(Channel *channel)
{
    if(!channel)
    {
        return false;
    }

    FMOD_MODE mode;
    FMOD_RESULT result = channel->getMode(&mode);

    if(result != FMOD_OK)
    {
        return false;
    }

    return true;
}

static void makeShuffleTable(int *shufflelist, int count)
{
    int i;

    for (i = 0; i < count ; ++i)
    {
        shufflelist[i] = i;
    }

    for (i = count - 1; i > 0; --i)
    {
        int index = rand() % i;
        int tmp = shufflelist[i];
        shufflelist[i] = shufflelist[index];
        shufflelist[index] = tmp;
    }
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT Scene::getMemoryUsedImpl(MemoryTracker *tracker)
{
	return FMOD_OK;
}

#endif

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT Theme::getMemoryUsedImpl(MemoryTracker *tracker)
{
	return FMOD_OK;
}

#endif

void Timeline::startInstance( FMOD_UINT64 start_time, SegmentInstance* instigator )
{
    if(m_numinstances == 0)
    {
        m_start_time = start_time;
    }

    if(m_controller == 0)
    {
        m_controller = instigator;
    }

    ++m_numinstances;

    FLOG((FMOD_DEBUG_LEVEL_HINT, __FILE__, __LINE__,
         "Timeline::startInstance",
         "this = %p, instigator = %p, m_numinstances = %d, m_start_time = %lld\n",
         this, instigator, m_numinstances, m_start_time));
}

void Timeline::endInstance( SegmentInstance* instigator )
{
    --m_numinstances;

    if(m_controller == instigator || m_numinstances == 0)
    {
        m_controller = 0;
    }

    FLOG((FMOD_DEBUG_LEVEL_HINT, __FILE__, __LINE__,
         "Timeline::endInstance", "this = %p, instigator = %p, m_numinstances = %d\n",
         this, instigator, m_numinstances));
}

void Timeline::adjustStart( FMOD_UINT64 delta, SegmentInstance* instigator )
{
    if(m_numinstances > 0)
    {
        if(m_controller == 0)
        {
            m_controller = instigator;
        }

        if(m_controller == instigator)
        {
            m_start_time += delta;
        }
    }
}

FMOD_UINT64 Timeline::getPosition( FMOD_UINT64 time ) const
{
    if(m_numinstances > 0 && m_start_time <= time)
    {
        return time - m_start_time;
    }
    else
    {
        return 0;
    }
}

const FMOD_MODE SampleContainerInstance::SOUND_MODE = FMOD_SOFTWARE |
                                                      FMOD_2D |
                                                      FMOD_LOOP_OFF |
                                                      FMOD_NONBLOCKING |
                                                      FMOD_IGNORETAGS |
                                                      FMOD_CREATESTREAM;

FMOD_RESULT SampleContainerInstance::release()
{
    CHECK_RESULT(releaseInternal(m_helper));

    if(m_state)
    {
        m_state->decRef();
    }

    if(channelValid(m_channel))
    {
        CHECK_RESULT(m_channel->stop());
    }

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}

void SampleContainerInstance::setState(PlayModeState *state)
{
    m_state = state;
    m_state->incRef();
}

FMOD_RESULT SampleContainerInstance::cache(FMOD_UINT64 start_time, FMOD_UINT64 end_time,
                                           FMOD_UINT64 start_position)
{
    m_start_time = start_time;
    m_end_time = end_time;
    m_start_position = start_position;

    float position_sec = m_helper->calcSeconds(m_start_position);
    unsigned int position = (unsigned int)(position_sec * 1000.0f + 0.5f);

    CHECK_RESULT(cacheSound(m_helper, position));

    return FMOD_OK;
}

FMOD_RESULT SampleContainerInstance::start(FMOD_UINT64 start_time, FMOD_UINT64 end_time,
                                           FMOD_UINT64 start_position, unsigned int segment_id)
{
    m_start_time = start_time;
    m_end_time = end_time;
    m_start_position = start_position;

    CHECK_RESULT(playSound(m_helper, &m_channel));

    if(m_channel)
    {
        // set the start position
        FMOD_MODE mode;
        CHECK_RESULT(getSoundMode(&mode));
        if((mode & FMOD_CREATESAMPLE) || (mode & FMOD_CREATECOMPRESSEDSAMPLE))
        {
            unsigned int position_max;
            CHECK_RESULT(getSoundLength(&position_max, FMOD_TIMEUNIT_MS));
            position_max -= 1;

            float position_sec = m_helper->calcSeconds(m_start_position);
            unsigned int position_ms = (unsigned int)(position_sec * 1000.0f + 0.5f);
            position_ms = FMOD_MIN(position_ms, position_max);

            CHECK_RESULT(m_channel->setPosition(position_ms, FMOD_TIMEUNIT_MS));
        }

        // set the start time
        FMOD_UINT64P tmp;
        tmp.mValue = m_start_time + m_start_position;
        CHECK_RESULT(m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                         tmp.mHi, tmp.mLo));

        // unpause the channel
        CHECK_RESULT(m_channel->setPaused(m_helper->getPaused()));
    }

    CHECK_RESULT(m_helper->fireChannelCreated(segment_id, m_channel));

    return FMOD_OK;
}

FMOD_RESULT SampleContainerInstance::stop(unsigned int segment_id)
{
    if(channelValid(m_channel))
    {
        CHECK_RESULT(m_channel->stop());
    }

    CHECK_RESULT(m_helper->fireChannelDestroyed(segment_id, m_channel));

    return FMOD_OK;
}

FMOD_RESULT SampleContainerInstance::update()
{
    CHECK_RESULT(updateSound(&m_openstate, &m_starving));

    if(!m_channel)
    {
        // playback hasn't started yet

        if(m_helper->getCurrentTime() > m_start_time)
        {
            // we didn't start in time
            m_starving = true;
        }
    }

    return FMOD_OK;
}

FMOD_RESULT SampleContainerInstance::pause()
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
          "SampleContainerInstance::pause", "Pausing\n"));

    if(channelValid(m_channel))
    {
        CHECK_RESULT(m_channel->setPaused(true));
    }

    return FMOD_OK;
}

FMOD_RESULT SampleContainerInstance::unpause(FMOD_UINT64 unpause_time)
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
          "SampleContainerInstance::unpause",
          "Unpausing: this = %p, unpause_time = %lld, start_time = %lld\n",
          this, unpause_time, m_start_time));

    FMOD_UINT64 delta = unpause_time - m_helper->getPauseTime();

    if(channelValid(m_channel))
    {
        if(m_start_time > m_helper->getPauseTime())
        {
            // channel was not playing when we were paused
            FMOD_UINT64P delay;
            delay.mValue = m_start_time + delta;
            CHECK_RESULT(m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                             delay.mHi, delay.mLo));

            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "SampleContainerInstance::unpause",
                  "Unpausing (start_time > pause_time): this = %p, delay = %lld\n",
                  this, delay.mValue));
        }
        else
        {
            // channel was playing when we were paused

            // pause_pos = attempted pause position
            FMOD_UINT64 pause_pos = m_helper->getPauseTime() - m_start_time;

            // get the sound frequency
            float frequency;
            CHECK_RESULT(getFrequency(&frequency));

            // get the channel's real position
            unsigned int pos;
            CHECK_RESULT(m_channel->getPosition(&pos, FMOD_TIMEUNIT_PCM));

            // real_pos = channel position in output samples when paused
            FMOD_UINT64 real_pos = m_helper->calcSamples(pos / frequency);

            FMOD_UINT64P delay;
            delay.mValue = unpause_time + real_pos - pause_pos;
            CHECK_RESULT(m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                             delay.mHi, delay.mLo));
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "SampleContainerInstance::unpause",
                  "Unpausing (start_time <= pause_time): this = %p, delay = %lld\n",
                  this, delay.mValue));
        }
    }

    m_start_time += delta;
    m_end_time += delta;

    if(channelValid(m_channel))
    {
        CHECK_RESULT(m_channel->setPaused(false));
    }

    return FMOD_OK;
}

FMOD_RESULT SampleContainerInstance::seek(FMOD_SINT64 delta, FMOD_UINT64 seek_time,
                                          FMOD_UINT64 min_delay)
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
          "SampleContainerInstance::seek",
          "delta = %lld, seek_time = %lld, min_delay = %lld, outputrate = %ld\n",
          delta, seek_time, min_delay, m_helper->getOutputRate()));

    if(seek_time > min_delay)
    {
        return FMOD_ERR_INTERNAL;
    }

    if(!channelValid(m_channel))
    {
        return FMOD_OK;
    }

    FMOD_UINT64 seek_gap = min_delay - seek_time;

    if(m_start_time > seek_time)
    {
        // channel is not yet playing
        FMOD_UINT64P start;
        start.mValue = m_start_time - delta;

        // compensate for gap between seek_time and min_delay
        start.mValue += seek_gap;

        if(start.mValue >= min_delay)
        {
            // set channel to play some time in the future
            CHECK_RESULT(m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                             start.mHi, start.mLo));
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "SampleContainerInstance::seek",
                  "setting channel delay to %lld\n", start.mValue));
        }
        else
        {
            // start time is in the past
            // we need to seek in the channel, but that would require disk access.
            // for now, just start ASAP
            start.mValue = min_delay;
            CHECK_RESULT(m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                             start.mHi, start.mLo));
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "SampleContainerInstance::seek",
                  "setting channel delay to %lld\n", start.mValue));
        }
    }
    else
    {
        // channel is already playing
        // seek within the channel
        float frequency;
        unsigned int length, position;

        // seek from the theoretical position, rather than the actual position
        // (since we're doing a setPosition anyway)
        FMOD_UINT64 position_dsp = seek_time - m_start_time;
        if(delta >= 0 || (FMOD_UINT64)(-delta) <= position_dsp)
        {
            position_dsp += delta;
        }
        else
        {
            position_dsp = 0;
        }

        CHECK_RESULT(getSoundLength(&length, FMOD_TIMEUNIT_PCM));
        CHECK_RESULT(getFrequency(&frequency));

        position = (unsigned int)(m_helper->calcSeconds(position_dsp) * frequency + 0.5f);
#ifdef FMOD_DEBUG
        if(position > length - 1)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "SampleContainerInstance::seek",
                  "position > length - 1 (position = %d, length - 1 = %d, delta = %lld)\n",
                  position, length - 1, delta));
        }
#endif
        position = FMOD_MIN(position, length - 1);

        CHECK_RESULT(m_channel->setPosition(position, FMOD_TIMEUNIT_PCM));

        // start as soon as possible
        FMOD_UINT64P start;
        start.mValue = min_delay;
        CHECK_RESULT(m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_START,
                                         start.mHi, start.mLo));
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "SampleContainerInstance::seek",
              "setting channel delay to %lld\n", start.mValue));
    }

    m_start_time -= delta;
    m_end_time -= delta;

    // compensate for gap between seek_time and min_delay
    m_start_time += seek_gap;
    m_end_time += seek_gap;

    return FMOD_OK;
}

FMOD_RESULT SampleContainerInstance::setEndTime(FMOD_UINT64 end_time)
{
    m_end_time = end_time;

    if(m_end_time < m_start_time)
    {
        m_end_time = m_start_time;
    }

    if(channelValid(m_channel))
    {
        FMOD_UINT64P tmp;
        tmp.mValue = m_end_time;
        CHECK_RESULT(m_channel->setDelay(FMOD_DELAYTYPE_DSPCLOCK_END, tmp.mHi, tmp.mLo));
    }

    return FMOD_OK;
}

FMOD_RESULT SampleContainerInstance::getOpenState(FMOD_OPENSTATE *openstate, bool *starving)
{
    if(openstate)
    {
        *openstate = m_openstate;
    }

    if(starving)
    {
        *starving = m_starving;
    }

    return FMOD_OK;
}

class PlayModeNullState : public PlayModeState
{
public:
    static PlayModeNullState* instance()
    {
        static PlayModeNullState s_instance;
        return &s_instance;
    }

    // PlayModeState
    int index() const { return -1; }
    int count() const { return 0; }
    int parentID() const { return -1; }
    FMOD_RESULT nextState() { return FMOD_OK; }
    void release() { }

private:
    PlayModeNullState() { } // this class is a singleton
};

FMOD_RESULT PlayMode::create(int id, int sample_count,
                             PlayMode** playmode)
{
    if(id == Sequential)
    {
        *playmode = PlayModeSequential::instance();
    }
    else if(id == Random)
    {
        *playmode = PlayModeRandom::instance();
    }
    else if(id == RandomNoRepeat)
    {
        *playmode = PlayModeRandomNoRepeat::instance();
    }
    else if(id == Shuffled)
    {
        *playmode = PlayModeShuffled::instance();
    }
    else if(id == SequentialGlobal)
    {
        PlayModeSequentialGlobal* temp;
        CHECK_RESULT(PlayModeSequentialGlobal::create(sample_count, &temp));
        *playmode = temp;
    }
    else if(id == RandomNoRepeatGlobal)
    {
        PlayModeRandomNoRepeatGlobal* temp;
        CHECK_RESULT(PlayModeRandomNoRepeatGlobal::create(sample_count, &temp));
        *playmode = temp;
    }
    else if(id == ShuffleGlobal)
    {
        PlayModeShuffleGlobal* temp;
        CHECK_RESULT(PlayModeShuffleGlobal::create(sample_count, &temp));
        *playmode = temp;
    }
    else
    {
        // unrecognised play mode
        return FMOD_ERR_INTERNAL;
    }

    return FMOD_OK;
}

FMOD_RESULT PlayMode::createState(int sample_count, PlayModeState** state)
{
    if(sample_count > 0)
    {
        CHECK_RESULT(createStateImpl(sample_count, state));
    }
    else
    {
        *state = PlayModeNullState::instance();
    }

    return FMOD_OK;
}

class PlayModeSequentialState : public PlayModeState
{
public:
    int index() const { return m_index; }
    int count() const { return m_count; }
    int parentID() const { return PlayMode::Sequential; }
    FMOD_RESULT nextState()
    {
        m_index = (m_index + 1) % m_count;
        return FMOD_OK;
    }
    void release() { FMOD_Memory_Free(this); }

private:
    PlayModeSequentialState() : m_index(-1), m_count(0) { }

    FMOD_RESULT init(int count)
    {
        m_index = 0;
        m_count = count;

        return FMOD_OK;
    }

    int m_index;
    int m_count;

    friend class PlayModeSequential;
};

FMOD_RESULT PlayModeSequential::clone(PlayMode** copy) const
{
    *copy = instance();
    return FMOD_OK;
}

FMOD_RESULT PlayModeSequential::createStateImpl(int sample_count,
                                                PlayModeState** state)
{
    PlayModeSequentialState* temp = FMOD_Object_Alloc(PlayModeSequentialState);
    if(!temp)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<PlayModeSequentialState> tempCleanup(temp);

    CHECK_RESULT(temp->init(sample_count));

    *state = tempCleanup.releasePtr();

    return FMOD_OK;
}

class PlayModeRandomState : public PlayModeState
{
public:
    int index() const { return m_index; }
    int count() const { return m_count; }
    int parentID() const { return PlayMode::Random; }
    FMOD_RESULT nextState()
    {
        m_index = rand() % m_count;
        return FMOD_OK;
    }
    void release() { FMOD_Memory_Free(this); }

private:
    PlayModeRandomState() : m_index(-1), m_count(0) { }

    FMOD_RESULT init(int count)
    {
        m_count = count;
        m_index = -1;
        CHECK_RESULT(nextState());

        return FMOD_OK;
    }

    int m_index;
    int m_count;

    friend class PlayModeRandom;
};

FMOD_RESULT PlayModeRandom::clone(PlayMode** copy) const
{
    *copy = instance();
    return FMOD_OK;
}

FMOD_RESULT PlayModeRandom::createStateImpl(int sample_count,
                                            PlayModeState** state)
{
    PlayModeRandomState* temp = FMOD_Object_Alloc(PlayModeRandomState);
    if(!temp)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<PlayModeRandomState> tempCleanup(temp);

    CHECK_RESULT(temp->init(sample_count));

    *state = tempCleanup.releasePtr();

    return FMOD_OK;
}

class PlayModeRandomNoRepeatState : public PlayModeState
{
public:
    int index() const { return m_index; }
    int count() const { return m_count; }
    int parentID() const { return PlayMode::RandomNoRepeat; }
    FMOD_RESULT nextState()
    {
        int newindex = rand() % m_count;

        if(newindex == m_index)
        {
            newindex = (newindex + 1) % m_count;
        }

        m_index = newindex;

        return FMOD_OK;
    }
    void release() { FMOD_Memory_Free(this); }

private:
    PlayModeRandomNoRepeatState() : m_index(-1), m_count(0) { }

    FMOD_RESULT init(int count)
    {
        m_count = count;
        m_index = -1;
        CHECK_RESULT(nextState());

        return FMOD_OK;
    }

    int m_index;
    int m_count;

    friend class PlayModeRandomNoRepeat;
};

FMOD_RESULT PlayModeRandomNoRepeat::clone(PlayMode** copy) const
{
    *copy = instance();
    return FMOD_OK;
}

FMOD_RESULT PlayModeRandomNoRepeat::createStateImpl(int sample_count,
                                                    PlayModeState** state)
{
    PlayModeRandomNoRepeatState* temp = FMOD_Object_Alloc(PlayModeRandomNoRepeatState);
    if(!temp)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<PlayModeRandomNoRepeatState> tempCleanup(temp);

    CHECK_RESULT(temp->init(sample_count));

    *state = tempCleanup.releasePtr();

    return FMOD_OK;
}

class PlayModeShuffledState : public PlayModeState
{
public:
    int index() const { return m_shuffle_table[m_index]; }
    int count() const { return m_count; }
    int parentID() const { return PlayMode::Shuffled; }
    FMOD_RESULT nextState()
    {
        ++m_index;

        if(m_index >= m_count)
        {
            makeShuffleTable(m_shuffle_table, m_count);
            m_index = 0;
        }

        return FMOD_OK;
    }
    void release() { FMOD_Memory_Free(this); }

private:
    PlayModeShuffledState() : m_index(-1), m_count(0), m_shuffle_table(0) { }

    FMOD_RESULT init(int count)
    {
        m_count = count;
        m_index = 0;

        m_shuffle_table = (int*)FMOD_Memory_Alloc(sizeof(*m_shuffle_table) * m_count);
        if(!m_shuffle_table)
        {
            return FMOD_ERR_MEMORY;
        }

        makeShuffleTable(m_shuffle_table, m_count);

        return FMOD_OK;
    }

    int m_index;
    int m_count;
    int* m_shuffle_table;

    friend class PlayModeShuffled;
};

FMOD_RESULT PlayModeShuffled::clone(PlayMode** copy) const
{
    *copy = instance();
    return FMOD_OK;
}

FMOD_RESULT PlayModeShuffled::createStateImpl(int sample_count,
                                              PlayModeState** state)
{
    PlayModeShuffledState* temp = FMOD_Object_Alloc(PlayModeShuffledState);
    if(!temp)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<PlayModeShuffledState> tempCleanup(temp);

    CHECK_RESULT(temp->init(sample_count));

    *state = tempCleanup.releasePtr();

    return FMOD_OK;
}

FMOD_RESULT PlayModeSequentialGlobal::create(int sample_count,
                                             PlayModeSequentialGlobal** playmode)
{
    PlayModeSequentialGlobal* temp = FMOD_Object_Alloc(PlayModeSequentialGlobal);
    if(!temp)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<PlayModeSequentialGlobal> tempCleanup(temp);

    temp->m_state.incRef();
    temp->m_state.m_count = sample_count;

    CHECK_RESULT(temp->reset());

    *playmode = tempCleanup.releasePtr();

    return FMOD_OK;
}

FMOD_RESULT PlayModeSequentialGlobal::reset()
{
    m_state.m_index = -1; // so the next nextState call gives an index of 0
    return FMOD_OK;
}

FMOD_RESULT PlayModeSequentialGlobal::clone(PlayMode** copy) const
{
    PlayModeSequentialGlobal* temp;
    CHECK_RESULT(create(m_state.m_count, &temp));

    temp->m_state.m_index = m_state.m_index;

    *copy = temp;

    return FMOD_OK;
}

FMOD_RESULT  PlayModeSequentialGlobal::createStateImpl(int sample_count,
                                                       PlayModeState** state)
{
    // FIXME this is for Designer support; could it be done better?
    m_state.m_count = sample_count;

    CHECK_RESULT(m_state.nextState());

    *state = &m_state;

    return FMOD_OK;
}

FMOD_RESULT PlayModeSequentialGlobal::State::nextState()
{
    ++m_index;

    if(m_index >= m_count)
    {
        m_index = 0;
    }

    return FMOD_OK;
}

FMOD_RESULT PlayModeRandomNoRepeatGlobal::create(int sample_count,
                                                 PlayModeRandomNoRepeatGlobal** playmode)
{
    PlayModeRandomNoRepeatGlobal* temp = FMOD_Object_Alloc(PlayModeRandomNoRepeatGlobal);
    if(!temp)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<PlayModeRandomNoRepeatGlobal> tempCleanup(temp);

    temp->m_state.incRef();
    temp->m_state.m_count = sample_count;

    CHECK_RESULT(temp->reset());

    *playmode = tempCleanup.releasePtr();

    return FMOD_OK;
}

FMOD_RESULT PlayModeRandomNoRepeatGlobal::reset()
{
    m_state.m_index = -1; // so the next nextState call never thinks it's repeating
    return FMOD_OK;
}

FMOD_RESULT PlayModeRandomNoRepeatGlobal::clone(PlayMode** copy) const
{
    PlayModeRandomNoRepeatGlobal* temp;
    CHECK_RESULT(create(m_state.m_count, &temp));

    temp->m_state.m_index = m_state.m_index;

    *copy = temp;

    return FMOD_OK;
}

FMOD_RESULT  PlayModeRandomNoRepeatGlobal::createStateImpl(int sample_count,
                                                           PlayModeState** state)
{
    // FIXME this is for Designer support; could it be done better?
    m_state.m_count = sample_count;

    CHECK_RESULT(m_state.nextState());

    *state = &m_state;

    return FMOD_OK;
}

FMOD_RESULT PlayModeRandomNoRepeatGlobal::State::nextState()
{
    int newindex = rand() % m_count;

    if(newindex == m_index)
    {
        newindex = (newindex + 1) % m_count;
    }

    m_index = newindex;

    return FMOD_OK;
}

FMOD_RESULT PlayModeShuffleGlobal::create(int sample_count,
                                          PlayModeShuffleGlobal** playmode)
{
    PlayModeShuffleGlobal* temp = FMOD_Object_Alloc(PlayModeShuffleGlobal);
    if(!temp)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoRelease<PlayModeShuffleGlobal> tempCleanup(temp);

    temp->m_state.incRef();
    temp->m_state.m_count = sample_count;

    if(temp->m_state.m_count > 0)
    {
        int* table = (int*)FMOD_Memory_Alloc(sizeof(*table) * temp->m_state.m_count);
        temp->m_state.m_shuffle_table = table;
        if(!temp->m_state.m_shuffle_table)
        {
            return FMOD_ERR_MEMORY;
        }
        // temp->m_state.m_shuffle_table is cleaned up by PlayModeShuffleGlobal::release
    }

    CHECK_RESULT(temp->reset());

    *playmode = tempCleanup.releasePtr();

    return FMOD_OK;
}

FMOD_RESULT PlayModeShuffleGlobal::reset()
{
    makeShuffleTable(m_state.m_shuffle_table, m_state.m_count);
    m_state.m_index = -1; // so the next nextState call gives an index of 0

    return FMOD_OK;
}

FMOD_RESULT PlayModeShuffleGlobal::clone(PlayMode** copy) const
{
    PlayModeShuffleGlobal* temp;
    CHECK_RESULT(create(m_state.m_count, &temp));

    if(m_state.m_count > 0)
    {
        FMOD_memcpy(temp->m_state.m_shuffle_table, m_state.m_shuffle_table,
                    sizeof(*m_state.m_shuffle_table) * m_state.m_count);
    }
    temp->m_state.m_index = m_state.m_index;

    *copy = temp;

    return FMOD_OK;
}

FMOD_RESULT  PlayModeShuffleGlobal::createStateImpl(int sample_count,
                                                    PlayModeState** state)
{
    // FIXME this is for Designer support; could it be done better?
    //       maybe override createStateImpl in ExtPlayModeShuffleGlobal?
    if(sample_count > m_state.m_count)
    {
        // reallocate shuffle table
        if(m_state.m_shuffle_table)
        {
            FMOD_Memory_Free(m_state.m_shuffle_table);
        }

        m_state.m_shuffle_table =
            (int*)FMOD_Memory_Alloc(sizeof(*m_state.m_shuffle_table) * sample_count);
        if(!m_state.m_shuffle_table)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    if(sample_count != m_state.m_count)
    {
        m_state.m_count = sample_count;
        CHECK_RESULT(reset());
    }

    CHECK_RESULT(m_state.nextState());

    *state = &m_state;

    return FMOD_OK;
}

void PlayModeShuffleGlobal::State::release()
{
    if(m_shuffle_table)
    {
        FMOD_Memory_Free(m_shuffle_table);
    }

    FMOD_Memory_Free(&m_parent);
}

int PlayModeShuffleGlobal::State::index() const
{
    return m_shuffle_table[m_index];
}

FMOD_RESULT PlayModeShuffleGlobal::State::nextState()
{
    ++m_index;

    if(m_index >= m_count)
    {
        makeShuffleTable(m_shuffle_table, m_count);
        m_index = 0;
    }

    return FMOD_OK;
}

FMOD_RESULT SampleContainer::init(PlayMode* playmode)
{
    m_playmode      = playmode;

    return FMOD_OK;
}

FMOD_RESULT SampleContainer::createInstance(SampleContainerInstance **instance,
                                            PlayModeState *state) const
{
    if(state)
    {
        CHECK_RESULT(state->nextState());

        if(state->parentID() != m_playmode->id()
           || state->count() != sampleCount())
        {
            // playmode or sample count has changed
            CHECK_RESULT(m_playmode->createState(sampleCount(), &state));
        }
    }
    else
    {
        CHECK_RESULT(m_playmode->createState(sampleCount(), &state));
    }

    CHECK_RESULT(createInstance(state->index(), instance));

    (*instance)->setState(state);

    return FMOD_OK;
}

SegmentInstance::SegmentInstance()
    : m_helper(0), m_container(0),
      m_segment(0), m_start_time(0), m_end_time(0),
      m_start_position(0), m_state(Empty)
{
}

FMOD_RESULT SegmentInstance::init(const PlaybackHelper *helper,
                                  const Segment *segment,
                                  SampleContainerInstance *container)
{
    m_helper    = helper;
    m_segment   = segment;
    m_container = container;

    m_container->setPlaybackHelper(m_helper);
    m_container->setSegmentID(m_segment->getID());

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::release()
{
    if(m_state == Playing || m_state == ScheduledToPlay)
    {
        CHECK_RESULT(endTimeline());
    }

    if(m_state == Playing)
    {
        unsigned int segment_id = m_segment ? m_segment->getID() : 0;
        CHECK_RESULT(m_helper->fireSegmentEnd(segment_id));
    }

    CHECK_RESULT(m_container->release());

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::getPosition(FMOD_UINT64 current_time,
                                         FMOD_UINT64 &position) const
{
    position = 0;

    if(m_state == Playing)
    {
        if(current_time < m_start_time)
        {
            position = 0;
        }
        else if(current_time < m_end_time)
        {
            position = current_time - m_start_time;
        }
        else
        {
            position = m_end_time - m_start_time;
        }
    }

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::getLength(FMOD_UINT64 &length)
{
    length = 0;

    if(m_state == Loading || m_state == ScheduledToPlay || m_state == Playing)
    {
        length = m_helper->calcSamples(m_segment->getLengthInSeconds());
    }

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::pause()
{
    CHECK_RESULT(m_container->pause());

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::unpause(FMOD_UINT64 unpause_time)
{
    if(m_state != Playing && m_state != ScheduledToPlay)
    {
        return FMOD_OK;
    }

    CHECK_RESULT(m_container->unpause(unpause_time));

    FMOD_UINT64 delta = unpause_time - m_helper->getPauseTime();
    m_start_time += delta;
    m_end_time += delta;

    if(m_segment && m_segment->getTimeline())
    {
        Timeline *timeline =
            TimelineRepository::repository()->getTimeline(m_segment->getTimeline());

        timeline->adjustStart(delta, this);
    }

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::seek(FMOD_SINT64 delta, FMOD_UINT64 seek_time,
                                  FMOD_UINT64 min_delay)
{
    if(seek_time > min_delay)
    {
        return FMOD_ERR_INTERNAL;
    }

    if(m_state != ScheduledToPlay && m_state != Playing)
    {
        return FMOD_OK;
    }

    CHECK_RESULT(m_container->seek(delta, seek_time, min_delay));

    m_start_time -= delta;
    m_end_time -= delta;

    // compensate for gap between seek_time and min_delay
    FMOD_UINT64 seek_gap = min_delay - seek_time;
    m_start_time += seek_gap;
    m_end_time += seek_gap;

    return FMOD_OK;
}

const unsigned int TransitionType::BEAT_FLAG = 1 << 0;
const unsigned int TransitionType::BAR_FLAG = 1 << 1;
const unsigned int TransitionType::END_FLAG = 1 << 2;

TransitionType TransitionType::fromQuantization(const Quantization &quantization)
{
    return TransitionType().setBeat(quantization.beat())
                           .setBar(quantization.bar());
}

const unsigned int Quantization::BEAT_FLAG = 1 << 0;
const unsigned int Quantization::BAR_FLAG = 1 << 1;
const unsigned int Quantization::FREE_FLAG = 1 << 2;

Quantization Quantization::fromTransitionType(const TransitionType &transition)
{
    return Quantization().setBeat(transition.beat())
                         .setBar(transition.bar());
}

FMOD_RESULT SegmentInstance::getStarving(bool *starving) const
{
    CHECK_RESULT(m_container->getOpenState(0, starving));

    return FMOD_OK;
}

TransitionInfo SegmentInstance::getTransition() const
{
    FMOD_UINT64 transitiontime;
    Quantization quantization;

    if(m_helper->getCacheTime() <= m_start_time)
    {
        return TransitionInfo();
    }

    transitiontime = Segment::quantizeTime(true,
                                           m_helper->getCacheTime(),
                                           Quantization().setBeat(true).setBar(true),
                                           m_start_time,
                                           m_segment->getBeatsPerMinute(),
                                           m_helper->getOutputRate(),
                                           m_segment->getTimeSignature(),
                                           m_segment->getStepSequence(),
                                           &quantization);

    FMOD_UINT64 lookaheadtime = m_helper->getLookAheadTime();

    if( transitiontime > m_start_time + m_start_position &&
        transitiontime < lookaheadtime && transitiontime <= m_end_time)
    {
        TransitionType transitiontype = TransitionType::fromQuantization(quantization);

        if(transitiontime == m_end_time)
        {
            transitiontype.setEnd(true);
        }

        return TransitionInfo(transitiontype, transitiontime);
    }

    if(lookaheadtime > m_end_time)
    {
        return TransitionInfo(TransitionType().setEnd(true), m_end_time);
    }

    return TransitionInfo();
}

bool SegmentInstance::isUsingSoundBank(SoundBank* soundbank)
{
    return m_container->isUsingSoundBank(soundbank);
}

FMOD_RESULT SegmentInstance::cache(FMOD_UINT64 time)
{
    // calculate start and end times
    m_start_time = time;

    FMOD_UINT64 length_dsp = m_helper->calcSamples(m_segment->getLengthInSeconds());
    m_start_position = 0;

    if(m_segment->getTimeline())
    {
        Timeline *timeline =
            TimelineRepository::repository()->getTimeline(m_segment->getTimeline());

        if(!timeline)
        {
            return FMOD_ERR_INTERNAL;
        }

        m_start_position = timeline->getPosition(m_start_time);

        if(m_start_position >= length_dsp)
        {
            if(length_dsp > 0)
            {
                m_start_position = m_start_position % length_dsp;
            }
            else
            {
                m_start_position = 0;
            }
        }
    }

    m_start_time -= m_start_position;
    m_end_time = m_start_time + length_dsp;

    // update state and cache segment data
    if(m_segment->hasLength())
    {
        if(!m_segment->isEmpty())
        {
            // set the loading state so we try to play it
            m_state = Loading;
        }
        else
        {
            // set the scheduled state so we don't try to play it
            m_state = ScheduledToPlay;
        }
    }
    else
    {
        // set the zero-length state so we don't try to play or stop it
        m_state = ZeroLength;
    }

    CHECK_RESULT(m_container->cache(m_start_time, m_end_time, m_start_position));

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::update(const SegmentInstance *prev)
{
    FMOD_UINT64 time = m_helper->getCurrentTime();

    if(m_helper->getPaused())
    {
        time = m_helper->getPauseTime();
    }

    CHECK_RESULT(m_container->update());

    if(m_state == ScheduledToPlay && time > m_start_time)
    {
        // this segment has started playing since the last update
        m_state = Playing;

        unsigned int segment_id = m_segment ? m_segment->getID() : 0;
        CHECK_RESULT(m_helper->fireSegmentStart(segment_id));
    }

    if(m_state == Playing && time > m_end_time)
    {
        // this segment has finished playing
#ifdef FMOD_DEBUG
        FMOD_UINT64 position;
        CHECK_RESULT(getPosition(time, position));
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SegmentInstance::update",
              "Segment ending: this = %p, time = %lld, start_time = %lld, "
              "end_time = %lld, length = %lld, position = %lld\n",
              this, time, m_start_time, m_end_time,
              m_end_time - m_start_time, position));
#endif

        CHECK_RESULT(stop());
    }

    if(m_state == Ending)
    {
        FMOD_OPENSTATE state;

        CHECK_RESULT(m_container->getOpenState(&state, 0));

        if(state == FMOD_OPENSTATE_READY)
        {
            // the stream is ready to release
            m_state = Finished;
        }
    }

    if(m_state == Loading)
    {
        syncToEnd(prev);

        FMOD_OPENSTATE state;
        CHECK_RESULT(m_container->getOpenState(&state, 0));

        if(state == FMOD_OPENSTATE_READY)
        {
            CHECK_RESULT(start(prev));
        }
    }

    if(m_state == ZeroLength)
    {
        syncToEnd(prev);
    }

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::start(const SegmentInstance *prev)
{
    if(m_state != Loading)
    {
        return FMOD_ERR_INTERNAL;
    }

    // update the state so we don't try to play it again
    m_state = ScheduledToPlay;

    // only sync to the previous segment if it's playing or scheduled to play
    if(prev && prev->getState() != Playing && prev->getState() != ScheduledToPlay)
    {
        prev = 0;
    }

    // only re-sync the segment if we're not syncing to a timeline
    if(!(m_segment && m_segment->getTimeline()))
    {
        if(prev)
        {
            // sync to the previous segment
            m_start_time = prev->m_end_time;
        }
        else
        {
            if(m_helper->getPaused())
            {
                // set the start time to the pause time so it works right when we unpause
                m_start_time = m_helper->getPauseTime();
            }
            else
            {
                // set the channel delay so we know the precise start time
                CHECK_RESULT(m_helper->getDSPClock(&m_start_time));
                m_start_time = m_start_time + m_helper->getMinimumDelay();
            }

            m_start_time = m_helper->getNextSyncTime(m_start_time);
        }

        FMOD_UINT64 length_dsp = m_helper->calcSamples(m_segment->getLengthInSeconds());
        m_end_time = m_start_time + length_dsp;
    }

    if(!prev)
    {
        // start a new bar
        m_helper->updateSync(m_start_time, m_segment, true);

        if(m_helper->getFadein())
        {
            // update fade info
            m_helper->startFade(m_start_time + m_start_position);
        }
    }

    CHECK_RESULT(startTimeline());

    CHECK_RESULT(m_container->start(m_start_time, m_end_time, m_start_position, m_segment->getID()));

#ifdef FMOD_DEBUG
    {
        FMOD_UINT64 tmp;
        CHECK_RESULT(m_helper->getDSPClock(&tmp));

        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
             "SegmentInstance::start",
             "Segment started: this = %p, time = %lld, start_time = %lld, "
             "end_time = %lld, length = %lld\n",
             this, tmp, m_start_time, m_end_time,
             m_end_time - m_start_time));
    }
#endif

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::stop()
{
    unsigned int segment_id = m_segment ? m_segment->getID() : 0;

    if(m_state == Playing)
    {
        CHECK_RESULT(m_helper->fireSegmentEnd(segment_id));
    }

    m_state = Ending;

    CHECK_RESULT(endTimeline());

    if(m_container)
    {
        CHECK_RESULT(m_container->stop(segment_id));
    }

    return FMOD_OK;
}

void SegmentInstance::syncToEnd(const SegmentInstance *prev)
{
    if(!prev)
    {
        return;
    }

    if(m_state == Loading || m_state == ZeroLength)
    {
        if(prev->getState() == ScheduledToPlay || prev->getState() == Playing ||
           prev->getState() == ZeroLength)
        {
            FMOD_UINT64 duration = m_end_time - m_start_time;

            m_start_time = prev->m_end_time - m_start_position;
            m_end_time = m_start_time + duration;
        }
    }
}

FMOD_RESULT SegmentInstance::setEndTime(FMOD_UINT64 end_time)
{
    m_end_time = end_time;

    if(m_end_time < m_start_time)
    {
        m_end_time = m_start_time;
    }

    CHECK_RESULT(m_container->setEndTime(end_time));

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::startTimeline()
{
    if(m_segment && m_segment->getTimeline())
    {
        Timeline *timeline =
            TimelineRepository::repository()->getTimeline(m_segment->getTimeline());

        if(!timeline)
        {
            return FMOD_ERR_INTERNAL;
        }

        timeline->startInstance(m_start_time, this);
    }

    return FMOD_OK;
}

FMOD_RESULT SegmentInstance::endTimeline()
{
    if(m_segment && m_segment->getTimeline())
    {
        Timeline *timeline =
            TimelineRepository::repository()->getTimeline(m_segment->getTimeline());

        if(!timeline)
        {
            return FMOD_ERR_INTERNAL;
        }

        timeline->endInstance(this);
    }

    return FMOD_OK;
}

FMOD_RESULT Segment::init()
{
    return FMOD_OK;
}

FMOD_RESULT Segment::release()
{
    return FMOD_OK;
}

FMOD_RESULT Segment::reset()
{
    CHECK_RESULT(getContainer()->getPlayMode()->reset());

    return FMOD_OK;
}

FMOD_RESULT Segment::createInstance(const PlaybackHelper *helper,
                                    SegmentInstance **instance,
                                    const SegmentInstance *prev) const
{
    if(!instance)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    SegmentInstance *tmp = EventSystem_Object_Alloc(SegmentInstance);
    if(!tmp)
    {
        return FMOD_ERR_MEMORY;
    }

    SampleContainerInstance *container;
    if(prev && prev->getSegment() == this)
    {
        CHECK_RESULT(getContainer()->createInstance(&container, prev->getContainer()->getState()));
    }
    else
    {
        CHECK_RESULT(getContainer()->createInstance(&container, 0));
    }

    CHECK_RESULT(tmp->init(helper, this, container));

    *instance = tmp;

    return FMOD_OK;
}

static FMOD_UINT64 calcBarTime(bool next, FMOD_UINT64 sync_delta,
                               float beats_per_second,
                               unsigned int outputrate,
                               const Segment::TimeSignature &time_signature)
{
    // bps is in terms of 1/4 notes
    float notes_per_second = beats_per_second * time_signature.lower / 4.0f;
    float bars_per_second = notes_per_second / time_signature.upper;
    FMOD_UINT64 samples_per_bar;
    samples_per_bar = (FMOD_UINT64)(outputrate / bars_per_second + 0.5f);

    if(sync_delta % samples_per_bar != 0)
    {
        FMOD_UINT64 bar_count = sync_delta / samples_per_bar;
        if(next)
        {
            sync_delta = (bar_count + 1) * samples_per_bar;
        }
        else
        {
            sync_delta = bar_count * samples_per_bar;
        }
    }

    return sync_delta;
}

static FMOD_UINT64 calcBeatTime(bool next, FMOD_UINT64 sync_delta,
                                float beats_per_second,
                                unsigned int outputrate,
                                const Segment::TimeSignature &time_signature,
                                unsigned int stepsequence)
{
    // bps is in terms of 1/4 notes
    float notes_per_second = beats_per_second * time_signature.lower / 4.0f;
    float bars_per_second = notes_per_second / time_signature.upper;
    FMOD_UINT64 samples_per_bar;
    samples_per_bar = (FMOD_UINT64)(outputrate / bars_per_second + 0.5f);

    // step sequence is in 1/8 notes
    float steps_per_second = beats_per_second * 8.0f / 4.0f;
    float notes_per_bar = time_signature.upper / (float)time_signature.lower;
    int steps_per_bar = (int)((notes_per_bar * 8.0f) + 0.5f);
    FMOD_UINT64 samples_per_step;
    samples_per_step = (FMOD_UINT64)(outputrate / steps_per_second + 0.5f);

    FMOD_UINT64 bar_start = sync_delta / samples_per_bar;
    if(!next && bar_start > 0)
    {
        // the previous beat may be in the previous bar
        bar_start -= 1;
    }
    bar_start *= samples_per_bar;

    FMOD_UINT64 beat_delta = sync_delta - bar_start;
    FMOD_UINT64 beat_time = 0;

    FMOD_UINT64 last_beat_time = 0;

    for(int i = 0; i < steps_per_bar * 2; ++i)
    {
        unsigned int mask = 1 << (i % steps_per_bar);

        if(mask & stepsequence)
        {
            if(next)
            {
                if(beat_time >= beat_delta)
                {
                    // this is the next step to sync to
                    break;
                }
            }
            else
            {
                // save this beat for later
                last_beat_time = beat_time;
            }

        }

        beat_time += samples_per_step;

        if(!next && beat_time > beat_delta)
        {
            // sync on the last beat we encountered
            beat_time = last_beat_time;
            break;
        }
    }

    return bar_start + beat_time;
}

FMOD_UINT64 F_API Segment::quantizeTime(bool next, FMOD_UINT64 time,
                                  Quantization quantization,
                                  FMOD_UINT64 start_time,
                                  float beatsperminute, unsigned int outputrate,
                                  const Segment::TimeSignature &time_signature,
                                  unsigned int stepsequence,
                                  Quantization *matches)
{
    float beats_per_second = beatsperminute / 60.0f;

    FMOD_UINT64 sync_delta = 0;
    if(time > start_time)
    {
        sync_delta = time - start_time;
    }

    // step sequence is in 1/8 notes
    unsigned int bits_per_beat = 8 / time_signature.lower;
    unsigned int mask = 0xffffffff >> (32 - time_signature.upper * bits_per_beat);
    if(quantization.beat() && (stepsequence & mask) == 0)
    {
        quantization.setBeat(false);
        quantization.setBar(true);
    }

    // find the earliest transition of the allowed types
    bool delta_set = false;
    FMOD_UINT64 earliest_delta = sync_delta;
    Quantization matches_tmp;

    if(quantization.bar())
    {
        earliest_delta = calcBarTime(next, sync_delta, beats_per_second,
                                     outputrate, time_signature);

        matches_tmp.setBar(true);
        delta_set = true;
    }
    if(quantization.beat())
    {
        FMOD_UINT64 temp = calcBeatTime(next, sync_delta, beats_per_second,
                                        outputrate, time_signature, stepsequence);
        if(!delta_set || temp < earliest_delta)
        {
            earliest_delta = temp;
            matches_tmp = Quantization();
        }
        if(temp == earliest_delta)
        {
            matches_tmp.setBeat(true);
        }
        delta_set = true;
    }
    if(quantization.free())
    {
        FMOD_UINT64 temp = time - start_time; // sync ASAP
        if(!delta_set || temp < earliest_delta)
        {
            earliest_delta = temp;
            matches_tmp = Quantization();
        }
        if(temp == earliest_delta)
        {
            matches_tmp.setFree(true);
        }
        delta_set = true;
    }

    if(matches)
    {
        *matches = matches_tmp;
    }

    return earliest_delta + start_time;
}

void MusicEntityListing::initialize()
{
    if(m_listing)
    {
        EventSystem_Memory_Free(const_cast<char*>(m_listing->name));
        EventSystem_Memory_Free(const_cast<FMOD_MUSIC_ENTITY*>(m_listing));
    }

    *this = MusicEntityListing();
}

bool MusicEntityListing::validate( const FMOD_MUSIC_ENTITY* entity ) const
{
    if(!entity || entity < first() || entity > last() || ((char*)entity - (char*)first())%sizeof(FMOD_MUSIC_ENTITY))
    {
        return false;
    }

    return true;
}

const FMOD_MUSIC_ENTITY* MusicEntityListing::find( const FMOD_MUSIC_ENTITY* start, const char* filter ) const
{
    const FMOD_MUSIC_ENTITY* i = start;
    const FMOD_MUSIC_ENTITY* end = last();

    while(i < end)
    {
        if(!filter || FMOD_strcmp(filter, i->name) == 0)
        {
            return i;
        }
        ++i;
    }

    return 0;
}

CueRepository* CueRepository::repository()
{
    return g_corefactory->getCueRepository();
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CueRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

ParameterRepository* ParameterRepository::repository()
{
	return g_corefactory->getParameterRepository();
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT ParameterRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

SceneRepository* SceneRepository::repository()
{
	return g_corefactory->getSceneRepository();
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT SceneRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

ThemeRepository* ThemeRepository::repository()
{
	return g_corefactory->getThemeRepository();
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT ThemeRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

TimelineRepository* TimelineRepository::repository()
{
	return g_corefactory->getTimelineRepository();
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT TimelineRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

SegmentRepository* SegmentRepository::repository()
{
    if (g_corefactory)
    {
	    return g_corefactory->getSegmentRepository();
    }
    else
    {
        return 0;
    }
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT SegmentRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

LinkRepository* LinkRepository::repository()
{
	return g_corefactory->getLinkRepository();
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT LinkRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

void Composition_SetCoreFactory( CoreFactory* factory )
{
	g_corefactory = factory;
}

CoreFactory* Composition_GetCoreFactory()
{
	return g_corefactory;
}


}

#endif
