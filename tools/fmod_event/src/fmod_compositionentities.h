#ifndef _FMOD_COMPOSITIONENTITIES_H
#define _FMOD_COMPOSITIONENTITIES_H

#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#ifndef _FMOD_COMPOSITIONCORE_H
#include "fmod_compositioncore.h"
#endif
#ifndef _FMOD_COMPOSITIONCONDITIONS_H
#include "fmod_compositionconditions.h"
#endif
#ifndef _FMOD_FILE_H
#include "fmod_file.h"
#endif
#ifndef __FMOD_EVENT_H__
#include "fmod_event.h"
#endif
#ifndef __FMOD_SOUNDBANK_H__
#include "fmod_soundbank.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{

class BucketHash;

struct ChunkHeader
{
	unsigned int size;
	unsigned int tag;

    unsigned int getDataSize() const { return size - 8; }
    bool hasData() const { return getDataSize() > 0; }
};

class ChunkReader
{
public:
	virtual ~ChunkReader() { }

	virtual unsigned int getSupportedTag() const = 0;
	virtual FMOD_RESULT readChunk( const ChunkHeader& header, File* file,
                                   unsigned int fileversion ) = 0;
};

class CoreLink : public Link
{
public:
	CoreLink() { }

	FMOD_RESULT init( unsigned int id, unsigned int end, const Condition& condition,
                      const TransitionType &transitiontype );
	FMOD_RESULT release();

	// Link
	unsigned int getEndSegment() const { return m_end; }
	const Condition& getCondition() const { return m_condition; }
    TransitionType getTransitionType() const { return m_transitiontype; }

private:
	unsigned int m_end;
	Condition m_condition;
    TransitionType m_transitiontype;
};

class CoreParameter : public Parameter
{
public:
	CoreParameter() { }

	FMOD_RESULT init( unsigned int id, float value );
	FMOD_RESULT release();

	// Parameter
	void setValue( float value ) { m_value = value; }
	float getValue() const { return m_value; }

private:
	float m_value;
};

class CoreScene : public Scene
{
    DECLARE_MEMORYTRACKER

public:
	CoreScene() { }

	FMOD_RESULT init( unsigned int id, size_t entries, unsigned int *cuesheet );
	FMOD_RESULT release();

	// Scene
	unsigned int getThemeForCue( unsigned int id ) const;

private:
	unsigned int *m_cuesheet;
	size_t m_entries;
};

class CoreTheme : public Theme
{
    DECLARE_MEMORYTRACKER

public:
	CoreTheme() { }

	FMOD_RESULT init( unsigned int id, StartMode startmode,
                      TransitionStyle transition, SyncStyle sync,
                      unsigned int timeout, unsigned int crossfade_length,
                      size_t entries,
                      unsigned int *segments, Condition *conditions,
					  size_t stopentries, unsigned int* stopsegments );
	FMOD_RESULT release();

	// Theme
	FMOD_RESULT getStartSegments( unsigned int* segments, int& count ) const;
	FMOD_RESULT isStopSegment( unsigned int id, bool& result ) const;
	FMOD_RESULT getSegmentCondition( unsigned int id, Condition& condition ) const;

    StartMode getStartMode() const { return m_startmode; }
	TransitionStyle getTransitionStyle() const { return m_transition; }
    unsigned int getCrossfadeLength() const { return m_crossfade_length; }
	SyncStyle getSyncStyle() const { return m_sync; }
    unsigned int getTimeout() const { return m_timeout; }

private:
	StartMode m_startmode;
	TransitionStyle m_transition;
	SyncStyle m_sync;
    unsigned int m_timeout;
    unsigned int m_crossfade_length;
	unsigned int *m_segments;
	Condition *m_conditions;
	size_t m_entries;
	size_t m_stopentries;
	unsigned int *m_stopsegments;
};

class CoreTimeline : public Timeline
{
public:
	CoreTimeline() { }

	FMOD_RESULT init( unsigned int id );
	FMOD_RESULT release();
};

class CoreMusicSample
{
public:
    CoreMusicSample() : m_filename(0), m_soundbank(0), m_subsoundindex(0) { }
    virtual ~CoreMusicSample() { }

    FMOD_RESULT init(SoundBank *soundbank, unsigned int subsoundindex);
    FMOD_RESULT release();

    void setFilename(const char* filename) { m_filename = filename; }

    SoundBank *getSoundBank() const { return m_soundbank; }
    const char *getFilename() const { return m_filename; }
    unsigned int getSubsoundIndex() const { return m_subsoundindex; }

    bool        isEmpty() const { return !m_soundbank; }

private:
    const char     *m_filename; // only used for FMOD_EVENT_INIT_USER_ASSETMANAGER
	SoundBank      *m_soundbank;
	unsigned int    m_subsoundindex;
};

