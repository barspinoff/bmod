#ifndef _FMOD_SOUNDDEF_H
#define _FMOD_SOUNDDEF_H

#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_H
#include "fmod.h"
#endif
#ifndef _FMOD_EVENTDATAVISITOR_H
#include "fmod_eventdatavisitor.h"
#endif

/*============================================================================*/

/*
    If you add/remove values from this enum you need to update the bits below!
*/
enum RandMethod
{
    RAND_MINMAX=0,
    RAND_DEVIATION,
    NUM_RANDMETHOD
};

/*
    If you add/remove values from this enum you need to update the bits below!
*/
enum RecalculateMode
{
    RECALCULATE_ALWAYS = 0,
    RECALCULATE_ON_PARAMETER_TRIGGER,
    RECALCULATE_ON_EVENT_START,
    NUM_RECALCULATEMODE
};

namespace FMOD
{
    class SoundDefPlaylistSettings
    {
    public:
        typedef enum
        {
            Random = 0,
            Shuffle,
            Sequential,
            ProgrammerSelected
        } PlaylistMode;

        SoundDefPlaylistSettings()
            : mMode(Random), mRandomRepeatSounds(false), mRandomRepeatSilences(false),
                mShuffleGlobal(false), mSequentialRememberPosition(false), mSequentialGlobal(false)
        { }

        void setMode( PlaylistMode mode ) { mMode = mode; }
        void setRandomRepeatSounds( bool repeat ) { mRandomRepeatSounds = repeat; }
        void setRandomRepeatSilences( bool repeat ) { mRandomRepeatSilences = repeat; }
        void setShuffleGlobal( bool global ) { mShuffleGlobal = global; }
        void setSequentialRememberPosition( bool remember ) { mSequentialRememberPosition = remember; }
        void setSequentialGlobal( bool global ) { mSequentialGlobal = global; }

        PlaylistMode mode() const { return mMode; }
        bool randomRepeatSounds() const { return mRandomRepeatSounds; }
        bool randomRepeatSilences() const { return mRandomRepeatSilences; }
        bool shuffleGlobal() const { return mShuffleGlobal; }
        bool sequentialRememberPosition() const { return mSequentialRememberPosition; }
        bool sequentialGlobal() const { return mSequentialGlobal; }

        int binary() const;

        static PlaylistMode mode( int binary ) { return static_cast<PlaylistMode>(binary >> ModeOptionBitCount); }
        static bool randomRepeatSounds( int binary ) { return ((binary & ModeOptionMask) & RandomRepeatSoundsMask) != 0; }
        static bool randomRepeatSilences( int binary ) { return ((binary & ModeOptionMask) & RandomRepeatSilencesMask) != 0; }
        static bool shuffleGlobal( int binary ) { return ((binary & ModeOptionMask) & ShuffleGlobalMask) != 0; }
        static bool sequentialRememberPosition( int binary ) { return ((binary & ModeOptionMask) & SequentialRememberPositionMask) != 0; }
        static bool sequentialGlobal( int binary ) { return sequentialRememberPosition(binary) && (((binary & ModeOptionMask) & SequentialGlobalMask) != 0); }

        SoundDefPlaylistSettings& operator=( const SoundDefPlaylistSettings& );
        bool operator==( const SoundDefPlaylistSettings& ) const;
        bool operator!=( const SoundDefPlaylistSettings& other ) const { return !(*this == other); }
    
        typedef enum
        {
            SOUND_TYPE_SEQUENTIAL = 0,
            SOUND_TYPE_RANDOM,
            SOUND_TYPE_RANDOM_NOREPEAT,
            SOUND_TYPE_SEQUENTIAL_EVENTRESTART,
            SOUND_TYPE_SHUFFLE,
            SOUND_TYPE_PROGRAMMER_SELECTED,
            SOUND_TYPE_SHUFFLE_GLOBAL,
            SOUND_TYPE_SEQUENTIAL_GLOBAL,
            NUM_SOUND_TYPES
        } OldPlaylistMode;

        OldPlaylistMode oldPlaylistMode() const;
        void setOldPlaylistMode( OldPlaylistMode mode );

    private:
        enum
        {
            ModeBitCount = 2,
            ModeOptionBitCount = 2,
            ModeOptionMask = (1 << ModeOptionBitCount) - 1,

            RandomRepeatSoundsMask = 0x01,
            RandomRepeatSilencesMask = 0x02,
            ShuffleGlobalMask = 0x01,
            SequentialRememberPositionMask = 0x01,
            SequentialGlobalMask = 0x02
        };

