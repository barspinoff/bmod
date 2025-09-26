#ifndef _FMOD_SEGMENTPLAYER_H
#define _FMOD_SEGMENTPLAYER_H

#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#ifndef _FMOD_H
#include "fmod.h"
#endif
#ifndef _FMOD_COMPOSITIONCORE_H
#include "fmod_compositioncore.h"
#endif
#ifndef _FMOD_TYPES_H
#include "fmod_types.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

#ifndef FIXME_AFTER_GDC
#   define FMOD_SEGMENTPLAYER_BUFFERSIZE 4
#else
#   define FMOD_SEGMENTPLAYER_BUFFERSIZE 2
#endif

namespace FMOD
{
    class System;
    class Sound;
    class Channel;
    class MusicSync;
    class SegmentPlayer;
    class LinkFilter;

    class SegmentQueue
    {
        DECLARE_MEMORYTRACKER

    public:
        SegmentQueue();
        SegmentQueue(int length);

        FMOD_RESULT     init(int length);
        FMOD_RESULT     close();

        bool            enqueue(Segment *segment);
        void            dequeue(Segment **segment = 0);
        void            pop_back(Segment **segment = 0);
        void            clear();

        unsigned int    length() const { return m_length; }
        bool            isEmpty() const { return m_length == 0; }

    private:
        Segment       **m_queue;
        unsigned int    m_max_length;
        unsigned int    m_length;
        unsigned int    m_current;

        unsigned int    endPos() const;
    };

    class MusicSettings;

    class PlaybackHelperI : public PlaybackHelper
    {
    public:
        PlaybackHelperI();

        FMOD_RESULT init(SegmentPlayer *player, MusicSettings *musicsettings);

        void setPaused(bool paused)                     { m_paused = paused; }
        void setPauseTime(FMOD_UINT64 pausetime)        { m_pausetime = pausetime; }

        void setCacheDelay(unsigned int cachedelay)     { m_cache_delay = cachedelay; }
        void setMinimumDelay(unsigned int minimumdelay) { m_minimumdelay = minimumdelay; }
        void setOutputRate(unsigned int outputrate)     { m_outputrate = outputrate; }

        void setFadeout(bool fadeout);
        void setFadein(bool fadein);

        void setCurrentTime(FMOD_UINT64 current_time)   { m_current_time = current_time; }

        FMOD_RESULT getNextSegment(Segment **segment, const LinkFilter &filter);

        FMOD_RESULT updateFadeState();
        void clearFadeState();

        // PlaybackHelper
        virtual FMOD_RESULT     fireChannelCreated(unsigned int segment_id,
                                                   Channel* channel) const;
        virtual FMOD_RESULT     fireChannelDestroyed(unsigned int segment_id,
                                                     Channel* channel) const;
        virtual FMOD_RESULT     fireSegmentStart(unsigned int segment_id) const;
        virtual FMOD_RESULT     fireSegmentEnd(unsigned int segment_id) const;
        virtual FMOD_RESULT     fireSampleCreate(const FMOD_MUSIC_SAMPLE_INFO& info,
                                                 Sound** sound) const;
        virtual FMOD_RESULT     fireSampleRelease(const FMOD_MUSIC_SAMPLE_INFO& info,
                                                  Sound* sound) const;
        virtual FMOD_RESULT     firePositionChange(unsigned int segment_id,
                                                   unsigned int position) const;

        virtual bool            getPaused()  const      { return m_paused; }
        virtual FMOD_UINT64     getPauseTime() const    { return m_pausetime; }

        virtual FMOD_UINT64     getLookAheadTime() const;
        virtual FMOD_UINT64     getCacheTime() const;
        virtual unsigned int    getMinimumDelay() const { return m_minimumdelay; }
        virtual unsigned int    getOutputRate() const   { return m_outputrate; }
        virtual FMOD_UINT64     calcSamples(float time_sec) const;
        virtual float           calcSeconds(FMOD_UINT64 samples) const;

        virtual bool            getFadein() const       { return m_fadein; }
        virtual bool            getFadeout() const      { return m_fadeout; }
        virtual FMOD_UINT64     getFadeStart() const    { return m_fadestart; }
        virtual FMOD_UINT64     getFadeEnd() const;

        virtual void            startFade(FMOD_UINT64 start_time) const;
        virtual void            delaySyncStart(FMOD_UINT64 delta);
        virtual void            updateSync(FMOD_UINT64 start_time,
                                           const Segment *segment,
                                           bool force = false) const;
        virtual FMOD_UINT64     getCurrentTime() const { return m_current_time; }
        virtual FMOD_UINT64     getNextSyncTime(FMOD_UINT64 time) const;
        virtual FMOD_RESULT     getDSPClock(FMOD_UINT64 *time) const;
        virtual FMOD_RESULT     playSound(Sound *sound, Channel **channel) const;

