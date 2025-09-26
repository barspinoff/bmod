#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#include "fmod_autocleanup.h"
#include "fmod_segmentplayer.h"

#include "fmod_musicengine.h"
#include "fmod_musicsystemi.h"
#include "fmod_compositioncore.h"
#include "fmod_eventi.h"
#include "fmod_eventsystemi.h"
#include "fmod.hpp"
#ifndef _FMOD_SYSTEMI_H
#include "fmod_systemi.h"
#endif

#include <string.h>

namespace FMOD
{


static float calcFadeProgress(FMOD_UINT64 time, FMOD_UINT64 fadestart,
                              FMOD_UINT64 fadelength)
{
    float fadeprogress = 0;

    if(fadestart > 0 && time >= fadestart)
    {
        if(fadelength > 0)
        {
            // update fade state
            fadeprogress = (time - fadestart) / (float)fadelength;
            fadeprogress = FMOD_MIN(fadeprogress, 1.0f);
        }
        else
        {
            fadeprogress = 1;
        }
    }

    return fadeprogress;
}


// SegmentQueue
SegmentQueue::SegmentQueue()
    : m_queue(0), m_max_length(0), m_length(0), m_current(0)
{
}


SegmentQueue::SegmentQueue(int length)
    : m_queue(0), m_max_length(0), m_length(0), m_current(0)
{
    init(length);
}


FMOD_RESULT SegmentQueue::init(int length)
{
    m_max_length    = length;
    m_length        = 0;
    m_current       = 0;

    if(m_max_length > 0)
    {
        m_queue = (Segment **)EventSystem_Memory_Calloc(m_max_length * sizeof(*m_queue));
        if(!m_queue)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SegmentQueue::close()
{
    if(m_queue)
    {
        EventSystem_Memory_Free(m_queue);
        m_queue = 0;
    }

    return FMOD_OK;
}


bool SegmentQueue::enqueue(Segment *segment)
{
    if(m_length >= m_max_length)
    {
        return false;
    }

    m_queue[endPos()] = segment;
    ++m_length;

    return true;
}


void SegmentQueue::dequeue(Segment **segment)
{
    if(m_length == 0)
    {
        if(segment)
        {
            *segment = 0;
        }
        return;
    }

    if(segment)
    {
        *segment = m_queue[m_current];
    }

    m_queue[m_current] = 0;
    m_current = (m_current + 1) % m_max_length;
    --m_length;
}


void SegmentQueue::pop_back(Segment **segment)
{
    if(m_length == 0)
    {
        if(segment)
        {
            *segment = 0;
        }
        return;
    }

    unsigned int pos = (endPos() + m_max_length - 1) % m_max_length;

    if(segment)
    {
        *segment = m_queue[pos];
    }

    m_queue[pos] = 0;
    --m_length;
}


void SegmentQueue::clear()
{
    while(m_length != 0)
    {
        m_queue[m_current] = 0;
        m_current = (m_current + 1) % m_max_length;
        --m_length;
    }

    m_current = 0;
}


unsigned int SegmentQueue::endPos() const
{
    return (m_current + m_length) % m_max_length;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT SegmentQueue::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (m_queue)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, m_max_length * sizeof(*m_queue));
    }

    return FMOD_OK;
}

#endif


//PlaybackHelperI
PlaybackHelperI::PlaybackHelperI()
    : m_player(0),
      m_paused(false), m_pausetime(0), m_current_time(0),
      m_lookahead_delay(0), m_cache_delay(0), m_minimumdelay(0), m_outputrate(0),
      m_fadeout(false), m_fadein(false),
      m_fadestart(0), m_fadelength(0), m_fadestart_volume(1.0f),
      m_musicsettings(0)
{
}


FMOD_RESULT PlaybackHelperI::init(SegmentPlayer *player, MusicSettings *musicsettings)
{
    m_player = player;

    CHECK_RESULT(m_player->getSystem()->getDSPBufferSize(&m_minimumdelay, 0));
    m_minimumdelay      = m_minimumdelay * 2;
    int tmp;
    CHECK_RESULT(m_player->getSystem()->getSoftwareFormat(&tmp, 0, 0, 0, 0, 0));
    m_outputrate        = tmp;

    FMOD_ADVANCEDSETTINGS settings;
    FMOD_memset(&settings, 0, sizeof(settings));
    settings.cbsize = sizeof(settings);
    CHECK_RESULT(m_player->getSystem()->getAdvancedSettings(&settings));

    m_cache_delay = (unsigned int)(settings.musicSystemCacheDelay / 1000.0f * m_outputrate + 0.5f);

    // look ahead 100 milliseconds after cache time
    m_lookahead_delay   = (unsigned int)(0.1f * m_outputrate + 0.5f);

    m_fadeout           = false;
    m_fadein            = false;
    m_fadestart         = 0;
    m_fadelength        = 0;
    m_fadestart_volume  = 1.0f;
    m_musicsettings     = musicsettings;

    return FMOD_OK;
}


void PlaybackHelperI::setFadeout(bool fadeout)
{
    if(fadeout != m_fadeout)
    {
        clearFadeState();

        m_fadeout = fadeout;
    }
}


void PlaybackHelperI::setFadein(bool fadein)
{
    if(fadein != m_fadein)
    {
        clearFadeState();

        m_fadein = fadein;
    }
}


FMOD_RESULT PlaybackHelperI::getNextSegment(Segment **segment, const LinkFilter &filter)
{
    return m_player->getNextSegment(segment, filter);
}


FMOD_RESULT PlaybackHelperI::updateFadeState()
{
    if(m_paused)
    {
        return FMOD_OK;
    }

    if(m_player->isPlaying())
    {
        if(m_fadeout)
        {
            const MusicSync *sync_source = m_player->getSyncSource();
            ChannelGroup *channelgroup = m_player->getChannelGroup();

            if(m_fadestart == 0 && sync_source)
            {
                m_fadestart = sync_source->getFadeStart();
                m_fadelength = sync_source->getFadeLength();
                CHECK_RESULT(channelgroup->getVolume(&m_fadestart_volume));
            }

            if(m_fadestart != 0)
            {
                float volume = calcFadeProgress(m_current_time, m_fadestart, m_fadelength);

                // interpolate between m_fadestart_volume and 0
                volume = (1.0f - volume) * m_fadestart_volume;

                CHECK_RESULT(channelgroup->setVolume(volume));

                if(volume == 0.0f)
                {
                    // fade end; stop everything
                    CHECK_RESULT(m_player->stopAll());
                }
            }
        }
        else if(m_fadein)
        {
            MusicSync *sync_target = m_player->getSyncTarget();
            ChannelGroup *channelgroup = m_player->getChannelGroup();

            if(m_fadestart == 0 && sync_target)
            {
                m_fadestart = sync_target->getFadeStart();
                m_fadelength = sync_target->getFadeLength();
                CHECK_RESULT(channelgroup->getVolume(&m_fadestart_volume));
            }

            if(m_fadestart != 0)
            {
                // advance fadein so inaccurate fading doesn't leave gaps
                const FMOD_UINT64 FADE_OFFSET = calcSamples(0.05f);

                float volume = calcFadeProgress(m_current_time + FADE_OFFSET,
                                                m_fadestart, m_fadelength);

                // interpolate between m_fadestart_volume and 1
                volume = ((1.0f - volume) * m_fadestart_volume) + volume;

                CHECK_RESULT(channelgroup->setVolume(volume));

                if(volume == 1.0f)
                {
                    // fade end; stop fading
                    clearFadeState();
                }
            }
        }
    }

    return FMOD_OK;
}


void PlaybackHelperI::clearFadeState()
{
    m_fadeout = m_fadein = false;
    m_fadestart = m_fadelength = 0;
}


FMOD_RESULT PlaybackHelperI::fireChannelCreated(unsigned int segment_id,
                                                Channel* channel) const
{
    if(m_player->m_observer)
    {
        CHECK_RESULT(m_player->m_observer->channelCreated(segment_id, channel));
    }

    return FMOD_OK;
}


FMOD_RESULT PlaybackHelperI::fireChannelDestroyed(unsigned int segment_id,
                                                  Channel* channel) const
{
    if(m_player->m_observer)
    {
        CHECK_RESULT(m_player->m_observer->channelDestroyed(segment_id, channel));
    }

    return FMOD_OK;
}


FMOD_RESULT PlaybackHelperI::fireSegmentStart(unsigned int segment_id) const
{
    if(m_player->m_observer)
    {
        CHECK_RESULT(m_player->m_observer->startSegment(segment_id));
    }

    return FMOD_OK;
}


FMOD_RESULT PlaybackHelperI::fireSegmentEnd(unsigned int segment_id) const
{
    if(m_player->m_observer)
    {
        CHECK_RESULT(m_player->m_observer->endSegment(segment_id));
    }


    return FMOD_OK;
}


FMOD_RESULT PlaybackHelperI::fireSampleCreate(const FMOD_MUSIC_SAMPLE_INFO& info,
                                              Sound** sound) const
{
    if(m_player->m_observer)
    {
        CHECK_RESULT(m_player->m_observer->createSample(info, sound));
    }
    else
    {
        return FMOD_ERR_INTERNAL;
    }

    return FMOD_OK;
}


FMOD_RESULT PlaybackHelperI::fireSampleRelease(const FMOD_MUSIC_SAMPLE_INFO& info,
                                               Sound* sound) const
{
    if(m_player->m_observer)
    {
        CHECK_RESULT(m_player->m_observer->releaseSample(info, sound));
    }
    else
    {
        return FMOD_ERR_INTERNAL;
    }

    return FMOD_OK;
}


FMOD_RESULT PlaybackHelperI::firePositionChange(unsigned int segment_id,
                                                unsigned int position) const
{
    if(m_player->m_observer)
    {
        CHECK_RESULT(m_player->m_observer->updatePosition(segment_id, position));
    }

    return FMOD_OK;
}


FMOD_UINT64 PlaybackHelperI::getLookAheadTime() const
{
    return getCacheTime() + m_lookahead_delay;
}


FMOD_UINT64 PlaybackHelperI::getCacheTime() const
{
    return m_current_time + m_cache_delay;
}


FMOD_UINT64 PlaybackHelperI::calcSamples(float time_sec) const
{
    return (FMOD_UINT64)((time_sec * m_outputrate) + 0.5f);
}


float PlaybackHelperI::calcSeconds(FMOD_UINT64 samples) const
{
    return ((float)samples) / m_outputrate;
}


FMOD_UINT64 PlaybackHelperI::getFadeEnd() const
{
    return m_fadestart + m_fadelength;
}


void PlaybackHelperI::startFade(FMOD_UINT64 start_time) const
{
    MusicSync *sync_target = m_player->getSyncTarget();
    if(sync_target)
    {
        // fade length should have already been set by MusicEngine
        sync_target->setFadeStart(start_time);
    }
}


void PlaybackHelperI::delaySyncStart(FMOD_UINT64 delta)
{
    MusicSync *sync_target = m_player->getSyncTarget();
    if(sync_target)
    {
        // update sync info with new start time
        FMOD_UINT64 start_time = sync_target->getStartTime();
        start_time += delta;
        sync_target->setStartTime(start_time);
    }

    if(m_fadestart != 0)
    {
        m_fadestart += delta;
    }
}


void PlaybackHelperI::updateSync(FMOD_UINT64 start_time,
                                 const Segment *segment,
                                 bool force) const
{
    MusicSync *sync_target = m_player->getSyncTarget();

    if(sync_target)
    {
        float beats_per_min = segment->getBeatsPerMinute();
        Segment::TimeSignature time_sig = segment->getTimeSignature();

        if(force || sync_target->getTimeSignature() != time_sig ||
           sync_target->getBeatsPerMinute() != beats_per_min)
        {
            // start a new bar
            sync_target->setStartTime(start_time);
            sync_target->setTimeSignature(time_sig);
            sync_target->setBeatsPerMinute(beats_per_min);
        }

        sync_target->setStepSequence(segment->getStepSequence());
        sync_target->setOutputRate(m_outputrate);
    }
}


FMOD_UINT64 PlaybackHelperI::getNextSyncTime(FMOD_UINT64 time) const
{
    return m_player->getNextSyncTime(time);
}


FMOD_RESULT PlaybackHelperI::getDSPClock(FMOD_UINT64 *time) const
{
    if(!time)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    FMOD_UINT64P tmp;
    CHECK_RESULT(m_player->getSystem()->getDSPClock(&tmp.mHi, &tmp.mLo));

    *time = tmp.mValue;

    return FMOD_OK;
}


FMOD_RESULT PlaybackHelperI::playSound(Sound *sound, Channel **channel) const
{
    float   frequency;
    float   volume;
    float   pan;
    int     priority;

    CHECK_RESULT(sound->getDefaults(&frequency, &volume, &pan, &priority));
    priority = 0;
    CHECK_RESULT(sound->setDefaults(frequency, volume, pan, priority));

    CHECK_RESULT(m_player->getSystem()->playSound(FMOD_CHANNEL_FREE,
                                                  sound, true, channel));

    // set reverb properties
    CHECK_RESULT(m_musicsettings->applyReverbProperties(*channel));

    // add the channel to our channelgroup
    CHECK_RESULT((*channel)->setChannelGroup(m_player->getChannelGroup()));

    return FMOD_OK;
}


// SegmentBuffer
SegmentBuffer::SegmentBuffer()
    : m_start(0), m_count(1), m_state(Stopped),
      m_last_cached_segment(0),
      m_helper(), m_start_position(0)
{
}


FMOD_RESULT SegmentBuffer::init(PlaybackHelperI *helper)
{
    if(!helper)
    {
        return FMOD_ERR_INTERNAL;
    }
    m_helper = helper;

    for(int i = 0; i < FMOD_SEGMENTPLAYER_BUFFERSIZE; ++i)
    {
        CHECK_RESULT(m_buffer[i].init());
    }

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::close()
{
    CHECK_RESULT(clear());

    return FMOD_OK;
}


class SimpleLinkFilter : public LinkFilter
{
public:
    SimpleLinkFilter(TransitionType allowed_transitions)
        : m_allowed_transitions(allowed_transitions)
    { }

    virtual bool allows(const Link *link) const;
    virtual bool allows(const TransitionType &transition) const;

private:
    TransitionType m_allowed_transitions;
};

bool SimpleLinkFilter::allows(const Link *link) const
{
    return allows(link->getTransitionType());
}

bool SimpleLinkFilter::allows(const TransitionType &transition) const
{
    return transition.intersects(m_allowed_transitions);
}


FMOD_RESULT SegmentBuffer::cacheNextSegment()
{
    TransitionInfo transition;
    
    if(getEnd().getState() != SegmentInstance::Empty)
    {
        transition = getEnd().getTransition();
    }
    else
    {
        transition = TransitionInfo(TransitionType().setEnd(true),
                                    m_helper->getNextSyncTime(m_helper->getCacheTime()));
    }

    if(transition.type().none())
    {
        // no transition - don't cache
        return FMOD_OK;
    }

    SimpleLinkFilter filter(transition.type());

    Segment *segment;

    CHECK_RESULT(m_helper->getNextSegment(&segment, filter));

    if(!segment && !transition.type().end())
    {
        // ignore early transitions to nowhere
        return FMOD_OK;
    }

    if(segment && segment->getID() == getLastCachedSegment() && segment->getTimeline()
       && !transition.type().end())
    {
        // ignore early transitions to the same segment if it shares a timeline
        return FMOD_OK;
    }

    if(segment)
    {
        CHECK_RESULT(cacheSegment(transition, segment));
    }
    else
    {
        m_state = StopPending;
        m_last_cached_segment = 0;
    }

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::cacheSegment(const TransitionInfo &transition, Segment *segment)
{
    if(segment == NULL)
    {
        return FMOD_ERR_INTERNAL;
    }

    const Entry *prev_entry = &getEnd();
    
    if(getEnd().getState() == SegmentInstance::ZeroLength
       || getEnd().getState() == SegmentInstance::Empty)
    {
        // reuse the end buffer slot
    }
    else
    {
        // try to fill the buffer slot after the end
        if(!advanceEnd())
        {
            // buffer is full
            return FMOD_OK;
        }
    }

    Entry *entry = &getEnd();

    // clear the entry (releases instance memory if it's ZeroLength)
    CHECK_RESULT(entry->clear());

    // put the segment at the new buffer end
    CHECK_RESULT(entry->cache(m_helper, prev_entry, transition, segment));

    m_last_cached_segment = segment->getID();

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::clear()
{
    for(int i = 0; i < FMOD_SEGMENTPLAYER_BUFFERSIZE; ++i)
    {
        CHECK_RESULT(m_buffer[i].clear());
    }

    m_start = 0;
    m_count = 1;

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::start()
{
    m_state = StartPending;

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::stop()
{
    m_last_cached_segment = 0;
    m_state = Stopped;

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::update()
{
    {
        // update individual entries
        Entry *prev = 0;
        for(unsigned int i = 0; i < m_count; ++i)
        {
            CHECK_RESULT(getEntry(i).update(prev));
            prev = &getEntry(i);
        }
    }

    // discard finished entries
    while(getStart().getState() == SegmentInstance::Finished)
    {
        // this entry has finished; go to the next buffer entry
        CHECK_RESULT(advanceStart());
    }

    if(m_state == StartPending)
    {
        // do this first in case cacheNextSegment sets StopPending state
        m_state = Playing;

        if(isEmpty())
        {
            CHECK_RESULT(cacheNextSegment());
        }
        else
        {
            m_helper->startFade(m_helper->getCurrentTime());
        }
    }

    if(m_state == Playing)
    {
        if(getEnd().getState() == SegmentInstance::ZeroLength)
        {
            // try to replace the zero-length segment
            CHECK_RESULT(cacheNextSegment());
        }

        const Entry &entry = getStart();

        if(entry.getState() == SegmentInstance::Playing)
        {
            m_helper->updateSync(entry.getStartTime(), entry.getSegment());

            if(m_start_position > 0)
            {
                // set the channel position
                CHECK_RESULT(setPosition(m_start_position));
                m_start_position = 0;
            }
        }

        if(!m_helper->getPaused())
        {
            if(entry.getState() == SegmentInstance::Loading
               || entry.getState() == SegmentInstance::Playing
               || entry.getState() == SegmentInstance::Empty)
            {
                if(m_count < FMOD_SEGMENTPLAYER_BUFFERSIZE)
                {
                    // we have a free buffer slot, so try to get a new segment
                    CHECK_RESULT(cacheNextSegment());
                }
            }
        }

        {
            // fire a position callback
            unsigned int segment_id = 0;
            unsigned int position = 0;

            if(entry.getSegment())
            {
                segment_id = entry.getSegment()->getID();
            }

            CHECK_RESULT(getPosition(&position));
            CHECK_RESULT(m_helper->firePositionChange(segment_id, position));
        }
    }

    if(m_state == StopPending)
    {
        // discard zero-length entries
        while(getStart().getState() == SegmentInstance::ZeroLength)
        {
            CHECK_RESULT(advanceStart());
        }

        if(isEmpty())
        {
            m_state = Stopped;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::advanceStart()
{
    CHECK_RESULT(m_buffer[m_start].clear());

    if(m_count > 1)
    {
        m_start = (m_start + 1) % FMOD_SEGMENTPLAYER_BUFFERSIZE;
        --m_count;
    }

    return FMOD_OK;
}


bool SegmentBuffer::advanceEnd()
{
    if(m_count < FMOD_SEGMENTPLAYER_BUFFERSIZE)
    {
        ++m_count;
        return true;
    }
    else
    {
        return false;
    }
}


const SegmentBuffer::Entry &SegmentBuffer::getEnd() const
{
    return m_buffer[calcIndex(m_count - 1)];
}


SegmentBuffer::Entry &SegmentBuffer::getEnd()
{
    return m_buffer[calcIndex(m_count - 1)];
}


const SegmentBuffer::Entry &SegmentBuffer::getEntry(int index) const
{
    return m_buffer[calcIndex(index)];
}


SegmentBuffer::Entry &SegmentBuffer::getEntry(int index)
{
    return m_buffer[calcIndex(index)];
}


FMOD_RESULT SegmentBuffer::stopEntries()
{
    for(unsigned int i = 0; i < m_count; ++i)
    {
        CHECK_RESULT(getEntry(i).stop());
    }

    m_last_cached_segment = 0;
    m_state = StopPending;

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::setPaused(bool paused)
{
    if(m_helper->getPaused() != paused)
    {
        FMOD_UINT64 current_time;
        CHECK_RESULT(m_helper->getDSPClock(&current_time));

        if(!paused)
        {
            // delay for already playing segments
            FMOD_UINT64 unpause_time = current_time + m_helper->getMinimumDelay();

            for(unsigned int i = 0; i < m_count; ++i)
            {
                getEntry(i).unpause(unpause_time);
            }

            m_helper->delaySyncStart(unpause_time - m_helper->getPauseTime());
        }
        else
        {
            for(unsigned int i = 0; i < m_count; ++i)
            {
                getEntry(i).pause();
            }

            // pausing; save the pause time
            m_helper->setPauseTime(current_time);

            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "SegmentBuffer::setPaused", "Pausing: time = %lld\n",
                  current_time));
        }

        m_helper->setPaused(paused);
    }

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::setPosition(unsigned int position)
{
    Entry *entry = &getStart();

    if(entry->getState() == SegmentInstance::Playing)
    {
        FMOD_UINT64 time;
        if(m_helper->getPaused())
        {
            time = m_helper->getPauseTime();
        }
        else
        {
            CHECK_RESULT(m_helper->getDSPClock(&time));
        }

        // limit the position to the length of the current segment
        FMOD_UINT64 length, old_position;

        CHECK_RESULT(entry->getLength(length));
        CHECK_RESULT(entry->getPosition(time, old_position));

        FMOD_UINT64 position_dsp;
        position_dsp = m_helper->calcSamples(position / 1000.0f);
        position_dsp = FMOD_MIN(position_dsp, length - 1);

        FMOD_SINT64 delta = (FMOD_SINT64)position_dsp - (FMOD_SINT64)old_position;

        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "SegmentBuffer::setPosition",
              "position_dsp = %lld, delta = %lld\n", position_dsp, delta));

        // seek in all segments
        if(m_helper->getPaused())
        {
            for(unsigned int i = 0; i < m_count; ++i)
            {
                CHECK_RESULT(getEntry(i).seek(delta,
                                              m_helper->getPauseTime(),
                                              m_helper->getPauseTime()));
            }
        }
        else
        {
            for(unsigned int i = 0; i < m_count; ++i)
            {
                CHECK_RESULT(getEntry(i).seek(delta, time,
                                              time + m_helper->getMinimumDelay()));
            }
        }
    }
    else
    {
        m_start_position = position;
    }

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::getPosition(unsigned int *position) const
{
    if(!position)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    const Entry *entry = &getStart();

    if(entry->getState() == SegmentInstance::Playing)
    {
        FMOD_UINT64 time;
        if(m_helper->getPaused())
        {
            time = m_helper->getPauseTime();
        }
        else
        {
            CHECK_RESULT(m_helper->getDSPClock(&time));
        }

        FMOD_UINT64 pos_dsp;
        CHECK_RESULT(entry->getPosition(time, pos_dsp));

        // convert to milliseconds
        float pos = m_helper->calcSeconds(pos_dsp) * 1000.0f;
        *position = (unsigned int)(pos + 0.5f);
    }
    else
    {
        *position = m_start_position;
    }

    return FMOD_OK;
}


bool SegmentBuffer::isPlaying() const
{
    return m_state == StartPending
           || m_state == Playing
           || m_state == StopPending;
}


bool SegmentBuffer::isEmpty() const
{
    return getStart().getState() == SegmentInstance::Empty;
}


FMOD_RESULT SegmentBuffer::getStarving(bool *starving) const
{
    *starving = false;

    for(unsigned int i = 0; i < m_count; ++i)
    {
        bool tmp;
        CHECK_RESULT(getEntry(i).getStarving(&tmp));

        if(tmp)
        {
            *starving = true;
        }
    }

    return FMOD_OK;
}


bool SegmentBuffer::isUsingSoundBank(SoundBank* soundbank)
{
    for(unsigned int i = 0; i < m_count; ++i)
    {
        if(getEntry(i).isUsingSoundBank(soundbank))
        {
            return true;
        }
    }

    return false;
}


unsigned int SegmentBuffer::getStartSegment() const
{
    if(getStart().getSegment())
    {
        return getStart().getSegment()->getID();
    }
    else
    {
        return 0;
    }
}


unsigned int SegmentBuffer::getLastCachedSegment() const
{
    return m_last_cached_segment;
}


unsigned int SegmentBuffer::calcIndex(int start_offset) const
{
    int index = m_start + start_offset;

    if(index < 0)
    {
        int offset = (-index) / FMOD_SEGMENTPLAYER_BUFFERSIZE;
        offset = (offset + 1) * FMOD_SEGMENTPLAYER_BUFFERSIZE;
        index += offset;
    }
    else
    {
        index %= FMOD_SEGMENTPLAYER_BUFFERSIZE;
    }

    return index;
}


// SegmentPlayer
SegmentPlayer::SegmentPlayer()
    : m_system(0), m_channelgroup(0), m_queue(), m_buffer(),
      m_sync_source(0), m_sync_target(0),
      m_sync_style(Theme::NoSync), m_query(0), m_observer(0)
{
}


FMOD_RESULT SegmentPlayer::init(System *system, ChannelGroup *channelgroup,
                                int queue_length, MusicSettings *musicsettings)
{
    m_system            = system;
    CHECK_RESULT(system->createChannelGroup("segment player", &m_channelgroup));
    AutoClose<SegmentPlayer> player_cleanup(this);

    if(channelgroup)
    {
        CHECK_RESULT(channelgroup->addGroup(m_channelgroup));
    }

    CHECK_RESULT(m_queue.init(queue_length));
    CHECK_RESULT(m_helper.init(this, musicsettings));
    CHECK_RESULT(m_buffer.init(&m_helper));
    player_cleanup.releasePtr();

    m_sync_source       = 0;
    m_sync_target       = 0;
    m_sync_style        = Theme::NoSync;
    m_query             = 0;
    m_observer          = 0;

    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::close()
{
    CHECK_RESULT(m_queue.close());
    CHECK_RESULT(m_buffer.close());
    if(m_channelgroup)
    {
        CHECK_RESULT(m_channelgroup->release());
        m_channelgroup = 0;
    }
    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::release()
{
    CHECK_RESULT(close());
    EventSystem_Memory_Free(this);
    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::start()
{
    CHECK_RESULT(m_buffer.start());

    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::stop()
{
    CHECK_RESULT(clearAll());
    CHECK_RESULT(m_buffer.stop());

    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::update()
{
    if(!isPlaying())
    {
        return FMOD_OK;
    }

    FMOD_UINT64 time;
    CHECK_RESULT(m_helper.getDSPClock(&time));
    m_helper.setCurrentTime(time);

    CHECK_RESULT(m_helper.updateFadeState());
    CHECK_RESULT(m_buffer.update());

    if(m_buffer.isEmpty())
    {
        CHECK_RESULT(stop());
    }

    return FMOD_OK;
}


FMOD_UINT64 SegmentPlayer::getNextSyncTime(FMOD_UINT64 time)
{
    if(m_sync_source)
    {
        return m_sync_source->getNextSyncTime(time, m_sync_style);
    }
    else
    {
        return time;
    }
}


bool SegmentPlayer::isEmpty() const
{
    return m_buffer.isEmpty() && m_queue.isEmpty();
}


FMOD_RESULT SegmentPlayer::addSegment(unsigned int id)
{
    Segment *segment = SegmentRepository::repository()->getSegment(id);
    if(!segment)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    m_queue.enqueue(segment);

    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::clearQueue()
{
    m_queue.clear();

    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::stopAll()
{
    CHECK_RESULT(clearQueue());
    CHECK_RESULT(m_buffer.stopEntries());
    m_helper.clearFadeState();

    CHECK_RESULT(m_channelgroup->setVolume(1.0f));

    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::clearAll()
{
    CHECK_RESULT(clearQueue());
    CHECK_RESULT(m_buffer.clear());
    m_helper.clearFadeState();

    CHECK_RESULT(m_channelgroup->setVolume(1.0f));

    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::removeLastSegment()
{
    if(!m_queue.isEmpty())
    {
        m_queue.pop_back();
    }

    return FMOD_OK;
}


FMOD_RESULT SegmentPlayer::getSegmentCount(unsigned int *count) const
{
    if(!count)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *count = m_queue.length();

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::Entry::init()
{
    *this = Entry();

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::Entry::update(const Entry *prev_entry)
{
    if(m_instance)
    {
        SegmentInstance *prev_instance = prev_entry ? prev_entry->m_instance : 0;

        CHECK_RESULT(m_instance->update(prev_instance));
    }

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::Entry::cache(const PlaybackHelper *helper,
                                        const Entry *prev_entry,
                                        const TransitionInfo &transition,
                                        Segment *segment)

{
    if(!segment)
    {
        return FMOD_ERR_INTERNAL;
    }

    SegmentInstance *prev_instance = prev_entry ? prev_entry->m_instance : 0;

    CHECK_RESULT(segment->createInstance(helper, &m_instance, prev_instance));

    if(prev_instance && transition.type().early())
    {
        prev_instance->setEndTime(transition.time());
    }

    CHECK_RESULT(m_instance->cache(transition.time()));

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::Entry::stop()
{
    if(m_instance)
    {
        CHECK_RESULT(m_instance->stop());
    }
    
    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::Entry::clear()
{
    if(m_instance)
    {
        CHECK_RESULT(m_instance->release());
    }
    
    CHECK_RESULT(init());

    return FMOD_OK;
}


FMOD_RESULT SegmentBuffer::Entry::getPosition(FMOD_UINT64 current_time,
                                              FMOD_UINT64 &position) const
{
    if(m_instance)
    {
        return m_instance->getPosition(current_time, position);
    }
    else
    {
        position = 0;
        return FMOD_OK;
    }
}


FMOD_RESULT SegmentBuffer::Entry::getLength(FMOD_UINT64 &length)
{
    if(m_instance)
    {
        return m_instance->getLength(length);
    }
    else
    {
        length = 0;
        return FMOD_OK;
    }
}


FMOD_RESULT SegmentBuffer::Entry::pause()
{
    if(m_instance)
    {
        return m_instance->pause();
    }
    else
    {
        return FMOD_OK;
    }
}


FMOD_RESULT SegmentBuffer::Entry::unpause(FMOD_UINT64 unpause_time)
{
    if(m_instance)
    {
        return m_instance->unpause(unpause_time);
    }
    else
    {
        return FMOD_OK;
    }
}


FMOD_RESULT SegmentBuffer::Entry::seek(FMOD_SINT64 delta,
                                       FMOD_UINT64 seek_time,
                                       FMOD_UINT64 min_delay)
{
    if(m_instance)
    {
        return m_instance->seek(delta, seek_time, min_delay);
    }
    else
    {
        return FMOD_OK;
    }
}


FMOD_RESULT SegmentBuffer::Entry::getStarving(bool *starving) const
{
    *starving = 0;

    if(m_instance)
    {
        CHECK_RESULT(m_instance->getStarving(starving));
    }

    return FMOD_OK;
}


SegmentInstance::State SegmentBuffer::Entry::getState() const
{
    if(m_instance)
    {
        return m_instance->getState();
    }
    else
    {
        return SegmentInstance::Empty;
    }
}


const Segment *SegmentBuffer::Entry::getSegment() const
{
    if(m_instance)
    {
        return m_instance->getSegment();
    }
    else
    {
        return 0;
    }
}


FMOD_UINT64 SegmentBuffer::Entry::getStartTime() const
{
    if(m_instance)
    {
        return m_instance->getStartTime();
    }
    else
    {
        return 0;
    }
}


TransitionInfo SegmentBuffer::Entry::getTransition() const
{
    if(m_instance)
    {
        return m_instance->getTransition();
    }
    else
    {
        return TransitionInfo();
    }
}


bool SegmentBuffer::Entry::isUsingSoundBank(SoundBank* soundbank)
{
    if(m_instance)
    {
        return m_instance->isUsingSoundBank(soundbank);
    }
    else
    {
        return false;
    }
}


FMOD_RESULT SegmentPlayer::getNextSegment(Segment **segment, const LinkFilter &filter)
{
    if(!segment)
    {
        return FMOD_ERR_INTERNAL;
    }

    if(!m_queue.isEmpty())
    {
        // only go to the next queued segment if we're approaching the end of the segment
        if(!filter.allows(TransitionType().setEnd(true)))
        {
            *segment = 0;
            return FMOD_OK;
        }
    }
    else if(m_query)
    {
        // ask for the next segment
        unsigned int prev_segment = m_buffer.getLastCachedSegment();
        unsigned int next_segment;

        CHECK_RESULT(m_query->getNextSegment(prev_segment, filter, &next_segment));
        if(next_segment)
        {
            addSegment(next_segment);
        }
    }

    // get the next segment from the queue
    Segment *tmp;
    m_queue.dequeue(&tmp);

    if(tmp && !tmp->hasLength())
    {
        // we have a zero-length segment; try to skip it

        // maximum number of callbacks to try
        int callbacks_left = 10;

        // keep getting segments until
        // we run out or we hit a non-zero-length segment
        Segment *prev_segment = tmp;
        while(tmp && !tmp->hasLength())
        {
            if(m_queue.isEmpty() && callbacks_left > 0)
            {
                if(m_query)
                {
                    unsigned int next_segment;

                    CHECK_RESULT(m_query->getNextSegment(tmp->getID(), filter, &next_segment));
                    if(next_segment)
                    {
                        addSegment(next_segment);
                    }
                }

                --callbacks_left;
            }

            // get the next segment from the queue
            prev_segment = tmp;
            m_queue.dequeue(&tmp);
        }

        if(!tmp)
        {
            // queue was emptied; use the last valid segment
            tmp = prev_segment;
        }
    }

    *segment = tmp;

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT SegmentPlayer::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

    if (m_channelgroup)
    {
        CHECK_RESULT(((ChannelGroupI *)m_channelgroup)->getMemoryUsed(tracker));
    }

    CHECK_RESULT(m_queue.getMemoryUsed(tracker));

//        const MusicSync                *m_sync_source;
//        MusicSync                      *m_sync_target;

    return FMOD_OK;
}

#endif

}

#endif