        PlaylistMode mMode;
        bool mRandomRepeatSounds;
        bool mRandomRepeatSilences;
        bool mShuffleGlobal;
        bool mSequentialRememberPosition;
        bool mSequentialGlobal;

    public:
        enum { BinarySize = ModeBitCount + ModeOptionBitCount };
    };
}

/*
    If you add/remove values from the above enums you need to update these bits!
*/
const unsigned int SOUNDDEFDEF_PLAYMODE_BITS              = FMOD::SoundDefPlaylistSettings::BinarySize;
const unsigned int SOUNDDEFDEF_VOLUMERANDMETHOD_BITS      = 1;
const unsigned int SOUNDDEFDEF_PITCHRANDMETHOD_BITS       = 1;
const unsigned int SOUNDDEFDEF_PITCHRECALCULATEMODE_BITS  = 2;

const unsigned int SOUNDDEFDEF_PLAYMODE_SHIFT             = SOUNDDEFDEF_VOLUMERANDMETHOD_BITS + SOUNDDEFDEF_PITCHRANDMETHOD_BITS + SOUNDDEFDEF_PITCHRECALCULATEMODE_BITS;
const unsigned int SOUNDDEFDEF_VOLUMERANDMETHOD_SHIFT     = SOUNDDEFDEF_PITCHRANDMETHOD_BITS + SOUNDDEFDEF_PITCHRECALCULATEMODE_BITS;
const unsigned int SOUNDDEFDEF_PITCHRANDMETHOD_SHIFT      = SOUNDDEFDEF_PITCHRECALCULATEMODE_BITS;
const unsigned int SOUNDDEFDEF_PITCHRECALCULATEMODE_SHIFT = 0;

const unsigned int SOUNDDEFDEF_PLAYMODE_MASK              = (unsigned int)0xffffffff >> (32 - SOUNDDEFDEF_PLAYMODE_BITS);
const unsigned int SOUNDDEFDEF_VOLUMERANDMETHOD_MASK      = (unsigned int)0xffffffff >> (32 - SOUNDDEFDEF_VOLUMERANDMETHOD_BITS);
const unsigned int SOUNDDEFDEF_PITCHRANDMETHOD_MASK       = (unsigned int)0xffffffff >> (32 - SOUNDDEFDEF_PITCHRANDMETHOD_BITS);
const unsigned int SOUNDDEFDEF_PITCHRECALCULATEMODE_MASK  = (unsigned int)0xffffffff >> (32 - SOUNDDEFDEF_PITCHRECALCULATEMODE_BITS);


/*============================================================================*/


#define ONESHOTSPAWN_INTENSITY_MAX  100.0

#ifdef __FMOD_EVENT_TOOL
    class SoundBankWaveform;
#endif

namespace FMOD
{
    class EventProjectI;
    class EventSound;
    class SoundBank;
    
    class SoundDefEntry
    {
        public :

        int m_entrytype;
        int m_weight;

        SoundDefEntry();
        FMOD_RESULT accept( EventDataVisitor* visitor );
        
    };


    class SoundDefWaveform : public SoundDefEntry
    {
        public :
        // update this when SoundDefWaveform changes
	    static const unsigned int SIZE64;

        IndexPointer<SoundBank> m_soundbank;
        unsigned int      m_subsoundindex;
        unsigned int      m_lengthms;
        /* Filename of source wave file. Only present if 
           FMOD_EVENT_INIT_USER_ASSETMANAGER or FMOD_EVENT_INIT_DETAILED_SOUNDDEF_INFO
           was specified.
        */
        char             *m_sourcefilename;

        SoundDefWaveform();
        FMOD_RESULT       init(SoundDefWaveform *that);
        FMOD_RESULT       release(EventProjectI *project);
    };

#ifdef __FMOD_EVENT_TOOL
    class SoundDefWaveformInternal : public SoundDefWaveform
    {
        public :

        char             *m_filename;
        char             *m_soundbankname;
        SoundBankWaveform *m_soundbankwaveform;

        SoundDefWaveformInternal();
        FMOD_RESULT       init(SoundDefWaveformInternal *that);
    };
#endif

    class SoundDefOscillator : public SoundDefEntry
    {
        public :

        int               m_osctype;
        float             m_frequency;

        SoundDefOscillator();
        FMOD_RESULT       init(SoundDefOscillator *that);
    };


