#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#include "fmod_musicengine.h"
#include "fmod_musicsystemi.h"

#include "fmod_autocleanup.h"
#include "fmod_segmentplayer.h"
#include "fmod_compositioncore.h"
#include "fmod_eventsystemi.h"

namespace FMOD
{


// utility functions
namespace
{

FMOD_RESULT getStartSegment(unsigned int theme_id, const MusicState &state,
                            unsigned int *segment)
{
    Theme *theme = ThemeRepository::repository()->getTheme(theme_id);
    if(!theme)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    unsigned int segments[FMOD_MUSIC_MAX_LINKS_PER_SEGMENT];
    int count = FMOD_MUSIC_MAX_LINKS_PER_SEGMENT;   
    CHECK_RESULT(theme->getStartSegments(segments, count));

    *segment = 0;

    for(int i = 0; i < count; ++i)
    {
        Condition condition;
        CHECK_RESULT(theme->getSegmentCondition(segments[i], condition));

        bool active;
        CHECK_RESULT(condition.evaluate(state, active));

        if(active)
        {
            // this link is active, so follow it
            *segment = segments[i];
            break;
        }
    }

    return FMOD_OK;
}

}


/*
    CueStateTable
*/

class CueStateTable::CueStateItem : public LinkedListNode
{
public:
    CueStateItem() : LinkedListNode(), cue_id(0), active_count(0) { }

    unsigned int    cue_id;
    unsigned int    active_count;
};

FMOD_RESULT CueStateTable::init()
{
    return FMOD_OK;
}


FMOD_RESULT CueStateTable::close()
{
    LinkedListNode *node = m_cuestates.getNext();

    while(node != &m_cuestates)
    {
        LinkedListNode *next = node->getNext();
        EventSystem_Memory_Free(node);
        node = next;
    }

    return FMOD_OK;
}


FMOD_RESULT CueStateTable::clear()
{
    CHECK_RESULT(close());
    m_cuestates.initNode();

    return FMOD_OK;
}


FMOD_RESULT CueStateTable::activateCue(unsigned int cue_id)
{
    CueStateItem *item = findCue(cue_id);

    if(!item)
    {
        item = EventSystem_Object_Alloc(CueStateItem);
        if(!item)
        {
            return FMOD_ERR_MEMORY;
        }

        item->cue_id = cue_id;
        item->addBefore(&m_cuestates);
    }

    ++item->active_count;

    return FMOD_OK;
}


FMOD_RESULT CueStateTable::deactivateCue(unsigned int cue_id)
{
    CueStateItem *item = findCue(cue_id);

    if(item)
    {
        --item->active_count;
    }

    return FMOD_OK;
}


unsigned int CueStateTable::getActivationCount(unsigned int cue_id) const
{
    CueStateItem *item = findCue(cue_id);

    if(item)
    {
        return item->active_count;
    }

    return 0;
}


CueStateTable::CueStateItem *CueStateTable::findCue(unsigned int cue_id) const
{
    CueStateItem *item = (CueStateItem *)m_cuestates.getNext();

    while(item != &m_cuestates)
    {
        if(item->cue_id == cue_id)
        {
            break;
        }

        item = (CueStateItem *)item->getNext();
    }

    if(item == &m_cuestates)
    {
        item = 0;
    }

    return item;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CueStateTable::getMemoryUsedImpl(MemoryTracker *tracker)
{
    for (LinkedListNode *node = m_cuestates.getNext(); node != &m_cuestates; node = node->getNext())
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(CueStateItem));
    }

    return FMOD_OK;
}

#endif


/*
    ThemeStack
*/

struct ThemeStack::StackItem
{
    unsigned int stack_id;
    unsigned int theme_id;
};


ThemeStack::ThemeStack()
    : m_max_length(0), m_length(0), m_next_stack_id(0), m_stack(0)
{
}


ThemeStack::ThemeStack(int length)
    : m_max_length(0), m_length(0), m_next_stack_id(0), m_stack(0)
{
    init(length);
}


