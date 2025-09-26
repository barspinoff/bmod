#ifndef _FMOD_MUSICENGINE_H
#define _FMOD_MUSICENGINE_H

#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#ifndef __FMOD_EVENT_H__
#include "fmod_event.h"
#endif

#include "fmod_compositionconditions.h"
#include "fmod_segmentplayer.h"
#include "fmod_linkedlist.h"

#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

class Theme;

namespace FMOD
{
    class CueStateTable
    {
        DECLARE_MEMORYTRACKER

    public:
        CueStateTable() { }

        FMOD_RESULT     init();
        FMOD_RESULT     close();

        FMOD_RESULT     clear();

        FMOD_RESULT     activateCue(unsigned int cue_id);
        FMOD_RESULT     deactivateCue(unsigned int cue_id);

        unsigned int    getActivationCount(unsigned int cue_id) const;

    private:
        LinkedListNode  m_cuestates;

        class CueStateItem;
        CueStateItem   *findCue(unsigned int cue_id) const;
    };


    class ThemeStack
    {
        DECLARE_MEMORYTRACKER

    public:
        ThemeStack();
        ThemeStack(int length);

        FMOD_RESULT     init(int length);
        FMOD_RESULT     close();

        unsigned int    addItem(unsigned int id);
        void            removeItem(unsigned int stack_id);
        void            clear();

        struct StackItem;
        void            getTop(StackItem *item) const;

        unsigned int    length() const { return m_length; }
        bool            isEmpty() const { return m_length == 0; }

    private:
        unsigned int    m_max_length;
        unsigned int    m_length;
        unsigned int    m_next_stack_id;
        StackItem      *m_stack;
    };


    class MusicState
    {
    public:
        virtual FMOD_RESULT     addTheme(unsigned int theme_id,
                                         unsigned int *stack_id = 0) = 0;
        virtual FMOD_RESULT     removeTheme(unsigned int stack_id) = 0;
        virtual bool            isCueActive(unsigned int cue_id) const = 0;
        virtual unsigned int    getThemeStackTop() const = 0;
        virtual unsigned int    getSceneStackTop() const = 0;
    };


    class MusicStatePrimary : public MusicState
    {
        DECLARE_MEMORYTRACKER

    public:
        MusicStatePrimary();
        ~MusicStatePrimary();

        FMOD_RESULT     init(unsigned int stackheight);
        FMOD_RESULT     close();

        FMOD_RESULT     clear();

        FMOD_RESULT     activateCue(unsigned int cue_id);
        FMOD_RESULT     deactivateCue(unsigned int cue_id);

        // MusicState
        FMOD_RESULT     addTheme(unsigned int theme_id, unsigned int *stack_id = 0);
        FMOD_RESULT     removeTheme(unsigned int stack_id);
        bool            isCueActive(unsigned int cue_id) const;
        unsigned int    getThemeStackTop() const;
        unsigned int    getSceneStackTop() const;

    private:
        ThemeStack      m_themestack;
        CueStateTable   m_cuestates;
    };

    class MusicStateSecondary : public MusicState
    {
        DECLARE_MEMORYTRACKER

    public:
        MusicStateSecondary(const MusicState *primary);

        FMOD_RESULT     clear();

        // MusicState
        FMOD_RESULT     addTheme(unsigned int theme_id, unsigned int *stack_id = 0);
        FMOD_RESULT     removeTheme(unsigned int stack_id);
        bool            isCueActive(unsigned int cue_id) const;
        unsigned int    getThemeStackTop() const;
        unsigned int    getSceneStackTop() const;

    private:
        unsigned int      m_themestacktop;
        const MusicState *m_primary;
    };

    class ThemeStackEntry
    {
    public:
        ThemeStackEntry() : m_state(0), m_stack_id(0) { }
        ThemeStackEntry(MusicState *state, unsigned int stack_id)
            : m_state(state), m_stack_id(stack_id)
        { }

        MusicState     *getState() const { return m_state; }
        unsigned int    getStackId() const { return m_stack_id; }

    private:
        MusicState     *m_state;
        unsigned int    m_stack_id;
    };

    class MusicSync
    {
    public:
        MusicSync();
        ~MusicSync();

        void clear();

        Segment::TimeSignature  getTimeSignature() const  { return m_time_signature; }
        float                   getBeatsPerMinute() const { return m_beatsperminute; }
        FMOD_UINT64             getStartTime() const      { return m_start_time; }
        unsigned int            getOutputRate() const     { return m_outputrate; }
        FMOD_UINT64             getFadeStart() const      { return m_fadestart; }
        FMOD_UINT64             getFadeLength() const     { return m_fadelength; }
        void                    getCurrentBeat(FMOD_UINT64 time, int *bar, int *beat) const;
        float                   calcFadeProgress(FMOD_UINT64 time) const;

        void setTimeSignature(Segment::TimeSignature ts)  { m_time_signature = ts; }
        void setBeatsPerMinute(float bpm)                 { m_beatsperminute = bpm; }
        void setStepSequence(unsigned int steps)          { m_stepsequence = steps; }
        void setStartTime(FMOD_UINT64 start_time)         { m_start_time = start_time; }
        void setFadeStart(FMOD_UINT64 fadestart)          { m_fadestart = fadestart; }
        void setFadeLength(unsigned int fadelength);  //fadelength in milliseconds
        void setOutputRate(unsigned int outputrate)       { m_outputrate = outputrate; }

