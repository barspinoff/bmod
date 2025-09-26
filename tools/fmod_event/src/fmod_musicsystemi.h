/*
    fmod_musicsystemi.h - Implementation of music API classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2008-2009.
*/
#ifndef _FMOD_MUSICSYSTEMI_H
#define _FMOD_MUSICSYSTEMI_H

#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#include "fmod_musicengine.h"
#include "fmod_reverbi.h"

#ifndef __FMOD_EVENT_HPP__
#include "fmod_event.hpp"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{


    class MusicPromptI : public MusicPrompt
    {
        DECLARE_MEMORYTRACKER

    public:
        MusicPromptI();

        FMOD_RESULT                 init            (MusicEngine *engine);

        virtual FMOD_RESULT F_API   release         ();
        virtual FMOD_RESULT F_API   begin           ();
        virtual FMOD_RESULT F_API   end             ();
        virtual FMOD_RESULT F_API   isActive        (bool *active);
        virtual FMOD_RESULT F_API   getMemoryInfo   (unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);

    protected:
        bool            m_active;
        MusicEngine    *m_engine;
    };


    class CuePrompt : public MusicPromptI
    {
    public:
        CuePrompt();

        FMOD_RESULT                 init            (FMOD_MUSIC_CUE_ID cue_id, MusicEngine *engine);

        virtual FMOD_RESULT F_API   release         ();
        virtual FMOD_RESULT F_API   begin           ();
        virtual FMOD_RESULT F_API   end             ();

    protected:
        FMOD_MUSIC_CUE_ID     m_cue_id;
        ThemeStackEntry       m_themestack_entry;
    };


    class MusicSettings
    {
    public:

        MusicSettings();
        ~MusicSettings();

        virtual FMOD_RESULT setReverbProperties     (const FMOD_REVERB_CHANNELPROPERTIES *prop);
        virtual FMOD_RESULT getReverbProperties     (FMOD_REVERB_CHANNELPROPERTIES *prop);
        virtual FMOD_RESULT setBaseVolume           (float level);
        virtual FMOD_RESULT getBaseVolume           (float *level) const;
        virtual FMOD_RESULT setBaseReverbLevel      (float level);
        virtual FMOD_RESULT getBaseReverbLevel      (float *level) const;

        virtual FMOD_RESULT setChannelGroup         (ChannelGroup *channelgroup);
        virtual FMOD_RESULT applyReverbProperties   (Channel *channel);

    protected:

        float           m_basevolume;
        float           m_basereverblevel;
        int             m_reverbdrylevelmb;
        int             m_reverbwetlevelmb;
        FMOD_REVERB_CHANNELPROPERTIES m_reverbproperties[FMOD_REVERB_MAXINSTANCES];
        ChannelGroup   *m_channelgroup;
    };


    class MusicSystemI : public MusicSystem
    {
        DECLARE_MEMORYTRACKER

    public:
        MusicSystemI();

        FMOD_RESULT               init               (System *system);
        FMOD_RESULT               initMusicEngine    (ChannelGroup *channelgroup, MusicSettings *musicsettings);

        FMOD_RESULT               update             ();
        FMOD_RESULT               close              ();
        FMOD_RESULT               release            ();

        bool                      ready              ();

        FMOD_RESULT               releaseSoundBankReferences(SoundBank* soundbank);

        // MusicSystem
        virtual FMOD_RESULT F_API reset              ();
        virtual FMOD_RESULT F_API setVolume          (float volume);
        virtual FMOD_RESULT F_API getVolume          (float *volume);
        virtual FMOD_RESULT F_API setReverbProperties(const FMOD_REVERB_CHANNELPROPERTIES *prop);
        virtual FMOD_RESULT F_API getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES *prop);
        virtual FMOD_RESULT F_API setPaused          (bool paused);
        virtual FMOD_RESULT F_API getPaused          (bool *paused);
        virtual FMOD_RESULT F_API setMute            (bool mute);
        virtual FMOD_RESULT F_API getMute            (bool *mute);
        virtual FMOD_RESULT F_API getInfo            (FMOD_MUSIC_INFO *info);
        virtual FMOD_RESULT F_API promptCue          (FMOD_MUSIC_CUE_ID id);
        virtual FMOD_RESULT F_API prepareCue         (FMOD_MUSIC_CUE_ID id, MusicPrompt **prompt);
        virtual FMOD_RESULT F_API getParameterValue  (FMOD_MUSIC_PARAM_ID id, float *parameter);
        virtual FMOD_RESULT F_API setParameterValue  (FMOD_MUSIC_PARAM_ID id, float parameter);

        virtual FMOD_RESULT F_API getCues            (FMOD_MUSIC_ITERATOR *it, const char *filter = 0);
        virtual FMOD_RESULT F_API getNextCue         (FMOD_MUSIC_ITERATOR *it);
        virtual FMOD_RESULT F_API getParameters      (FMOD_MUSIC_ITERATOR *it, const char *filter = 0);
        virtual FMOD_RESULT F_API getNextParameter   (FMOD_MUSIC_ITERATOR *it);

        virtual FMOD_RESULT F_API loadSoundData      (FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE mode);
        virtual FMOD_RESULT F_API freeSoundData      (bool waituntilready);

        virtual FMOD_RESULT F_API setCallback        (FMOD_MUSIC_CALLBACK callback, void *userdata);
        virtual FMOD_RESULT F_API getMemoryInfo      (unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);

    protected:
        MusicEngine        *m_musicengine;
        System             *m_system;
        MusicSettings      *m_musicsettings;
    };


}

#endif // _FMOD_MUSICSYSTEMI_H

#endif