FMOD_RESULT ThemeStack::init(int length)
{
    m_max_length    = length;
    m_length        = 0;
    m_stack         = 0;
    m_next_stack_id = 1;

    if(m_max_length > 0)
    {
        m_stack = (StackItem *)EventSystem_Memory_Calloc(sizeof(*m_stack) * m_max_length);
        if(!m_stack)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT ThemeStack::close()
{
    if(m_stack)
    {
        EventSystem_Memory_Free(m_stack);
    }

    return FMOD_OK;
}


unsigned int ThemeStack::addItem(unsigned int id)
{
    if(m_length < m_max_length)
    {
        m_stack[m_length].theme_id = id;
        m_stack[m_length].stack_id = m_next_stack_id;

        ++m_next_stack_id;
        ++m_length;

        return m_stack[m_length - 1].stack_id;
    }

    return 0;
}


void ThemeStack::removeItem(unsigned int stack_id)
{
    unsigned int i;

    for(i = 0; i < m_length; ++i)
    {
        if(m_stack[i].stack_id == stack_id)
        {
            break;
        }
    }

    if(i < m_length)
    {
        // we found the item; decrement length
        --m_length;

        // move the other items over the top of the removed one
        while(i < m_length)
        {
            // i + 1 is ok here because we decremented m_length above
            m_stack[i] = m_stack[i + 1];
            ++i;
        }
    }
}


void ThemeStack::clear()
{
    m_length = 0;
}


void ThemeStack::getTop(StackItem *item) const
{
    if(m_length > 0)
    {
        *item = m_stack[m_length - 1];
    }
    else
    {
        item->theme_id = 0;
        item->stack_id = 0;
    }
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT ThemeStack::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (m_stack)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*m_stack) * m_max_length);
    }

    return FMOD_OK;
}

#endif


/*
    MusicStatePrimary
*/

MusicStatePrimary::MusicStatePrimary()
{
}


MusicStatePrimary::~MusicStatePrimary()
{
}


FMOD_RESULT MusicStatePrimary::init(unsigned int stackheight)
{
    CHECK_RESULT(m_themestack.init(stackheight));
    CHECK_RESULT(m_cuestates.init());

    return FMOD_OK;
}


FMOD_RESULT MusicStatePrimary::close()
{
    CHECK_RESULT(m_themestack.close());
    CHECK_RESULT(m_cuestates.close());

    return FMOD_OK;
}


FMOD_RESULT MusicStatePrimary::clear()
{
    m_themestack.clear();
    CHECK_RESULT(m_cuestates.clear());

    return FMOD_OK;
}


FMOD_RESULT MusicStatePrimary::addTheme(unsigned int theme_id, unsigned int *stack_id)
{
    unsigned int tmp_stack_id = m_themestack.addItem(theme_id);

    if(stack_id)
    {
        *stack_id = tmp_stack_id;
    }

    return FMOD_OK;
}


FMOD_RESULT MusicStatePrimary::removeTheme(unsigned int stack_id)
{
    m_themestack.removeItem(stack_id);

    return FMOD_OK;
}


FMOD_RESULT MusicStatePrimary::activateCue(unsigned int cue_id)
{
    return m_cuestates.activateCue(cue_id);
}


FMOD_RESULT MusicStatePrimary::deactivateCue(unsigned int cue_id)
{
    return m_cuestates.deactivateCue(cue_id);
}


bool MusicStatePrimary::isCueActive(unsigned int cue_id) const
{
    unsigned int count = m_cuestates.getActivationCount(cue_id);

    return count > 0;
}


unsigned int MusicStatePrimary::getThemeStackTop() const
{
    ThemeStack::StackItem item;

    m_themestack.getTop(&item);

    return item.theme_id;
}