class CoreSampleContainerInstance : public SampleContainerInstance
{
public:
    CoreSampleContainerInstance()
        : m_parentsound(0), m_alt_filename(0), m_soundbank(0), m_sound(0),
          m_subsoundindex(0), m_sampleindex(0), m_startposition(0), m_segmentid(0),
          m_cached(false)
    { }
    virtual ~CoreSampleContainerInstance() { }

    FMOD_RESULT init(int sample_index,
                     const CoreMusicSample *sample);

    //SampleContainerInstance
    virtual void setSegmentID(unsigned int id) { m_segmentid = id; }
    bool isUsingSoundBank(SoundBank* soundbank);

protected:
    FMOD_RESULT createStream(const char *filename, Sound **sound,
                             unsigned int startposition);

    //SampleContainerInstance
    FMOD_RESULT releaseInternal(const PlaybackHelper *helper);
    FMOD_RESULT cacheSound(const PlaybackHelper *helper, unsigned int startposition);
    FMOD_RESULT updateSound(FMOD_OPENSTATE *openstate, bool *starving);
    FMOD_RESULT playSound(const PlaybackHelper *helper, Channel **channel) const;
    FMOD_RESULT getSoundMode(FMOD_MODE *mode) const;
    FMOD_RESULT getSoundLength(unsigned int *length, FMOD_TIMEUNIT units) const;
    FMOD_RESULT getFrequency(float *frequency) const;

private:
    bool isStream() const { return m_parentsound != 0; }

    Sound *m_parentsound;
    const char *m_filename;
    const char *m_alt_filename;
    SoundBank *m_soundbank;
    Sound *m_sound;
    int m_subsoundindex;
    int m_sampleindex;
    unsigned int m_startposition;
    unsigned int m_segmentid;
    bool m_cached;
};

class CoreSampleContainer : public SampleContainer
{
    DECLARE_MEMORYTRACKER

public:
    CoreSampleContainer() : m_samples(0), m_samplecount(0) { }
    virtual ~CoreSampleContainer() { }

    FMOD_RESULT init(PlayMode* playmode, unsigned int samplecount,
                     CoreMusicSample *samples);
    FMOD_RESULT release();

    SoundBank *getUnknownSoundBank(const LinkedListNode &knownBanks) const;
    int getMaxSubsoundIndex() const;
    FMOD_RESULT fillEntryList(SoundBank *soundbank, int *entries, int numEntries) const;
    FMOD_RESULT setSampleFilename(unsigned int index, const char* filename);

    //SampleContainer
    virtual bool            isEmpty() const;
    virtual int             sampleCount() const;

protected:
    virtual FMOD_RESULT     createInstance(int sample_index,
                                           SampleContainerInstance **instance) const;

private:
    CoreMusicSample    *m_samples;
    unsigned int        m_samplecount;
};

class CoreSegment : public Segment
{
    DECLARE_MEMORYTRACKER

public:
	CoreSegment();

	FMOD_RESULT init( unsigned int id, unsigned int theme, unsigned int timeline,
                      TimeSignature timesignature,
                      float bpm, float length, unsigned int stepsequence,
                      PlayMode* playmode,
                      unsigned int samplecount, CoreMusicSample *samples);
	FMOD_RESULT release();

    SoundBank *getUnknownSoundBank(const LinkedListNode &knownBanks) const;
    int getMaxSubsoundIndex() const;
    FMOD_RESULT fillEntryList(SoundBank *soundbank, int *entries, int numEntries) const;
    FMOD_RESULT setSampleFilename(unsigned int index, const char* filename);

	// Segment
	TimeSignature getTimeSignature() const { return m_timesignature; }
	float getBeatsPerMinute() const { return m_bpm; }
	float getLengthInSeconds() const { return m_length; }
	unsigned int getStepSequence() const { return m_stepsequence; }
	unsigned int getTheme() const { return m_theme; }
	unsigned int getTimeline() const { return m_timeline; }

protected:
	// Segment
    const SampleContainer *getContainer() const { return m_container; }

private:
	unsigned int m_theme;
	unsigned int m_timeline;
	TimeSignature m_timesignature;
	float m_bpm;
	float m_length;
	unsigned int m_stepsequence;
    CoreSampleContainer *m_container;
};

class CoreCueRepository : public CueRepository, public ChunkReader
{
    DECLARE_MEMORYTRACKER

public:
    enum { Tag = CHUNKTAG_CUE_CONTAINER };

    FMOD_RESULT initialize();

    // CueRepository
    bool cueExists(unsigned int id) const;
    MusicEntityListing getMusicEntityListing() const { return m_listing; }

	// ChunkReader
	unsigned int getSupportedTag() const { return Tag; }
	FMOD_RESULT readChunk( const ChunkHeader& header, File* file,
                           unsigned int fileversion );

