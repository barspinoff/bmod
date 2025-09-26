/*
    fmod_musicsystemi.cpp - Implementation of music API classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2008-2009.
*/
#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#include "fmod_autocleanup.h"
#include "fmod_musicsystemi.h"
#include "fmod_musicengine.h"
#include "fmod_eventsystemi.h"

namespace FMOD
{


MusicPromptI::MusicPromptI()
    : m_active(false), m_engine(0)
{
}


FMOD_RESULT MusicPromptI::init(MusicEngine *engine)
{
    m_active        = false;
    m_engine        = engine;

    return FMOD_OK;
}


FMOD_RESULT F_API MusicPromptI::release()
{
    EventSystem_Memory_Free(this);

    return FMOD_OK;
}


FMOD_RESULT F_API MusicPromptI::begin()
{
    m_active = true;

    return FMOD_OK;
}


FMOD_RESULT F_API MusicPromptI::end()
{
    m_active = false;

    return FMOD_OK;
}


FMOD_RESULT F_API MusicPromptI::isActive(bool *active)
{
    if(!active)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *active = m_active;

    return FMOD_OK;
}


FMOD_RESULT MusicPromptI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
#endif
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT MusicPromptI::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

    return FMOD_OK;
}

#endif



CuePrompt::CuePrompt()
    : MusicPromptI(), m_cue_id(0), m_themestack_entry()
{
}


FMOD_RESULT CuePrompt::init(FMOD_MUSIC_CUE_ID cue_id, MusicEngine *engine)
{
    MusicPromptI::init(engine);

    m_cue_id = cue_id;
    m_themestack_entry = ThemeStackEntry();

    return FMOD_OK;
}


FMOD_RESULT F_API CuePrompt::release()
{
    return MusicPromptI::release();
}