    private:
        SegmentPlayer  *m_player;

        bool            m_paused;
        FMOD_UINT64     m_pausetime;
        FMOD_UINT64     m_current_time;

        unsigned int    m_lookahead_delay;
        unsigned int    m_cache_delay;
        unsigned int    m_minimumdelay;
        unsigned int    m_outputrate;

        bool            m_fadeout;
        bool            m_fadein;
        FMOD_UINT64     m_fadestart;
        FMOD_UINT64     m_fadelength;
        float           m_fadestart_volume;
        MusicSettings  *m_musicsettings;
    };

    class SegmentBuffer
    {
    public:
        SegmentBuffer();

        class Entry
        {
        public:
            Entry()
                : m_instance(0)
            { }

            FMOD_RESULT init();
            FMOD_RESULT update(const Entry *prev_entry);
            FMOD_RESULT cache(const PlaybackHelper *helper,
                              const Entry *prev_entry,
                              const TransitionInfo &transition,
                              Segment *segment);
            FMOD_RESULT stop();
            FMOD_RESULT clear();
            FMOD_RESULT getPosition(FMOD_UINT64 current_time,
                                    FMOD_UINT64 &position) const;
            FMOD_RESULT getLength(FMOD_UINT64 &length);
            FMOD_RESULT pause();
            FMOD_RESULT unpause(FMOD_UINT64 unpause_time);
            FMOD_RESULT seek(FMOD_SINT64 delta, FMOD_UINT64 seek_time,
                             FMOD_UINT64 min_delay);

            FMOD_RESULT     getStarving(bool *starving) const;
            SegmentInstance::State getState() const;
            const Segment  *getSegment() const;
            FMOD_UINT64     getStartTime() const;
            TransitionInfo  getTransition() const;

            bool            isUsingSoundBank(SoundBank* soundbank);

        private:
            SegmentInstance    *m_instance;
        };

        FMOD_RESULT     init(PlaybackHelperI *helper);
        FMOD_RESULT     close();

        FMOD_RESULT     start();
        FMOD_RESULT     stop();
        FMOD_RESULT     update();
        FMOD_RESULT     clear();

        FMOD_RESULT     stopEntries();
        FMOD_RESULT     setPaused(bool paused);
        bool            getPaused() const   { return m_helper->getPaused(); }
        FMOD_RESULT     setPosition(unsigned int position);
        FMOD_RESULT     getPosition(unsigned int *position) const;
        bool            isPlaying() const;
        bool            isEmpty() const;
        FMOD_RESULT     getStarving(bool *starving) const;

        bool            isUsingSoundBank(SoundBank* soundbank);

        unsigned int    getStartSegment() const;
        unsigned int    getLastCachedSegment() const;

    private:
        Entry           m_buffer[FMOD_SEGMENTPLAYER_BUFFERSIZE];
        unsigned int    m_start;
        unsigned int    m_count;

        enum State
        {
            Playing,
            Stopped,
            StartPending,
            StopPending
        };
        State           m_state;
        unsigned int    m_last_cached_segment;

        PlaybackHelperI *m_helper;

        unsigned int    m_start_position;

        FMOD_RESULT     cacheNextSegment();
        FMOD_RESULT     cacheSegment(const TransitionInfo &transition, Segment *segment);

        unsigned int    calcIndex(int start_offset) const;
        FMOD_RESULT     advanceStart();
        bool            advanceEnd();

        const Entry    &getStart() const    { return m_buffer[m_start]; }
        Entry          &getStart()          { return m_buffer[m_start]; }
        const Entry    &getEnd() const;
        Entry          &getEnd();
        const Entry    &getEntry(int index) const;
        Entry          &getEntry(int index);
    };

    class MusicQuery
    {
    public:
        /*!
         * \fn MusicQuery::getNextSegment(unsigned int current_segment,
         *                                const LinkFilter &filter,
         *                                unsigned int *next_segment)
         *
         * Gets the next segment, based on \a current_segment and the current
         * state.
         * Stores the next segment in \a next_segment. Only follows links
         * allowed by \a filter.
        */
        virtual FMOD_RESULT getNextSegment(unsigned int current_segment,
                                           const LinkFilter &filter,
                                           unsigned int *next_segment) = 0;
    };