unsigned int MusicStatePrimary::getSceneStackTop() const
{
    return 1; // FIXME this will change post-GDC
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT MusicStatePrimary::getMemoryUsedImpl(MemoryTracker *tracker)
{
    CHECK_RESULT(m_themestack.getMemoryUsed(tracker));
    CHECK_RESULT(m_cuestates.getMemoryUsed(tracker));

    return FMOD_OK;
}

#endif


/*
    MusicStateSecondary
*/

MusicStateSecondary::MusicStateSecondary(const MusicState *primary)
    : m_themestacktop(0), m_primary(primary)
{
}


FMOD_RESULT MusicStateSecondary::clear()
{
    m_themestacktop = 0;

    return FMOD_OK;
}


FMOD_RESULT MusicStateSecondary::addTheme(unsigned int theme_id,
                                          unsigned int *stack_id)
{
    m_themestacktop = theme_id;
    if(stack_id)
    {
        *stack_id = theme_id;
    }

    return FMOD_OK;
}


FMOD_RESULT MusicStateSecondary::removeTheme(unsigned int stack_id)
{
    if(stack_id == m_themestacktop)
    {
        m_themestacktop = 0;
    }

    return FMOD_OK;
}


bool MusicStateSecondary::isCueActive(unsigned int cue_id) const
{
    if(m_primary)
    {
        return m_primary->isCueActive(cue_id);
    }

    return false;
}


unsigned int MusicStateSecondary::getThemeStackTop() const
{
    return m_themestacktop;
}


unsigned int MusicStateSecondary::getSceneStackTop() const
{
    if(m_primary)
    {
        return m_primary->getSceneStackTop();
    }

    return 0;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT MusicStateSecondary::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif


/*
    MusicSync
*/
MusicSync::MusicSync()
    : m_beatsperminute(0), m_start_time(0), m_fadestart(0), m_fadelength(0),
      m_outputrate(0), m_stepsequence(0)
{
}


MusicSync::~MusicSync()
{
}


void MusicSync::clear()
{
    *this = MusicSync();
}


void MusicSync::getCurrentBeat(FMOD_UINT64 time, int *bar, int *beat) const
{
    if(m_outputrate == 0 || m_time_signature.lower == 0 ||
       m_time_signature.upper == 0)
    {
        *bar = 0;
        *beat = 0;
    }
    else if(time < m_start_time)
    {
        *bar = 0;
        *beat = 0;
    }
    else
    {
        float beats_per_second = m_beatsperminute / 60.0f;
        // bps is in terms of 1/4 notes
        float notes_per_second = beats_per_second * m_time_signature.lower / 4.0f;
        float bars_per_second = notes_per_second / m_time_signature.upper;
        FMOD_UINT64 samples_per_note = (FMOD_UINT64)(m_outputrate / notes_per_second + 0.5f);
        FMOD_UINT64 samples_per_bar = (FMOD_UINT64)(m_outputrate / bars_per_second + 0.5f);

        FMOD_UINT64 offset = time - m_start_time;
        *bar = (int)(offset / samples_per_bar + 1);

        offset = offset % samples_per_bar;
        *beat = (int)(offset / samples_per_note + 1);
    }
}


void MusicSync::setFadeLength(unsigned int fadelength)
{
    float fadelength_sec = fadelength / 1000.0f;
    m_fadelength = (FMOD_UINT64)(m_outputrate * fadelength_sec + 0.5f);
}

FMOD_UINT64 MusicSync::getNextSyncTime(FMOD_UINT64 min_time,
                                       Theme::SyncStyle style) const
{
    if(m_outputrate == 0 || m_time_signature.lower == 0 ||
       m_time_signature.upper == 0)
    {
        return min_time;
    }

    Quantization quantization;

    switch(style)
    {
    case Theme::NoSync:
        quantization.setFree(true);
        break;
    case Theme::SyncToBar:
        quantization.setBar(true);
        break;
    case Theme::SyncToStepSequence:
        quantization.setBeat(true);
        break;
    }

    return Segment::quantizeTime(true, min_time, quantization, m_start_time,
                                 m_beatsperminute, m_outputrate, m_time_signature,
                                 m_stepsequence);
}


/*
    MusicEngine
*/

MusicEngine::MusicEngine()
    : m_system(0), m_numplayers(0), m_players(0), m_primary_player(0),
      m_master_player(0), m_paused(false), m_playing(false),
      m_primary_state(), m_channelgroup(0), m_timer_end(0), m_current_bar(0),
      m_current_beat(0), m_callback(0), m_callbackdata(0)
{
}


FMOD_RESULT MusicEngine::init(System *system, int numplayers, MusicSettings *musicsettings)
{
    AutoClose<MusicEngine> engine_cleanup(this);

    m_system        = system;
    m_numplayers    = numplayers;

    CHECK_RESULT(system->createChannelGroup("music engine", &m_channelgroup));

    musicsettings->setChannelGroup(m_channelgroup);

    if(m_numplayers > 0)
    {
        m_players = (PlayerEntry *)EventSystem_Memory_Calloc(m_numplayers * sizeof(*m_players));
        if(!m_players)
        {
            return FMOD_ERR_MEMORY;
        }

        int i;
        for(i = 0; i < m_numplayers; ++i)
        {
            SegmentPlayer *player = (SegmentPlayer *)EventSystem_Object_Alloc(SegmentPlayer);
            if(!player)
            {
                return FMOD_ERR_MEMORY;
            }
            AutoRelease<SegmentPlayer> player_cleanup(player);
            CHECK_RESULT(player->init(system, m_channelgroup, 10, musicsettings));

            player->setObserver(this);

            new (&m_players[i]) PlayerEntry(player, &m_primary_state);
            player_cleanup.releasePtr();
        }

        m_primary_player = &m_players[0];
        m_primary_player->setState(&m_primary_state);

        m_master_player = m_primary_player;
        m_master_player->player()->setSyncTarget(&m_musicsync);

        for(i = 0; i < m_numplayers; ++i)
        {
            m_players[i].player()->setSyncSource(&m_musicsync);
        }
    }

    CHECK_RESULT(m_primary_state.init(10));

    engine_cleanup.releasePtr();

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::close()
{
    if(m_players)
    {
        for(int i = 0; i < m_numplayers; ++i)
        {
            if(m_players[i].player())
            {
                CHECK_RESULT(m_players[i].player()->release());
            }
        }

        EventSystem_Memory_Free(m_players);
        m_players = 0;
    }

    if(m_channelgroup)
    {
        CHECK_RESULT(m_channelgroup->release());
        m_channelgroup = 0;
    }

    CHECK_RESULT(m_primary_state.close());

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::release()
{
    CHECK_RESULT(close());

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::start()
{
    m_playing = true;

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::stop()
{
    for(int i = 0; i < m_numplayers; ++i)
    {
        CHECK_RESULT(m_players[i].player()->stop());
    }

    m_playing = false;

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::reset()
{
    // reset all players
    for(int i = 0; i < m_numplayers; ++i)
    {
        CHECK_RESULT(m_players[i].reset());
    }

    // clear the music state and sync info
    CHECK_RESULT(m_primary_state.clear());
    m_musicsync.clear();

    // clear the transition timer
    m_timer_end = 0;

    if(m_callback)
    {
        CHECK_RESULT(m_callback(FMOD_MUSIC_CALLBACKTYPE_RESET, 0, 0, m_callbackdata));
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::setVolume(float volume)
{
    CHECK_RESULT(m_channelgroup->setVolume(volume));
    return FMOD_OK;
}


FMOD_RESULT MusicEngine::getVolume(float *volume)
{
    CHECK_RESULT(m_channelgroup->getVolume(volume));
    return FMOD_OK;
}


FMOD_RESULT MusicEngine::setPaused(bool paused)
{
    m_paused = paused;

    // pause all players
    for(int i = 0; i < m_numplayers; ++i)
    {
        CHECK_RESULT(m_players[i].player()->setPaused(paused));
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::getPaused(bool *paused)
{
    if(!paused)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *paused = m_paused;

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::setMute(bool mute)
{
    CHECK_RESULT(m_channelgroup->setMute(mute));
    return FMOD_OK;
}


FMOD_RESULT MusicEngine::getMute(bool *mute)
{
    CHECK_RESULT(m_channelgroup->getMute(mute));
    return FMOD_OK;
}


FMOD_RESULT MusicEngine::getInfo(FMOD_MUSIC_INFO *info)
{
    info->starving = false;

    for(int i = 0; i < m_numplayers; ++i)
    {
        bool starving;

        CHECK_RESULT(m_players[i].player()->getStarving(&starving));

        if(starving)
        {
            info->starving = true;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::setCallback(FMOD_MUSIC_CALLBACK callback, void *userdata)
{
    m_callback = callback;
    m_callbackdata = userdata;

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::update()
{
    FMOD_UINT64P time;
    CHECK_RESULT(m_system->getDSPClock(&time.mHi, &time.mLo));

    if(m_timer_end > 0)
    {
        unsigned int segment_id = m_primary_player->player()->getCurrentSegment();

        Segment *segment = 0;
        if(segment_id)
        {
            segment = SegmentRepository::repository()->getSegment(segment_id);
        }

        unsigned int target_theme = m_primary_state.getThemeStackTop();
        if(segment && segment->getTheme() == target_theme)
        {
            // we've reached the target theme; clear the timer
            m_timer_end = 0;
        }
        else
        {
            // check for transition timeout
            if(!segment || time.mValue > m_timer_end)
            {
                // either there is no segment playing, or
                // we didn't reach the target theme in time; do a default transition
                CHECK_RESULT(beginDefaultTransition(target_theme));

                m_timer_end = 0;
            }
        }
    }

    int bar, beat;
    m_musicsync.getCurrentBeat(time.mValue, &bar, &beat);

    if(bar != m_current_bar || beat != m_current_beat)
    {
        if(bar != 0 && beat != 0 && m_callback)
        {
            // fire a beat callback
            CHECK_RESULT(m_callback(FMOD_MUSIC_CALLBACKTYPE_BEAT,
                                    (void *)bar, (void *)beat, m_callbackdata));
        }
        m_current_bar = bar;
        m_current_beat = beat;
    }

    if(!m_master_player->player()->isPlaying())
    {
        // try to promote a secondary player
        PlayerEntry *entry = findSecondaryPlayer(false);

        if(entry)
        {
            CHECK_RESULT(switchMasterPlayer(entry));
        }
    }

    // update the master player first so sync info gets propagated
    CHECK_RESULT(m_master_player->player()->update());

    for(int i = 0; i < m_numplayers; ++i)
    {
        if(&m_players[i] != m_master_player)
        {
            CHECK_RESULT(m_players[i].player()->update());
        }

        if(&m_players[i] != m_primary_player)
        {
            if(!m_players[i].player()->isPlaying())
            {
                m_players[i].setState(&m_players[i].secondarystate());
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::beginTheme(unsigned int theme_id, ThemeStackEntry *stack_entry)
{
    CHECK_RESULT(beginThemeInternal(theme_id, stack_entry, false));

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::beginThemeInternal(unsigned int theme_id,
                                            ThemeStackEntry *stack_entry,
                                            bool prompted)
{
    Theme *theme = ThemeRepository::repository()->getTheme(theme_id);
    if(!theme)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    PlayerEntry *player = 0;

    Theme::StartMode startmode = theme->getStartMode();

    if(startmode == Theme::Sequence)
    {
        unsigned int stack_id;
        CHECK_RESULT(m_primary_state.addTheme(theme_id, &stack_id));

        *stack_entry = ThemeStackEntry(&m_primary_state, stack_id);

        if(m_playing)
        {
            if(!m_primary_player->player()->isPlaying())
            {
                // start this theme
                m_musicsync.clear();
                CHECK_RESULT(switchMasterPlayer(m_primary_player));
                CHECK_RESULT(m_primary_player->player()->start());
                player = m_primary_player;
            }
            else if(theme->getTransitionStyle() != Theme::NoTransition)
            {
                unsigned int timeout = theme->getTimeout();

                if(timeout > 0)
                {
                    // start the transition timer
                    CHECK_RESULT(startTransitionTimer(timeout));
                }
                else
                {
                    // timeout is 0, so do the default transition immediately
                    CHECK_RESULT(beginDefaultTransition(theme_id));
                    player = m_primary_player;

                    // clear the transition timer
                    m_timer_end = 0;
                }
            }
        }
    }
    else if(startmode == Theme::Overlay)
    {
        if(m_playing)
        {
            PlayerEntry *entry = findSecondaryPlayerWithTheme(theme_id);

            if(!entry)
            {
                // start this theme in an empty secondary player
                entry = findSecondaryPlayer(true);
            }

            player = entry;

            if(entry)
            {
                unsigned int stack_id;
                CHECK_RESULT(entry->secondarystate().addTheme(theme_id, &stack_id));

                *stack_entry = ThemeStackEntry(&entry->secondarystate(), stack_id);

                // start the theme, re-triggering if necessary
                entry->player()->setSyncStyle(theme->getSyncStyle());
                CHECK_RESULT(entry->player()->start());

                if(!m_master_player->player()->isPlaying())
                {
                    CHECK_RESULT(switchMasterPlayer(entry));
                }
            }
        }
    }

    if(player)
    {
        if(prompted)
        {
            player->setPromptedTheme(theme_id);
            // update while the cue is still active so the right cue conditions are active
            player->player()->update();
        }
        else
        {
            player->setPromptedTheme(0);
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::endTheme(const ThemeStackEntry &stack_entry)
{
    unsigned int old_stacktop = m_primary_state.getThemeStackTop();

    if(stack_entry.getState() && stack_entry.getStackId())
    {
        CHECK_RESULT(stack_entry.getState()->removeTheme(stack_entry.getStackId()));
    }

    unsigned int new_stacktop = m_primary_state.getThemeStackTop();

    if(new_stacktop != old_stacktop)
    {
        if(new_stacktop && !m_primary_player->hasPromptedTheme())
        {
            Theme *theme = ThemeRepository::repository()->getTheme(new_stacktop);
            if(!theme)
            {
                return FMOD_ERR_INTERNAL;
            }

            startTransitionTimer(theme->getTimeout());
        }
        else
        {
            m_timer_end = 0;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::promptCue(unsigned int cue_id)
{
    unsigned int scene_id = m_primary_state.getSceneStackTop();
    Scene *scene = SceneRepository::repository()->getScene(scene_id);
    if(!scene)
    {
        return FMOD_ERR_INTERNAL;
    }

    CHECK_RESULT(beginCue(cue_id));

    unsigned int theme_id = scene->getThemeForCue(cue_id);
    if(theme_id)
    {
        ThemeStackEntry entry;

        CHECK_RESULT(beginThemeInternal(theme_id, &entry, true));
        CHECK_RESULT(endTheme(entry));
    }

    CHECK_RESULT(endCue(cue_id));

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::beginCue(unsigned int cue_id)
{
    return m_primary_state.activateCue(cue_id);
}


FMOD_RESULT MusicEngine::endCue(unsigned int cue_id)
{
    return m_primary_state.deactivateCue(cue_id);
}


FMOD_RESULT MusicEngine::releaseSoundBankReferences(SoundBank* soundbank)
{
    for(int i = 0; i < m_numplayers; ++i)
    {
        if(m_players[i].player()->isUsingSoundBank(soundbank))
        {
            CHECK_RESULT(m_players[i].reset());
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::startTransitionTimer(FMOD_UINT64 timeout)
{
    FMOD_UINT64P time;
    CHECK_RESULT(m_system->getDSPClock(&time.mHi, &time.mLo));

    int output_rate;
    CHECK_RESULT(m_system->getSoftwareFormat(&output_rate, 0, 0, 0, 0, 0));

    timeout = (FMOD_UINT64)((timeout / 1000.0f) * output_rate + 0.5f);

    m_timer_end = time.mValue + timeout;

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::beginDefaultTransition(unsigned int target_theme)
{
    unsigned int segment_id;
    CHECK_RESULT(getStartSegment(target_theme, m_primary_state, &segment_id));

    Theme *target = ThemeRepository::repository()->getTheme(target_theme);
    Theme::TransitionStyle transition = target->getTransitionStyle();
    if(transition == Theme::SegmentEnd)
    {
        CHECK_RESULT(m_primary_player->player()->clearQueue());
        if(segment_id)
        {
            CHECK_RESULT(m_primary_player->player()->addSegment(segment_id));
        }
    }
    else if(transition == Theme::Crossfade)
    {
        PlayerEntry *new_primary = 0;
        
        if(segment_id)
        {
            new_primary = findSecondaryPlayerWithTheme(target_theme);
        }

        bool fadefromzero = false;

        if(!new_primary)
        {
            // find an empty player to be the new primary player
            new_primary = findSecondaryPlayer(true);
            if(!new_primary)
            {
                return FMOD_OK;
            }
            fadefromzero = true;
        }

        // set up the fadeout state
        m_musicsync.setFadeStart(0);
        m_musicsync.setFadeLength(target->getCrossfadeLength());

        CHECK_RESULT(switchMasterPlayer(new_primary));

        // fade out the old primary player
        m_primary_player->player()->setFadeout(true);

        if(segment_id)
        {
            // fade in the new primary player
            new_primary->player()->setSyncStyle(target->getSyncStyle());
            new_primary->player()->setFadein(true);
            new_primary->player()->start();
            if(fadefromzero)
            {
                CHECK_RESULT(new_primary->player()->getChannelGroup()->setVolume(0.0f));
            }
        }
        else
        {
            FMOD_UINT64P time;
            CHECK_RESULT(m_system->getDSPClock(&time.mHi, &time.mLo));

            time.mValue = m_musicsync.getNextSyncTime(time.mValue,
                                                      target->getSyncStyle());

            m_musicsync.setFadeStart(time.mValue);
        }

        // change the primary player
        new_primary->setState(&m_primary_state);
        m_primary_player = new_primary;
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::switchMasterPlayer(MusicEngine::PlayerEntry *new_master)
{
    if(!new_master)
    {
        return FMOD_ERR_INTERNAL;
    }

    // change the player sync connections
    m_master_player->player()->setSyncTarget(0);
    new_master->player()->setSyncTarget(&m_musicsync);

    // change the master player
    m_master_player = new_master;

    return FMOD_OK;
}


MusicEngine::PlayerEntry::PlayerEntry(SegmentPlayer *player, const MusicState *primary)
    : m_player(player), m_state(&m_secondarystate), m_secondarystate(primary),
      m_prompted_theme(0)
{
    player->setQuery(this);
}


MusicEngine::PlayerEntry *MusicEngine::findSecondaryPlayer(bool empty)
{
    for(int i = 0; i < m_numplayers; ++i)
    {
        if(&m_players[i] == m_primary_player)
        {
            continue;
        }

        if(m_players[i].isEmpty() == empty)
        {
            return &m_players[i];
        }
    }

    return 0;
}


MusicEngine::PlayerEntry *MusicEngine::findSecondaryPlayerWithTheme(unsigned int theme_id)
{
    for(int i = 0; i < m_numplayers; ++i)
    {
        PlayerEntry &entry = m_players[i];

        if(&entry == m_primary_player)
        {
            continue;
        }

        if(entry.secondarystate().getThemeStackTop() == theme_id)
        {
            return &entry;
        }
        else
        {
            unsigned int segment_id = entry.player()->getCurrentSegment();
            Segment *segment = SegmentRepository::repository()->getSegment(segment_id);

            if(segment && segment->getTheme() == theme_id)
            {
                return &entry;
            }
        }
    }

    return 0;
}


FMOD_RESULT MusicEngine::updatePosition(unsigned int segment, unsigned int position_ms)
{
    return FMOD_OK;
}


FMOD_RESULT MusicEngine::channelCreated(unsigned int segment_id, Channel* channel)
{
    if(m_callback)
    {
        const Segment* segment = SegmentRepository::repository()->getSegment(segment_id);

        FMOD_MUSIC_SEGMENT_INFO info;
        info.segment_id = segment_id;
        info.theme_id = segment->getTheme();

        CHECK_RESULT(m_callback(FMOD_MUSIC_CALLBACKTYPE_CHANNEL_CREATED,
                                &info, channel, m_callbackdata));
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::channelDestroyed(unsigned int segment_id, Channel* channel)
{
    if(m_callback)
    {
        const Segment* segment = SegmentRepository::repository()->getSegment(segment_id);

        FMOD_MUSIC_SEGMENT_INFO info;
        info.segment_id = segment_id;
        info.theme_id = segment->getTheme();

        CHECK_RESULT(m_callback(FMOD_MUSIC_CALLBACKTYPE_CHANNEL_DESTROYED,
                                &info, channel, m_callbackdata));
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::startSegment(unsigned int segment)
{
    if(m_callback)
    {
        CHECK_RESULT(m_callback(FMOD_MUSIC_CALLBACKTYPE_SEGMENT_START,
                                reinterpret_cast<void*>(segment), 0, m_callbackdata));
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::endSegment(unsigned int segment)
{
    if(m_callback)
    {
        CHECK_RESULT(m_callback(FMOD_MUSIC_CALLBACKTYPE_SEGMENT_END,
                                reinterpret_cast<void*>(segment), 0, m_callbackdata));
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::createSample(const FMOD_MUSIC_SAMPLE_INFO& info, Sound** sound)
{
    if(m_callback)
    {
        CHECK_RESULT(m_callback(FMOD_MUSIC_CALLBACKTYPE_SAMPLE_CREATE,
                                const_cast<FMOD_MUSIC_SAMPLE_INFO*>(&info), sound, m_callbackdata));
    }
    else
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__,
              "MusicEngine::createSample",
              "Error: No music callback is set\n"));
        return FMOD_ERR_MUSIC_NOCALLBACK;
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::releaseSample(const FMOD_MUSIC_SAMPLE_INFO& info, Sound* sound)
{
    if(m_callback)
    {
        CHECK_RESULT(m_callback(FMOD_MUSIC_CALLBACKTYPE_SAMPLE_RELEASE,
                                const_cast<FMOD_MUSIC_SAMPLE_INFO*>(&info), sound, m_callbackdata));
    }
    else
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__,
              "MusicEngine::releaseSample",
              "Error: No music callback is set\n"));
        return FMOD_ERR_MUSIC_NOCALLBACK;
    }

    return FMOD_OK;
}


FMOD_RESULT MusicEngine::PlayerEntry::reset()
{
    CHECK_RESULT(m_player->stop());
    m_secondarystate.clear();
    m_prompted_theme = 0;

    return FMOD_OK;
}


bool MusicEngine::PlayerEntry::isEmpty() const
{
    return (m_secondarystate.getThemeStackTop() == 0) && m_player->isEmpty();
}


FMOD_RESULT MusicEngine::PlayerEntry::getNextSegment(unsigned int current_segment,
                                                     const LinkFilter &filter,
                                                     unsigned int *next_segment)
{
    *next_segment = 0;

    if(current_segment == 0)
    {
        unsigned int theme_id;
        if(hasPromptedTheme())
        {
            theme_id = getPromptedTheme();
        }
        else
        {
            theme_id = m_state->getThemeStackTop();
        }

        if(theme_id != 0)
        {
            CHECK_RESULT(getStartSegment(theme_id, *m_state, next_segment));
        }

        return FMOD_OK;
    }

    MusicState *state = m_state;
    MusicStateSecondary temp_state(m_state);
    if(hasPromptedTheme())
    {
        // pretend the theme stack is empty
        state = &temp_state;
    }

    if(state->getThemeStackTop() == 0)
    {
        // theme stack is empty; check if this is a stop segment
        Segment *segment = SegmentRepository::repository()->getSegment(current_segment);
        if(!segment)
        {
            return FMOD_ERR_INTERNAL;
        }

        Theme *theme = ThemeRepository::repository()->getTheme(segment->getTheme());
        if(!theme)
        {
            return FMOD_ERR_INTERNAL;
        }

        bool stopsegment;
        CHECK_RESULT(theme->isStopSegment(current_segment, stopsegment));
        if(stopsegment)
        {
            if(hasPromptedTheme() && filter.allows(TransitionType().setEnd(true)))
            {
                // end the prompted theme
                setPromptedTheme(0);
                // start the next theme on the stack if there is one
                CHECK_RESULT(getNextSegment(0, filter, next_segment));

                return FMOD_OK;
            }
            else
            {
                // don't play any more segments
                return FMOD_OK;
            }
        }
    }

    unsigned int links[FMOD_MUSIC_MAX_LINKS_PER_SEGMENT];
    int count = FMOD_MUSIC_MAX_LINKS_PER_SEGMENT;
    CHECK_RESULT(LinkRepository::repository()->getLinksFromSegment(current_segment, links, count));

    for(int i = 0; i < count; ++i)
    {
        Link *link = LinkRepository::repository()->getLink(links[i]);
        if(!link)
        {
            return FMOD_ERR_INTERNAL;
        }

        if(!filter.allows(link))
        {
            continue;
        }

        bool active;
        CHECK_RESULT(link->getCondition().evaluate(*state, active));

        if(active)
        {
            // this link is active, so follow it
            *next_segment = link->getEndSegment();
            return FMOD_OK;
        }
    }

    if(hasPromptedTheme() && filter.allows(TransitionType().setEnd(true)))
    {
        // end the prompted theme
        setPromptedTheme(0);
        // start the next theme on the stack if there is one
        CHECK_RESULT(getNextSegment(0, filter, next_segment));
    }

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT MusicEngine::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

    if (m_players)
    {
        for (int i=0; i < m_numplayers; i++)
        {
            if (m_players[i].player())
            {
                CHECK_RESULT(m_players[i].player()->getMemoryUsed(tracker));
            }
        }

        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, m_numplayers * sizeof(*m_players));
    }

    CHECK_RESULT(m_primary_state.getMemoryUsed(tracker));

    return FMOD_OK;
}

#endif

}

#endif