	static CoreCueRepository* repository();
	static FMOD_RESULT        releaseRepository();

private:
	CoreCueRepository() : m_hash(0) { }

    static CoreCueRepository *s_instance;

	static bool hash_compare( const void *key, void* data );

	BucketHash *m_hash;
    MusicEntityListing m_listing;
};

class CoreParameterRepository : public ParameterRepository, public ChunkReader
{
    DECLARE_MEMORYTRACKER

public:
	enum { Tag = CHUNKTAG_PARAMETER_CONTAINER };

	FMOD_RESULT initialize();

	// ParameterRepository
	Parameter* getParameter( unsigned int id ) const;
    MusicEntityListing getMusicEntityListing() const { return m_listing; }

	// ChunkReader
	unsigned int getSupportedTag() const { return Tag; }
	FMOD_RESULT readChunk( const ChunkHeader& header, File* file,
                           unsigned int fileversion );

	static CoreParameterRepository* repository();
	static FMOD_RESULT              releaseRepository();

private:
	CoreParameterRepository() 
		: m_parameters(0), m_count(0), m_hash(0)
	{ }

	static bool hash_compare( const void *key, void* parameter );

	static CoreParameterRepository *s_instance;

	CoreParameter *m_parameters;
	size_t m_count;
	BucketHash *m_hash;
    MusicEntityListing m_listing;
};

class CoreSceneRepository : public SceneRepository, public ChunkReader
{
    DECLARE_MEMORYTRACKER

public:
	enum { Tag = CHUNKTAG_SCENE_CONTAINER };

	FMOD_RESULT initialize();

	// SceneRepository
	Scene* getScene( unsigned int id ) const;

	// ChunkReader
	unsigned int getSupportedTag() const { return Tag; }
	FMOD_RESULT readChunk( const ChunkHeader& header, File* file,
                           unsigned int fileversion );

	static CoreSceneRepository* repository();
	static FMOD_RESULT          releaseRepository();

private:
	CoreSceneRepository()
		: m_scenes(0), m_count(0), m_hash(0)
	{ }

	static bool hash_compare( const void *key, void* scene );

	static CoreSceneRepository *s_instance;

	CoreScene *m_scenes;
	size_t m_count;
	BucketHash *m_hash;
};

class CoreThemeRepository : public ThemeRepository, public ChunkReader
{
    DECLARE_MEMORYTRACKER

public:
	enum { Tag = CHUNKTAG_THEME_CONTAINER };

	FMOD_RESULT initialize();

	// ThemeRepository
	Theme* getTheme( unsigned int id ) const;

	// ChunkReader
	unsigned int getSupportedTag() const { return Tag; }
	FMOD_RESULT readChunk( const ChunkHeader& header, File* file,
                           unsigned int fileversion );

	static CoreThemeRepository* repository();
	static FMOD_RESULT          releaseRepository();

private:
	CoreThemeRepository()
		: m_themes(0), m_count(0), m_hash(0)
	{ }

	FMOD_RESULT readThmChunk( CoreTheme* theme, const ChunkHeader& header,
                              File* file, unsigned int fileversion );

	static bool hash_compare( const void *key, void* theme );

	static CoreThemeRepository *s_instance;

	CoreTheme *m_themes;
	size_t m_count;
	BucketHash *m_hash;
};

class CoreTimelineRepository : public TimelineRepository, public ChunkReader
{
    DECLARE_MEMORYTRACKER

public:
	enum { Tag = CHUNKTAG_TIMELINE_CONTAINER };

	FMOD_RESULT initialize();

	// TimelineRepository
	Timeline* getTimeline( unsigned int id ) const;

	// ChunkReader
	unsigned int getSupportedTag() const { return Tag; }
	FMOD_RESULT readChunk( const ChunkHeader& header, File* file,
		                   unsigned int fileversion );

	static CoreTimelineRepository* repository();
	static FMOD_RESULT             releaseRepository();

private:
	CoreTimelineRepository()
		: m_timelines(0), m_count(0), m_hash(0)
	{ }

	static bool hash_compare( const void *key, void* timeline );

	static CoreTimelineRepository *s_instance;

	CoreTimeline *m_timelines;
	size_t m_count;
	BucketHash *m_hash;
};

class SoundBankEntryList
{
    DECLARE_MEMORYTRACKER

public:
    SoundBankEntryList()
        : m_soundbank(0), m_entries(0), m_numentries(0), m_loaded(false)
    { }

    FMOD_RESULT init(SoundBank *soundbank, int *entries, int numentries);
    FMOD_RESULT release();

    FMOD_RESULT loadSoundData(FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE mode);
    FMOD_RESULT freeSoundData(bool waituntilready);
    FMOD_RESULT isFullyLoaded(bool* loaded);

private:
    SoundBank  *m_soundbank;
    int        *m_entries;
    int         m_numentries;
    bool        m_loaded;
};