FMOD_RESULT F_API CuePrompt::begin()
{
    if(m_active)
    {
        return FMOD_OK;
    }

    if(!m_engine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    unsigned int scene_id = m_engine->getState().getSceneStackTop();
    Scene *scene = SceneRepository::repository()->getScene(scene_id);
    if(!scene)
    {
        return FMOD_ERR_INTERNAL;
    }

    CHECK_RESULT(m_engine->beginCue(m_cue_id));

    unsigned int theme_id = scene->getThemeForCue(m_cue_id);
    if(theme_id)
    {
        CHECK_RESULT(m_engine->beginTheme(theme_id, &m_themestack_entry));
    }

    CHECK_RESULT(MusicPromptI::begin());

    return FMOD_OK;
}


FMOD_RESULT F_API CuePrompt::end()
{
    if(!m_active)
    {
        return FMOD_OK;
    }

    if(!m_engine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    CHECK_RESULT(m_engine->endTheme(m_themestack_entry));
    m_themestack_entry = ThemeStackEntry();

    CHECK_RESULT(m_engine->endCue(m_cue_id));

    CHECK_RESULT(MusicPromptI::end());

    return FMOD_OK;
}


float gainTodB(float gain)
{
    if (gain <= 0.001f)
    {
        return -60.0f;
    }
    else
    {
        return 20.0f * FMOD_LOG10(gain);
    }
}


MusicSettings::MusicSettings()
{
    m_basevolume        = 1.0f;
    m_basereverblevel   = 1.0f;
    m_reverbdrylevelmb  = 0;
    m_reverbwetlevelmb  = 0;
    m_channelgroup      = 0;

    for (int instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        FMOD_REVERB_CHANNELPROPERTIES cprop;
        getDefaultReverbChannelProperties(&cprop);

        cprop.Flags &= ~FMOD_REVERB_CHANNELFLAGS_INSTANCE0;  /* FMOD_REVERB_CHANNELFLAGS_DEFAULT has instance 0 set. */
        cprop.Flags |=  FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance;
        cprop.Direct += m_reverbdrylevelmb; // volume
        cprop.Room   += m_reverbwetlevelmb; // volume * reverb
        
        FMOD_memcpy(&m_reverbproperties[instance], &cprop, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
    }
}


MusicSettings::~MusicSettings()
{
}


FMOD_RESULT MusicSettings::setChannelGroup(ChannelGroup *channelgroup)
{
    m_channelgroup = channelgroup;

    if (m_channelgroup)
    {
        for (int instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
        {
            CHECK_RESULT(m_channelgroup->overrideReverbProperties(&m_reverbproperties[instance]));
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicSettings::applyReverbProperties(Channel *channel)
{
    for (int instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        // try to set all reverb instances even if they don't exist
        FMOD_RESULT result = channel->setReverbProperties(&m_reverbproperties[instance]);
        if (result != FMOD_ERR_REVERB_INSTANCE)
        {
            CHECK_RESULT(result);
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicSettings::setReverbProperties(const FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    int instance;
    int numinstances = 0;
    FMOD_REVERB_CHANNELPROPERTIES cprop;

    if (!prop)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        if (prop->Flags & (FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance))
        {
            numinstances++;
        }
    }

    memcpy(&cprop, prop, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
    cprop.Direct += m_reverbdrylevelmb;
    cprop.Room   += m_reverbwetlevelmb;
    cprop.ConnectionPoint = 0;

    for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        if (prop->Flags & (FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance) || (!numinstances && !instance))
        {
            FMOD_memcpy(&m_reverbproperties[instance], &cprop, sizeof(FMOD_REVERB_CHANNELPROPERTIES));
            m_reverbproperties[instance].Flags &= ~(FMOD_REVERB_CHANNELFLAGS_INSTANCE0|FMOD_REVERB_CHANNELFLAGS_INSTANCE1|FMOD_REVERB_CHANNELFLAGS_INSTANCE2|FMOD_REVERB_CHANNELFLAGS_INSTANCE3);
            m_reverbproperties[instance].Flags |=   FMOD_REVERB_CHANNELFLAGS_INSTANCE0 << instance;
        }
        else
        {
            // always set all direct levels since there can only be one direct mix
            m_reverbproperties[instance].Direct = cprop.Direct;
        }
    }

    if (m_channelgroup)
    {
        CHECK_RESULT(m_channelgroup->overrideReverbProperties(&cprop));
    }
    return FMOD_OK;
}


FMOD_RESULT MusicSettings::getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES *prop)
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

    FMOD_memcpy(prop, &m_reverbproperties[instance], sizeof(FMOD_REVERB_CHANNELPROPERTIES));
    prop->Direct -= m_reverbdrylevelmb;
    prop->Room   -= m_reverbwetlevelmb;

    return FMOD_OK;
}


FMOD_RESULT MusicSettings::setBaseVolume(float level)
{
    m_basevolume = level;
    int instance;

    for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        m_reverbproperties[instance].Direct -= m_reverbdrylevelmb;
        m_reverbproperties[instance].Room   -= m_reverbwetlevelmb;
    }
    
    m_reverbdrylevelmb = dBToReverbLevel(gainTodB(m_basevolume));
    m_reverbwetlevelmb = dBToReverbLevel(gainTodB(m_basevolume * m_basereverblevel));

    for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        m_reverbproperties[instance].Direct += m_reverbdrylevelmb;
        m_reverbproperties[instance].Room   += m_reverbwetlevelmb;

        if (m_channelgroup)
        {
            CHECK_RESULT(m_channelgroup->overrideReverbProperties(&m_reverbproperties[instance]));
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicSettings::getBaseVolume(float *level) const
{
    *level = m_basevolume;

    return FMOD_OK;
}


FMOD_RESULT MusicSettings::setBaseReverbLevel(float level)
{
    m_basereverblevel = level;
    int instance;

    for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        m_reverbproperties[instance].Room   -= m_reverbwetlevelmb;
    }

    m_reverbwetlevelmb = dBToReverbLevel(gainTodB(m_basevolume * m_basereverblevel));

    for (instance = 0; instance < FMOD_REVERB_MAXINSTANCES; instance++)
    {
        m_reverbproperties[instance].Room   += m_reverbwetlevelmb;

        if (m_channelgroup)
        {
            CHECK_RESULT(m_channelgroup->overrideReverbProperties(&m_reverbproperties[instance]));
        }
    }

    return FMOD_OK;
}


FMOD_RESULT MusicSettings::getBaseReverbLevel(float *level) const
{
    *level = m_basereverblevel;

    return FMOD_OK;
}



MusicSystemI::MusicSystemI()
    : m_musicengine(0), m_system(0), m_musicsettings(0)
{
}


FMOD_RESULT MusicSystemI::init(System *system)
{
    m_system = system;

    return FMOD_OK;
}


FMOD_RESULT MusicSystemI::initMusicEngine(ChannelGroup *channelgroup, MusicSettings *musicsettings)
{
    MusicEngine *musicengine = EventSystem_Object_Alloc(MusicEngine);
    if (!musicengine)
    {
        return FMOD_ERR_MEMORY;
    }

    AutoRelease<MusicEngine> musicengine_cleanup(musicengine);
    AutoFree musicsettings_cleanup;

    if (!musicsettings)
    {
        musicsettings = EventSystem_Object_Alloc(MusicSettings);
        if (!musicsettings)
        {
            return FMOD_ERR_MEMORY;
        }
        musicsettings_cleanup = musicsettings;
    }

    CHECK_RESULT(musicengine->init(m_system, 10, musicsettings));

    if(channelgroup && musicengine->getChannelGroup())
    {
        CHECK_RESULT(channelgroup->addGroup(musicengine->getChannelGroup()));
    }

    CHECK_RESULT(musicengine->start());

    m_musicengine = musicengine;
    m_musicsettings = musicsettings;

    musicengine_cleanup.releasePtr();
    musicsettings_cleanup.releasePtr();

    return FMOD_OK;
}


FMOD_RESULT MusicSystemI::update()
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->update());
    }

    return FMOD_OK;
}


FMOD_RESULT MusicSystemI::close()
{
    if(m_musicsettings)
    {
        EventSystem_Memory_Free(m_musicsettings);
        m_musicsettings = 0;
    }

    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->stop());
        CHECK_RESULT(m_musicengine->release());
        m_musicengine = 0;
    }

    return FMOD_OK;
}


FMOD_RESULT MusicSystemI::release()
{
    CHECK_RESULT(close());

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}


bool MusicSystemI::ready()
{
    return (m_musicengine != 0);
}


FMOD_RESULT MusicSystemI::releaseSoundBankReferences(SoundBank* soundbank)
{
    if (m_musicengine)
    {
        CHECK_RESULT(m_musicengine->releaseSoundBankReferences(soundbank));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::reset()
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->reset());
    }

    if(SegmentRepository::repository())
    {
        SegmentRepository::repository()->reset();
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::setVolume(float volume)
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->setVolume(volume));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getVolume(float *volume)
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->getVolume(volume));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::setReverbProperties(const FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicsettings->setReverbProperties(prop));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicsettings->getReverbProperties(prop));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::setPaused(bool paused)
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->setPaused(paused));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getPaused(bool *paused)
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->getPaused(paused));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::setMute(bool mute)
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->setMute(mute));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getMute(bool *mute)
{
    if(m_musicengine)
    {
        CHECK_RESULT(m_musicengine->getMute(mute));
    }

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getInfo(FMOD_MUSIC_INFO *info)
{
    if(!info)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(!m_musicengine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    CHECK_RESULT(m_musicengine->getInfo(info));
    CHECK_RESULT(SegmentRepository::repository()->getInfo(info));

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::promptCue(FMOD_MUSIC_CUE_ID id)
{
    if(!m_musicengine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    CHECK_RESULT(m_musicengine->promptCue(id));

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::prepareCue(FMOD_MUSIC_CUE_ID id, MusicPrompt **prompt)
{
    FMOD_RESULT result;

    if (!prompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *prompt = 0;

    if (!m_musicengine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    if(!CueRepository::repository()->cueExists(id))
    {
        return FMOD_ERR_MUSIC_NOTFOUND;
    }

    CuePrompt *cueprompt = EventSystem_Object_Alloc(CuePrompt);
    if(!cueprompt)
    {
        return FMOD_ERR_MEMORY;
    }

    result = cueprompt->init(id, m_musicengine);
    if (result != FMOD_OK)
    {
        cueprompt->release();
        return result;
    }

    *prompt = cueprompt;

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getParameterValue(FMOD_MUSIC_PARAM_ID id, float *parameter)
{
    if(!parameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *parameter = 0;

    if (!m_musicengine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    const Parameter *param = ParameterRepository::repository()->getParameter(id);
    if(!param)
    {
        return FMOD_ERR_MUSIC_NOTFOUND;
    }

    *parameter = param->getValue();

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::setParameterValue(FMOD_MUSIC_PARAM_ID id, float parameter)
{
    if(!m_musicengine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    Parameter *param = ParameterRepository::repository()->getParameter(id);
    if(!param)
    {
        return FMOD_ERR_MUSIC_NOTFOUND;
    }

    param->setValue(parameter);

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getCues(FMOD_MUSIC_ITERATOR *it, const char *filter)
{
    if(!it)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    it->filter = filter;

    if(!m_musicengine)
    {
        it->value = 0;
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    MusicEntityListing listing = CueRepository::repository()->getMusicEntityListing();
    it->value = listing.findFirst(filter);

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getNextCue(FMOD_MUSIC_ITERATOR *it)
{
    if(!it)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(!m_musicengine)
    {
        it->value = 0;
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    MusicEntityListing listing = CueRepository::repository()->getMusicEntityListing();
    
    if(!listing.validate(it->value))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    it->value = listing.findNext(it->value, it->filter);

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getParameters(FMOD_MUSIC_ITERATOR *it, const char *filter)
{
    if(!it)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    it->filter = filter;

    if(!m_musicengine)
    {
        it->value = 0;
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    MusicEntityListing listing = ParameterRepository::repository()->getMusicEntityListing();
    it->value = listing.findFirst(filter);

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::getNextParameter(FMOD_MUSIC_ITERATOR *it)
{
    if(!it)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(!m_musicengine)
    {
        it->value = 0;
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    MusicEntityListing listing = ParameterRepository::repository()->getMusicEntityListing();
    
    if(!listing.validate(it->value))
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    it->value = listing.findNext(it->value, it->filter);

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::loadSoundData(FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE mode)
{
    if(!m_musicengine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    CHECK_RESULT(SegmentRepository::repository()->loadSoundData(resource, mode));

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::freeSoundData(bool waituntilready)
{
    if(!m_musicengine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    CHECK_RESULT(SegmentRepository::repository()->freeSoundData(waituntilready));

    return FMOD_OK;
}


FMOD_RESULT F_API MusicSystemI::setCallback(FMOD_MUSIC_CALLBACK callback, void *userdata)
{
    if(!m_musicengine)
    {
        return FMOD_ERR_MUSIC_UNINITIALIZED;
    }

    CHECK_RESULT(m_musicengine->setCallback(callback, userdata));

    return FMOD_OK;
}


FMOD_RESULT MusicSystemI::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    GETMEMORYINFO_IMPL
#else
    return FMOD_ERR_UNIMPLEMENTED;
#endif
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT MusicSystemI::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

    if (m_musicengine)
    {
        CHECK_RESULT(m_musicengine->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif

}

#endif