    class MusicObserver
    {
    public:
        /*!
         * \fn MusicObserver::updatePosition(unsigned int segment,
         *                                   unsigned int position_ms)
         * Called when the current position changes.
        */
        virtual FMOD_RESULT updatePosition(unsigned int segment,
                                           unsigned int position_ms) = 0;
        /*!
         * \fn MusicObserver::channelCreated(unsigned int segment, Channel* channel)
         * Called when a channel is created to play a segment.
        */
        virtual FMOD_RESULT channelCreated(unsigned int segment, Channel* channel) = 0;
        /*!
         * \fn MusicObserver::channelDestroyed(unsigned int segment, Channel* channel)
         * Called when a channel is destroyed after a segment ends.
        */
        virtual FMOD_RESULT channelDestroyed(unsigned int segment, Channel* channel) = 0;
        /*!
         * \fn MusicObserver::startSegment(unsigned int segment)
         * Called when a segment is started.
        */
        virtual FMOD_RESULT startSegment(unsigned int segment) = 0;
        /*!
         * \fn MusicObserver::endSegment(unsigned int segment)
         * Called when a segment ends.
        */
        virtual FMOD_RESULT endSegment(unsigned int segment) = 0;
        /*!
         * \fn MusicObserver::createSample(FMOD_MUSIC_SAMPLE_INFO& info, Sound** sound)
         * Called when a sample needs to be created by the user.
        */
        virtual FMOD_RESULT createSample(const FMOD_MUSIC_SAMPLE_INFO& info, Sound** sound) = 0;
        /*!
         * \fn MusicObserver::releaseSample(FMOD_MUSIC_SAMPLE_INFO& info, Sound* sound)
         * Called when the music system is finished with a sample.
        */
        virtual FMOD_RESULT releaseSample(const FMOD_MUSIC_SAMPLE_INFO& info, Sound* sound) = 0;
    };

    class SegmentPlayer
    {
        DECLARE_MEMORYTRACKER

    public:
        SegmentPlayer();

        FMOD_RESULT     init(System *system, ChannelGroup *channelgroup,
                             int queue_length, MusicSettings *musicsettings);
        FMOD_RESULT     close();
        FMOD_RESULT     release();

        FMOD_RESULT     start();
        FMOD_RESULT     stop();
        FMOD_RESULT     update();

        FMOD_RESULT     setPaused(bool paused)                      { return m_buffer.setPaused(paused); }
        bool            getPaused() const                           { return m_buffer.getPaused(); }
        void            setFadeout(bool fadeout)                    { m_helper.setFadeout(fadeout); }
        bool            getFadeout() const                          { return m_helper.getFadeout(); }
        void            setFadein(bool fadein)                      { m_helper.setFadein(fadein); }
        bool            getFadein() const                           { return m_helper.getFadein(); }
        bool            isPlaying() const                           { return m_buffer.isPlaying(); }
        bool            isEmpty() const;
        FMOD_RESULT     getStarving(bool *starving) const           { return m_buffer.getStarving(starving); }
        unsigned int    getCurrentSegment() const                   { return m_buffer.getStartSegment(); }
        FMOD_RESULT     setPosition(unsigned int position)          { return m_buffer.setPosition(position); }
        FMOD_RESULT     getPosition(unsigned int *position) const   { return m_buffer.getPosition(position); }
        void            setSyncTarget(MusicSync *target)            { m_sync_target = target; }
        void            setSyncSource(const MusicSync *source)      { m_sync_source = source; }
        void            setSyncStyle(Theme::SyncStyle style)        { m_sync_style = style; }

        FMOD_RESULT     addSegment(unsigned int id);
        FMOD_RESULT     clearQueue();
        FMOD_RESULT     stopAll();
        FMOD_RESULT     clearAll();
        FMOD_RESULT     removeLastSegment();

        FMOD_RESULT     getSegmentCount(unsigned int *count) const;

        void            setQuery(MusicQuery *query)                 { m_query = query; }
        void            setObserver(MusicObserver *observer)        { m_observer = observer; }

        FMOD_RESULT     getNextSegment(Segment **segment, const LinkFilter &filter);
        FMOD_UINT64     getNextSyncTime(FMOD_UINT64 time);

        System         *getSystem()                                 { return m_system; }
        ChannelGroup   *getChannelGroup()                           { return m_channelgroup; }
        MusicSync      *getSyncTarget()                             { return m_sync_target; }
        const MusicSync *getSyncSource() const                      { return m_sync_source; }

        bool            isUsingSoundBank(SoundBank* soundbank)      { return m_buffer.isUsingSoundBank(soundbank); }

    private:
        System                         *m_system;
        ChannelGroup                   *m_channelgroup;
        SegmentQueue                    m_queue;
        SegmentBuffer                   m_buffer;
        PlaybackHelperI                 m_helper;

        const MusicSync                *m_sync_source;
        MusicSync                      *m_sync_target;
        Theme::SyncStyle                m_sync_style;

        friend class PlaybackHelperI;
        MusicQuery                     *m_query;
        MusicObserver                  *m_observer;
    };
}

#endif

#endif