class CoreSegmentRepository : public SegmentRepository, public ChunkReader
{
    DECLARE_MEMORYTRACKER

public:
	enum { Tag = CHUNKTAG_SEGMENT_CONTAINER };

	FMOD_RESULT initialize();
	FMOD_RESULT postLoadFixup();

	// SegmentRepository
	Segment* getSegment( unsigned int id ) const;

    FMOD_RESULT loadSoundData(FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE mode);
    FMOD_RESULT freeSoundData(bool waituntilready);
    FMOD_RESULT reset();
    FMOD_RESULT getInfo(FMOD_MUSIC_INFO* info);

	// ChunkReader
	unsigned int getSupportedTag() const { return Tag; }
	FMOD_RESULT readChunk( const ChunkHeader& header, File* file,
                           unsigned int fileversion );

	static CoreSegmentRepository* repository();
	static FMOD_RESULT            releaseRepository();

private:
	CoreSegmentRepository()
		: m_segments(0), m_count(0), m_sample_filename_memory(0),
          m_hash(0), m_soundbanks(0), m_numsoundbanks(0)
	{ }

	FMOD_RESULT readOldSampleData(const ChunkHeader& header, File* file,
                                  unsigned int fileversion,
                                  unsigned int &samplecount,
                                  CoreMusicSample *&samples);
	FMOD_RESULT readSampleContainerChunk(const ChunkHeader& header, File* file,
                                         unsigned int fileversion,
                                         PlayMode** playmode,
                                         unsigned int &samplecount,
                                         CoreMusicSample *&samples);
    FMOD_RESULT readSampleFilenamesChunk(const ChunkHeader& header, File* file,
                                         unsigned int fileversion);

    FMOD_RESULT calcSoundBankUsage();

	static bool hash_compare( const void *key, void* segment );

	static CoreSegmentRepository *s_instance;

	CoreSegment *m_segments;
	size_t m_count;
    char* m_sample_filename_memory; // only used for FMOD_EVENT_INIT_USER_ASSETMANAGER
	BucketHash *m_hash;
    SoundBankEntryList *m_soundbanks;
    unsigned int m_numsoundbanks;
};

class CoreLinkRepository : public LinkRepository, public ChunkReader
{
    DECLARE_MEMORYTRACKER

public:
	enum { Tag = CHUNKTAG_LINK_CONTAINER };

	FMOD_RESULT initialize();

	// LinkRepository
	Link* getLink( unsigned int id ) const;
	FMOD_RESULT getLinksFromSegment( unsigned int id, unsigned int* links, int& count ) const;

	// ChunkReader
	unsigned int getSupportedTag() const { return Tag; }
	FMOD_RESULT readChunk( const ChunkHeader& header, File* file,
                           unsigned int fileversion );

	static CoreLinkRepository* repository();
	static FMOD_RESULT         releaseRepository();

private:
	struct LfsBucket
	{
		unsigned int segmentid;
		size_t count;
		unsigned int *links;
	};

	CoreLinkRepository()
		: m_links(0), m_count(0), m_hash(0),
          m_lfsbuckets(0), m_lfscount(0), m_lfshash(0)
	{ }

	FMOD_RESULT readLnkChunk( CoreLink* link, const ChunkHeader& header, File* file,
                              unsigned int fileversion );
	FMOD_RESULT readLfsdChunk( LfsBucket* bucket, const ChunkHeader& header, File* file );

	static bool hash_compare( const void *key, void* link );
	static bool hash_lfscompare( const void *key, void* bucket );

	static CoreLinkRepository *s_instance;

	CoreLink *m_links;
	size_t m_count;
	BucketHash *m_hash;

	LfsBucket *m_lfsbuckets;
	size_t m_lfscount;
	BucketHash *m_lfshash;
};

class MusicSettings;

FMOD_RESULT readMusicSettingsChunk(const ChunkHeader& header, File* file, unsigned int fileversion, MusicSettings **settings);

class RuntimeCoreFactory : public CoreFactory
{
public:
    FMOD::CueRepository* getCueRepository() const { return CoreCueRepository::repository(); }
	FMOD::ParameterRepository* getParameterRepository() const { return CoreParameterRepository::repository(); }
	FMOD::SceneRepository* getSceneRepository() const { return CoreSceneRepository::repository(); }
	FMOD::ThemeRepository* getThemeRepository() const { return CoreThemeRepository::repository(); }
	FMOD::TimelineRepository* getTimelineRepository() const { return CoreTimelineRepository::repository(); }
    FMOD::SegmentRepository* getSegmentRepository() const { return CoreSegmentRepository::repository(); }
	FMOD::LinkRepository* getLinkRepository() const { return CoreLinkRepository::repository(); }
};

}

#endif

#endif // _FMOD_COMPOSITIONENTITES_H