        FMOD_UINT64 getNextSyncTime(FMOD_UINT64 min_time, Theme::SyncStyle style) const;

    private:
        Segment::TimeSignature  m_time_signature;
        float                   m_beatsperminute;
        FMOD_UINT64             m_start_time;
        FMOD_UINT64             m_fadestart;
        FMOD_UINT64             m_fadelength;
        unsigned int            m_outputrate;
        unsigned int            m_stepsequence;
    };


    class SegmentPlayer;
    class System;

    class LinkFilter
    {
    public:
        virtual ~LinkFilter() { }

        virtual bool allows(const Link *link) const = 0;
        virtual bool allows(const TransitionType &transition) const = 0;
    };

    class MusicEngine : public MusicObserver
    {
        DECLARE_MEMORYTRACKER

    public:
        MusicEngine();

        FMOD_RESULT     init(System *system, int numplayers, MusicSettings *musicsettings);
        FMOD_RESULT     close();
        FMOD_RESULT     release();

        FMOD_RESULT     start();
        FMOD_RESULT     stop();
        FMOD_RESULT     reset();
        FMOD_RESULT     setVolume(float volume);
        FMOD_RESULT     getVolume(float *volume);
        FMOD_RESULT     setPaused(bool paused);
        FMOD_RESULT     getPaused(bool *paused);
        FMOD_RESULT     setMute(bool mute);
        FMOD_RESULT     getMute(bool *mute);
        FMOD_RESULT     getInfo(FMOD_MUSIC_INFO *info);
        FMOD_RESULT     setCallback(FMOD_MUSIC_CALLBACK callback, void *userdata);
        FMOD_RESULT     update();

        FMOD_RESULT     beginTheme(unsigned int theme_id, ThemeStackEntry *stack_entry);
        FMOD_RESULT     endTheme(const ThemeStackEntry &stack_entry);

        FMOD_RESULT     beginCue(unsigned int cue_id);
        FMOD_RESULT     endCue(unsigned int cue_id);
        FMOD_RESULT     promptCue(unsigned int cue_id);

        const MusicState &getState() const { return m_primary_state; }
        ChannelGroup   *getChannelGroup() const { return m_channelgroup; }

        FMOD_RESULT     releaseSoundBankReferences(SoundBank* soundbank);

        // MusicObserver
        FMOD_RESULT updatePosition(unsigned int segment, unsigned int position_ms);
        FMOD_RESULT channelCreated(unsigned int segment, Channel* channel);
        FMOD_RESULT channelDestroyed(unsigned int segment, Channel* channel);
        FMOD_RESULT startSegment(unsigned int segment);
        FMOD_RESULT endSegment(unsigned int segment);
        FMOD_RESULT createSample(const FMOD_MUSIC_SAMPLE_INFO& info, Sound** sound);
        FMOD_RESULT releaseSample(const FMOD_MUSIC_SAMPLE_INFO& info, Sound* sound);

    protected:
        class PlayerEntry : public MusicQuery
        {
        public:
            PlayerEntry(SegmentPlayer *player, const MusicState *primary);

            FMOD_RESULT reset();

            SegmentPlayer *player() const { return m_player; }
            MusicStateSecondary &secondarystate() { return m_secondarystate; }

            void setState(MusicState *state) { m_state = state; }
            bool isEmpty() const;

            void setPromptedTheme(unsigned int theme_id) { m_prompted_theme = theme_id; }
            unsigned int getPromptedTheme() const { return m_prompted_theme; }
            bool hasPromptedTheme() const { return m_prompted_theme != 0; }

            // MusicQuery
            FMOD_RESULT getNextSegment(unsigned int current_segment,
                                       const LinkFilter &filter,
                                       unsigned int *next_segment);

        private:
            SegmentPlayer   *m_player;
            MusicState      *m_state;
            MusicStateSecondary m_secondarystate;
            unsigned int m_prompted_theme;
        };

        FMOD_RESULT     startTransitionTimer(FMOD_UINT64 timeout);
        FMOD_RESULT     beginDefaultTransition(unsigned int target_theme);
        FMOD_RESULT     switchMasterPlayer(PlayerEntry *new_master);
        PlayerEntry    *findSecondaryPlayer(bool empty);
        PlayerEntry    *findSecondaryPlayerWithTheme(unsigned int theme_id);

    private:
        FMOD_RESULT     beginThemeInternal(unsigned int theme_id,
                                           ThemeStackEntry *stack_entry,
                                           bool prompted);

        System             *m_system;
        int                 m_numplayers;
        PlayerEntry        *m_players;
        PlayerEntry        *m_primary_player;
        PlayerEntry        *m_master_player;
        bool                m_paused;
        bool                m_playing;
        MusicStatePrimary   m_primary_state;
        MusicSync           m_musicsync;
        ChannelGroup       *m_channelgroup;
        FMOD_UINT64         m_timer_end;
        int                 m_current_bar;
        int                 m_current_beat;

        FMOD_MUSIC_CALLBACK m_callback;
        void               *m_callbackdata;
    };
}

#endif

#endif