    class SoundDefNull : public SoundDefEntry
    {
        public :

        SoundDefNull();
        FMOD_RESULT       init(SoundDefNull *that);
    };


    class SoundDefProgrammer : public SoundDefEntry
    {
        public :

        SoundDefProgrammer();
        FMOD_RESULT       init(SoundDefProgrammer *that);
    };


    class SoundDefDef
    {
        public :

        unsigned int      m_flags;
        int               m_spawn_max;
        int               m_spawntime_min;
        int               m_spawntime_max;
        float             m_volume;
        float             m_volume_random_min;
        float             m_volume_random_max;
        float             m_volume_randomization;
        float             m_pitch;
        float             m_pitch_random_min;
        float             m_pitch_random_max;
        float             m_pitch_randomization;
        float             m_position_randomization_min;
        float             m_position_randomization_max;
        unsigned short    m_triggerdelay_min;
        unsigned short    m_triggerdelay_max;
        unsigned short    m_spawncount;
        EventProjectI    *m_project;

        SoundDefDef();

        FMOD_RESULT       init(EventProjectI *project = 0);
        FMOD_RESULT       init( const SoundDefDef* );
        FMOD_RESULT       release();
        void              validateSpawntimes();
        // converts old spawn intensity to min/max values with the same mean spawn time
        void              setSpawnIntensity(float spawn_intensity); 
        unsigned int      calculateTriggerDelay();

        RandMethod        getVolumeRandMethod() const;
        RandMethod        getPitchRandMethod() const;
        RecalculateMode   getPitchRecalculateMode() const;

        void              setVolumeRandMethod(RandMethod randmethod);
        void              setPitchRandMethod(RandMethod randmethod);
        void              setPitchRecalculateMode(RecalculateMode recalculatemode);

        SoundDefPlaylistSettings::PlaylistMode playlistMode() const { return SoundDefPlaylistSettings::mode(playlistSettingsBinary()); }

        FMOD_RESULT       accept( EventDataVisitor* visitor );

        // note that the following methods only return valid results when their corresponding mode is enabled
        bool randomRepeatSounds() const { return SoundDefPlaylistSettings::randomRepeatSounds(playlistSettingsBinary()); }
        bool randomRepeatSilences() const { return SoundDefPlaylistSettings::randomRepeatSilences(playlistSettingsBinary()); }
        bool shuffleGlobal() const { return SoundDefPlaylistSettings::shuffleGlobal(playlistSettingsBinary()); }
        bool sequentialRememberPosition() const { return SoundDefPlaylistSettings::sequentialRememberPosition(playlistSettingsBinary()); }
        bool sequentialGlobal() const { return SoundDefPlaylistSettings::sequentialGlobal(playlistSettingsBinary()); }

        void copyPlaylistSettings( const SoundDefDef& other ) { setPlaylistSettingsBinary(other.playlistSettingsBinary()); }
        void setPlaylistSettings( SoundDefPlaylistSettings settings ) { setPlaylistSettingsBinary(settings.binary()); }

        int playlistSettingsBinary() const { return (m_flags >> SOUNDDEFDEF_PLAYMODE_SHIFT) & SOUNDDEFDEF_PLAYMODE_MASK; }
        void setPlaylistSettingsBinary( int binary )
        {
            m_flags &= ~(SOUNDDEFDEF_PLAYMODE_MASK << SOUNDDEFDEF_PLAYMODE_SHIFT);
            m_flags |= binary << SOUNDDEFDEF_PLAYMODE_SHIFT;
        }
    };


    class SoundDef : public LinkedListNode
    {
        public :

        SoundDefDef      *m_def;
        IndexPointer<char> m_name;
        int               m_numentries;
        int               m_entryindex;         // Keep track of last entry for global sequential playmode( - reset to -1 to restart the sequence (it pre-increments))
        int               m_lastentryindex;
        int               m_shuffleindex;
        int              *m_shuffletable;
        SoundDefWaveform *m_entry;              // Array of all entries - might be SoundDefOscillators too - check m_entrytype

        SoundDef();

        FMOD_RESULT       init();
        FMOD_RESULT       init(SoundDef *that);
        FMOD_RESULT       release(bool freethis);
        float             getVolume();
        float             getPitch();
        FMOD_VECTOR       getOffset();
        FMOD_RESULT       getEntry(EventSound *sound, int *entry);

        FMOD_RESULT       accept( EventDataVisitor* visitor );

    };
}

#endif
