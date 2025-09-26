#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#include "fmod_compositionentities.h"

#include "fmod_autocleanup.h"
#include "fmod_buckethash.h"
#include "fmod_eventsystemi.h"
#include "fmod_soundi.h"
#include "fmod_musicsystemi.h"

namespace FMOD
{

inline FMOD_RESULT check_tag( const ChunkHeader& header, unsigned int tag )
{
	if(header.tag == tag)
	{
		return FMOD_OK;
	}

	return FMOD_ERR_INTERNAL;
}

FMOD_RESULT read_chunk_header( ChunkHeader* header, File* file, unsigned int fileversion )
{
	CHECK_RESULT(file->read(&header->size, 4, 1));
	CHECK_RESULT(file->read(&header->tag, 4, 1));
    if (fileversion < 0x00300000)
    {
        // header tag was big-endian in old versions
        header->tag = FMOD_SWAPENDIAN_DWORD(header->tag);
    }

	return FMOD_OK;
}

FMOD_RESULT read_condition_chunk( Condition* condition, const ChunkHeader& header,
                                  File* file, unsigned int fileversion )
{
	if(!header.hasData())
	{
		*condition = Condition();
		return FMOD_OK;
	}

	ChunkHeader child;
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	
	if(check_tag(child, CHUNKTAG_CONDITION_PARAMETER) == FMOD_OK)
	{
		char test;
		char negated;
		unsigned int parameterid;
		float firstarg;
		float secondarg;
		CHECK_RESULT(file->read(&test, 1, 1));
		CHECK_RESULT(file->read(&negated, 1, 1));
		CHECK_RESULT(file->read(&parameterid, 4, 1));
		CHECK_RESULT(file->read(&firstarg, 4, 1));
		CHECK_RESULT(file->read(&secondarg, 4, 1));

		ParameterCondition *ac = EventSystem_Object_Alloc(ParameterCondition);
        if(!ac)
        {
            return FMOD_ERR_MEMORY;
        }
		ac->init(parameterid);
		ac->setTest((ParameterCondition::Test)test);
		ac->setNegated(negated == 1);
		ac->setFirstArgument(firstarg);
		ac->setSecondArgument(secondarg);
		
		*condition = Condition(ac);
		ac->release();
	}
	else if(check_tag(child, CHUNKTAG_CONDITION_MUSICSTATE) == FMOD_OK)
	{
		char test;
		unsigned int targetthemeid;
		unsigned int targetcueid;
		CHECK_RESULT(file->read(&test, 1, 1));
		CHECK_RESULT(file->read(&targetthemeid, 4, 1));
		CHECK_RESULT(file->read(&targetcueid, 4, 1));

		MusicStateCondition *ac = EventSystem_Object_Alloc(MusicStateCondition);
        if(!ac)
        {
            return FMOD_ERR_MEMORY;
        }
		ac->setTest((MusicStateCondition::Test)test);
		ac->setTargetTheme(targetthemeid);
		ac->setTargetCue(targetcueid);
		
		*condition = Condition(ac);
		ac->release();
	}
	else if(check_tag(child, CHUNKTAG_CONDITION_CONSTANT) == FMOD_OK)
	{
		char value;
		CHECK_RESULT(file->read(&value, 1, 1));
		
		ConstantCondition *ac = EventSystem_Object_Alloc(ConstantCondition);
        if(!ac)
        {
            return FMOD_ERR_MEMORY;
        }
		ac->setValue(value == 1);

		*condition = Condition(ac);
		ac->release();
	}
	else
	{
		return FMOD_ERR_INTERNAL;
	}

	return FMOD_OK;
}

FMOD_RESULT read_entity_listing_chunk( FMOD_MUSIC_ENTITY** listing, size_t* n, const ChunkHeader& header, File* file, unsigned int fileversion )
{
    unsigned short count;
    CHECK_RESULT(file->read(&count, 2, 1));

    FMOD_MUSIC_ENTITY *list = (FMOD_MUSIC_ENTITY*)EventSystem_Memory_Calloc(count*sizeof(FMOD_MUSIC_ENTITY));
    if(!list)
    {
        return FMOD_ERR_MEMORY;
    }

    unsigned short blocksize;
    CHECK_RESULT(file->read(&blocksize, 2, 1));

    char *charblock  = (char*)EventSystem_Memory_Calloc(blocksize);
    if(!charblock)
    {
        return FMOD_ERR_MEMORY;
    }
    
    int i;
    for(i = 0; i < count; ++i)
    {
        CHECK_RESULT(file->read(&list[i].id, 4, 1));
    }
    
    CHECK_RESULT(file->read(charblock, 1, blocksize));

    for(i = 0; i < count; ++i)
    {
        list[i].name = charblock;
        while(*charblock++)
            ;
    }

    *listing = list;
    *n = count;  

    return FMOD_OK;
}

FMOD_RESULT CoreLink::init( unsigned int id, unsigned int end, const Condition& condition,
                            const TransitionType &transitiontype )
{
	setID(id);
	m_end = end;
	m_condition = condition;
    m_transitiontype = transitiontype;

	return FMOD_OK;
}

FMOD_RESULT CoreLink::release()
{
	m_condition = Condition();

	return FMOD_OK;
}

FMOD_RESULT CoreParameter::init( unsigned int id, float value )
{
	setID(id);
	m_value = value;

	return FMOD_OK;
}

FMOD_RESULT CoreParameter::release()
{
	return FMOD_OK;
}

FMOD_RESULT CoreScene::init( unsigned int id, size_t entries, unsigned int *cuesheet )
{
	setID(id);
	m_cuesheet = cuesheet;
	m_entries = entries;

	return FMOD_OK;
}

FMOD_RESULT CoreScene::release()
{
    if(m_cuesheet)
    {
	    EventSystem_Memory_Free(m_cuesheet);
    }

	return FMOD_OK;
}

unsigned int CoreScene::getThemeForCue( unsigned int id ) const
{
	for(size_t i=0; i<m_entries; ++i)
	{
		if(m_cuesheet[i * 2] == id)
		{
			return m_cuesheet[i * 2 + 1];
		}
	}

	return 0;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreScene::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (m_cuesheet)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_entries * sizeof(unsigned int) * 2));
    }

	return FMOD_OK;
}

#endif


FMOD_RESULT CoreTheme::init( unsigned int id, StartMode startmode,
                             TransitionStyle transition, SyncStyle sync,
                             unsigned int timeout, unsigned int crossfade_length,
                             size_t entries,
                             unsigned int* segments, Condition* conditions,
							 size_t stopentries, unsigned int* stopsegments )
{
	setID(id);
    m_startmode = startmode;
	m_transition = transition;
	m_sync = sync;
    m_timeout = timeout;
    m_crossfade_length = crossfade_length;
	m_segments = segments;
	m_conditions = conditions;
	m_entries = entries;
	m_stopentries = stopentries;
	m_stopsegments = stopsegments;

	return FMOD_OK;
}

FMOD_RESULT CoreTheme::release()
{
	for(size_t i=0; i<m_entries; ++i)
	{
		m_conditions[i] = Condition();
	}

    if(m_segments)
    {
	    EventSystem_Memory_Free(m_segments);
    }
    if(m_conditions)
    {
	    EventSystem_Memory_Free(m_conditions);
    }
    if(m_stopsegments)
    {
        EventSystem_Memory_Free(m_stopsegments);
    }

	return FMOD_OK;
}

FMOD_RESULT CoreTheme::getStartSegments( unsigned int* segments, int& count ) const
{
	if((size_t)count < m_entries)
	{
		return FMOD_ERR_INTERNAL;
	}

	FMOD_memcpy(segments, m_segments, m_entries * sizeof(*segments));
	count = static_cast<int>(m_entries);

	return FMOD_OK;
}

FMOD_RESULT CoreTheme::isStopSegment( unsigned int id, bool& result ) const
{
	size_t index;
	for(index=0; index<m_stopentries && id != m_stopsegments[index]; ++index)
		;

	result = index != m_stopentries;

	return FMOD_OK;
}

FMOD_RESULT CoreTheme::getSegmentCondition( unsigned int id, Condition& condition ) const
{
	for(size_t i=0; i<m_entries; ++i)
	{
		if(m_segments[i] == id)
		{
			condition = m_conditions[i];
			return FMOD_OK;
		}
	}

	return FMOD_ERR_INTERNAL;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreTheme::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (m_conditions)
    {
	    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_entries * sizeof(Condition)));

        for (unsigned int i=0; i < m_entries; i++)
        {
            Condition condition = (Condition &)m_conditions[i];
            AbstractCondition *abscondition = (AbstractCondition *)condition.getAbstractCondition();

            if (abscondition)
            {
                CHECK_RESULT(abscondition->getMemoryUsed(tracker));
            }
        }
    }

    if (m_segments)
    {
	    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_entries * sizeof(unsigned int)));
    }

    if (m_stopsegments)
    {
	    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_stopentries * sizeof(unsigned int)));
    }

	return FMOD_OK;
}

#endif


FMOD_RESULT CoreTimeline::init( unsigned int id )
{
	setID(id);

	return FMOD_OK;
}

FMOD_RESULT CoreTimeline::release()
{
	return FMOD_OK;
}

CoreSegment::CoreSegment()
    : m_theme(0), m_timeline(0), m_timesignature(),
      m_bpm(0), m_length(0), m_stepsequence(0), m_container(0)
{
}

FMOD_RESULT CoreSegment::init(unsigned int id, unsigned int theme, unsigned int timeline,
                              TimeSignature timesignature,
                              float bpm, float length, unsigned int stepsequence,
                              PlayMode* playmode,
                              unsigned int samplecount, CoreMusicSample *samples)
{
    CHECK_RESULT(Segment::init());

	setID(id);
	m_theme = theme;
	m_timeline = timeline;
	m_timesignature = timesignature;
	m_bpm = bpm;
	m_length = length;
	m_stepsequence = stepsequence;

    m_container = EventSystem_Object_Alloc(CoreSampleContainer);
    if(!m_container)
    {
        return FMOD_ERR_MEMORY;
    }
    CHECK_RESULT(m_container->init(playmode, samplecount, samples));

	return FMOD_OK;
}

FMOD_RESULT CoreSegment::release()
{
    if(m_container)
    {
        CHECK_RESULT(m_container->release());
    }

    CHECK_RESULT(Segment::release());

	return FMOD_OK;
}

SoundBank *CoreSegment::getUnknownSoundBank(const LinkedListNode &knownBanks) const
{
    return m_container->getUnknownSoundBank(knownBanks);
}

int CoreSegment::getMaxSubsoundIndex() const
{
    return m_container->getMaxSubsoundIndex();
}

FMOD_RESULT CoreSegment::fillEntryList(SoundBank *soundbank, int *entries,
                                       int numEntries) const
{
    CHECK_RESULT(m_container->fillEntryList(soundbank, entries, numEntries));

    return FMOD_OK;
}

FMOD_RESULT CoreSegment::setSampleFilename(unsigned int index, const char* filename)
{
    CHECK_RESULT(m_container->setSampleFilename(index, filename));

    return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreSegment::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (m_container)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*m_container));
        CHECK_RESULT(m_container->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif


FMOD_RESULT CoreSampleContainerInstance::init(int sample_index,
                                              const CoreMusicSample *sample)
{
    if(!sample || !sample->getSoundBank())
    {
        // no soundbank means create an empty instance
        m_soundbank = 0;

        return FMOD_OK;
    }

    m_subsoundindex = sample->getSubsoundIndex();
    m_sampleindex = sample_index;
    m_soundbank = sample->getSoundBank();
    m_filename = sample->getFilename();
    m_alt_filename = m_soundbank->m_fullpathname[1][m_soundbank->m_project->m_currentlanguage];
    m_startposition = 0;
    m_cached = false;

    return FMOD_OK;
}

bool CoreSampleContainerInstance::isUsingSoundBank(SoundBank* soundbank)
{
    return (m_soundbank == soundbank &&
            (m_soundbank->m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE)));
}

FMOD_RESULT CoreSampleContainerInstance::releaseInternal(const PlaybackHelper *helper)
{
    if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER)
    {
        if(m_sound)
        {
            FMOD_MUSIC_SAMPLE_INFO info;

            info.segment_id = m_segmentid;
            info.index = m_sampleindex;
            info.filename = m_filename;

            CHECK_RESULT(helper->fireSampleRelease(info, m_sound));
        }
    }
    else
    {
        if(m_soundbank &&
           (m_soundbank->m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE)))
        {
            CHECK_RESULT(m_soundbank->releaseSamples(&m_subsoundindex, 1));
        }
        if(m_parentsound)
        {
            CHECK_RESULT(m_parentsound->release());
        }
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSampleContainerInstance::cacheSound(const PlaybackHelper *helper,
                                                    unsigned int startposition)
{
    m_startposition = startposition;

    if(!m_soundbank)
    {
        // empty sample container
    }
    else if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER)
    {
        FMOD_MUSIC_SAMPLE_INFO info;

        info.segment_id = m_segmentid;
        info.index = m_sampleindex;
        info.filename = m_filename;

        m_sound = 0;
        CHECK_RESULT(helper->fireSampleCreate(info, &m_sound));

        if(!m_sound)
        {
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__,
                  "CoreSampleContainerInstance::cacheSound",
                  "Error: Segment Create callback returned null sound\n"));
            return FMOD_ERR_INVALID_HANDLE;
        }
    }
    else if(m_soundbank->m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE))
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "CoreSampleContainerInstance::cache",
              "creating a sample\n"));
        CHECK_RESULT(m_soundbank->createSamples(FMOD_EVENT_NONBLOCKING, &m_subsoundindex, 1));
    }
    else
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "CoreSampleContainerInstance::cache",
              "creating a stream\n"));
        CHECK_RESULT(createStream(m_soundbank->m_fullpathname[0][m_soundbank->m_project->m_currentlanguage], &m_parentsound, m_startposition));
    }

    m_cached = true;

    return FMOD_OK;
}

FMOD_RESULT CoreSampleContainerInstance::updateSound(FMOD_OPENSTATE *openstate, bool *starving)
{
    if(!openstate || !starving)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "CoreSampleContainerInstance::updateState",
              "invalid parameter! openstate = %p, starving = %p\n",
              openstate, starving));
        return FMOD_ERR_INTERNAL;
    }

    if(!m_soundbank)
    {
        // no soundbank means no file was specified
        *openstate = FMOD_OPENSTATE_READY;
        *starving = false;

        return FMOD_OK;
    }

    if(!m_cached)
    {
        return FMOD_OK;
    }

    if(!m_sound)
    {
        if(isStream())
        {
            // we created our own stream
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "CoreSampleContainerInstance::update",
                  "checking stream state\n"));

            FMOD_OPENSTATE state;
            FMOD_RESULT result = m_parentsound->getOpenState(&state, 0, 0, 0);

            if(result == FMOD_OK && state == FMOD_OPENSTATE_READY)
            {
                // the parent sound is ready; get the subsound
                CHECK_RESULT(m_parentsound->getSubSound(m_subsoundindex, &m_sound));
            }
            else if(state == FMOD_OPENSTATE_ERROR && result == FMOD_ERR_FILE_NOTFOUND
                    && m_alt_filename)
            {
                // file not found; try to load the alternative filename
                const char *tmp = m_alt_filename;
                m_alt_filename = 0;
                CHECK_RESULT(m_parentsound->release());
                CHECK_RESULT(createStream(tmp, &m_parentsound, m_startposition));
            }
            else if(state == FMOD_OPENSTATE_ERROR && result == FMOD_ERR_FILE_DISKEJECTED)
            {
                // disk ejected; retry the read
                const char *tmp;

                if(m_soundbank->m_fullpathname[1][m_soundbank->m_project->m_currentlanguage] && !m_alt_filename)
                {
                    // alternative filename has been tried; retry it
                    tmp = m_soundbank->m_fullpathname[1][m_soundbank->m_project->m_currentlanguage];
                }
                else
                {
                    // alternative filename hasn't been tried or doesn't exist;
                    // retry the first filename
                    tmp = m_soundbank->m_fullpathname[0][m_soundbank->m_project->m_currentlanguage];
                }
                CHECK_RESULT(m_parentsound->release());
                CHECK_RESULT(createStream(tmp, &m_parentsound, m_startposition));

                // there is no stream to starve yet, but this sample container is starving
                *starving = true;
            }
            else if(result == FMOD_ERR_INVALID_POSITION)
            {
                // initial seek pos was past the end of the file, so become an
                // empty container
                m_soundbank = 0;
                *openstate = FMOD_OPENSTATE_READY;
                *starving = false;

                return FMOD_OK;
            }
            else
            {
                CHECK_RESULT(result);
            }
        }
        else
        {
            // we told the soundbank to load a sample
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "CoreSampleContainerInstance::update",
                  "checking sample state\n"));

            Sound *banksound;

            CHECK_RESULT(m_soundbank->getSoundInstance(FMOD_SOFTWARE | FMOD_2D, &banksound));

            if(banksound)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                      "CoreSampleContainerInstance::update",
                      "got a sound instance\n"));

                CHECK_RESULT(banksound->getSubSound(m_subsoundindex, &m_sound));
                if(m_sound)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                          "CoreSampleContainerInstance::update",
                          "got a subsound\n"));

                    CHECK_RESULT(m_sound->setMode(FMOD_LOOP_OFF));
                }
            }
        }
    }

    if(m_sound)
    {
        CHECK_RESULT(m_sound->getOpenState(openstate, 0, starving, 0));

        if(!isStream() && *openstate == FMOD_OPENSTATE_PLAYING)
        {
            // samples can be played more than once, so we're ready
            *openstate = FMOD_OPENSTATE_READY;
        }
    }
    else
    {
        *openstate = FMOD_OPENSTATE_LOADING;
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSampleContainerInstance::playSound(const FMOD::PlaybackHelper *helper,
                                                   FMOD::Channel **channel) const
{
    if(!helper || !channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(!m_soundbank)
    {
        // no soundbank means no file was specified
        *channel = 0;
        return FMOD_OK;
    }

	if(!m_sound)
	{
		return FMOD_ERR_NOTREADY;
	}

    FMOD_OPENSTATE state;
    CHECK_RESULT(m_sound->getOpenState(&state, 0, 0, 0));

    bool ready = state == FMOD_OPENSTATE_READY
                 || (!isStream() && state == FMOD_OPENSTATE_PLAYING);

    if(!ready)
    {
        return FMOD_ERR_NOTREADY;
    }

    CHECK_RESULT(helper->playSound(m_sound, channel));

	return FMOD_OK;
}

FMOD_RESULT CoreSampleContainerInstance::getSoundMode(FMOD_MODE *mode) const
{
    if(!mode)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(!m_soundbank)
    {
        // no soundbank means no file was specified
        *mode = FMOD_DEFAULT;
        return FMOD_OK;
    }

    *mode = m_soundbank->m_mode & (FMOD_CREATESTREAM | FMOD_CREATESAMPLE |
                                   FMOD_CREATECOMPRESSEDSAMPLE);

	return FMOD_OK;
}

FMOD_RESULT CoreSampleContainerInstance::getSoundLength(unsigned int *length,
                                                        FMOD_TIMEUNIT units) const
{
    if(!length)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(m_sound)
    {
        CHECK_RESULT(m_sound->getLength(length, units));
    }
    else
    {
        *length = 0;
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSampleContainerInstance::getFrequency(float *frequency) const
{
    if(!frequency)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if(m_sound)
    {
        CHECK_RESULT(m_sound->getDefaults(frequency, 0, 0, 0));
    }
    else
    {
        *frequency = 0;
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSampleContainerInstance::createStream(const char *filename, Sound **sound,
                                                      unsigned int startposition)
{
    System *system;
    CHECK_RESULT(g_eventsystemi->getSystemObject(&system));

    FMOD_CREATESOUNDEXINFO info;
    FMOD_memset(&info, 0, sizeof(info));
    info.cbsize = sizeof(info);
    info.initialsubsound = m_subsoundindex;
    info.initialseekposition = startposition;
    info.initialseekpostype = FMOD_TIMEUNIT_MS;
    info.suggestedsoundtype = FMOD_SOUND_TYPE_FSB;
    info.encryptionkey = m_soundbank->m_encryptionkey;

    CHECK_RESULT(system->createStream(filename, ((g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DONTUSELOWMEM) ? 0 : FMOD_LOWMEM) | SOUND_MODE, &info, sound));

    return FMOD_OK;
}

FMOD_RESULT CoreMusicSample::init(SoundBank* soundbank, unsigned int subsoundindex)
{
    m_soundbank         = soundbank;
    m_subsoundindex     = subsoundindex;

    return FMOD_OK;
}

FMOD_RESULT CoreMusicSample::release()
{
    return FMOD_OK;
}

FMOD_RESULT CoreSampleContainer::init(PlayMode* playmode, unsigned int samplecount,
                                      CoreMusicSample *samples)
{
    CHECK_RESULT(SampleContainer::init(playmode));

    m_samplecount   = samplecount;
    m_samples       = samples;

    return FMOD_OK;
}

FMOD_RESULT CoreSampleContainer::release()
{
    if(m_samples)
    {
        for(unsigned int i = 0; i < m_samplecount; ++i)
        {
            CHECK_RESULT(m_samples[i].release());
        }

        EventSystem_Memory_Free(m_samples);
    }

    CHECK_RESULT(SampleContainer::release());

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}

SoundBank *CoreSampleContainer::getUnknownSoundBank(const LinkedListNode &knownBanks) const
{
    for(unsigned int i = 0; i < m_samplecount; ++i)
    {
        SoundBank *soundbank = m_samples[i].getSoundBank();

        for(LinkedListNode *node = knownBanks.getNext(); node != &knownBanks;
            node = node->getNext())
        {
            if(node->getData() == soundbank)
            {
                // this soundbank is already known
                soundbank = 0;
                break;
            }
        }

        if(soundbank)
        {
            // this soundbank is unknown
            return soundbank;
        }
    }

    return 0;
}

int CoreSampleContainer::getMaxSubsoundIndex() const
{
    int maxSubsoundIndex = -1;
    for(unsigned int i = 0; i < m_samplecount; ++i)
    {
        if((int)m_samples[i].getSubsoundIndex() > maxSubsoundIndex)
        {
            maxSubsoundIndex = m_samples[i].getSubsoundIndex();
        }
    }

    return maxSubsoundIndex;
}

FMOD_RESULT CoreSampleContainer::fillEntryList(SoundBank *soundbank, int *entries,
                                               int numEntries) const
{
    for(unsigned int i = 0; i < m_samplecount; ++i)
    {
        int subsoundIndex = (int)m_samples[i].getSubsoundIndex();
        if(subsoundIndex < numEntries)
        {
            entries[subsoundIndex] = 1;
        }
        else
        {
            // entry list isn't big enough
            return FMOD_ERR_INTERNAL;
        }
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSampleContainer::setSampleFilename(unsigned int index,
                                                   const char* filename)
{
    if(index >= m_samplecount)
    {
        return FMOD_ERR_INTERNAL;
    }

    m_samples[index].setFilename(filename);

    return FMOD_OK;
}

bool CoreSampleContainer::isEmpty() const
{
    for(unsigned int i = 0; i < m_samplecount; ++i)
    {
        if(!m_samples[i].isEmpty())
        {
            return false;
        }
    }

    return true;
}

int CoreSampleContainer::sampleCount() const
{
    return m_samplecount;
}

FMOD_RESULT CoreSampleContainer::createInstance(int sample_index,
                                                SampleContainerInstance **instance) const
{
    CoreSampleContainerInstance *tmp = EventSystem_Object_Alloc(CoreSampleContainerInstance);
    if(!tmp)
    {
        return FMOD_ERR_MEMORY;
    }

    if(sample_index >= 0)
    {
        CHECK_RESULT(tmp->init(sample_index, &m_samples[sample_index]));
    }
    else
    {
        CHECK_RESULT(tmp->init(sample_index, 0));
    }

    *instance = tmp;

    return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreSampleContainer::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (m_samples)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, m_samplecount * sizeof(CoreMusicSample));
    }

    return FMOD_OK;
}

#endif


bool CoreCueRepository::cueExists(unsigned int id) const
{
    // m_hash is only created when an entity listing chunk has been loaded
    return !m_hash || m_hash->find(&id);
}

FMOD_RESULT CoreCueRepository::initialize()
{
    m_listing.initialize();
    if(m_hash)
    {
        CHECK_RESULT(m_hash->release());
        m_hash = 0;
    }

	return FMOD_OK;
}

FMOD_RESULT CoreCueRepository::readChunk( const ChunkHeader& header, File* file, unsigned int fileversion )
{
	ChunkHeader child;

    unsigned int chunk_end;
    CHECK_RESULT(file->tell(&chunk_end));
    chunk_end += header.getDataSize();

    unsigned int chunk_pos;
    CHECK_RESULT(file->tell(&chunk_pos));
    while(chunk_pos < chunk_end)
    {
        CHECK_RESULT(read_chunk_header(&child, file, fileversion));
        if(child.tag == CHUNKTAG_ENTITY_LISTING)
        {
            FMOD_MUSIC_ENTITY *listing = NULL;
            size_t count = 0;
            read_entity_listing_chunk(&listing, &count, child, file, fileversion);
            m_listing = MusicEntityListing((int)count, listing);

	        m_hash = EventSystem_Object_Alloc(BucketHash);
	        if(!m_hash)
	        {
		        return FMOD_ERR_MEMORY;
	        }
	        CHECK_RESULT(m_hash->init(count, &hash_compare, BucketHash::hash_uint));

            for(unsigned int i = 0; i < count; ++i)
            {
                CHECK_RESULT(m_hash->insert(&listing[i].id, reinterpret_cast<void*>(listing[i].id)));
            }

            if(g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DONTUSENAMES)
            {
                // free the listing data now that we've initialised the hash
                m_listing.initialize();
            }
        }
        else
        {
            // Skip over chunk
            CHECK_RESULT(file->seek(child.getDataSize(), SEEK_CUR));
        }

        CHECK_RESULT(file->tell(&chunk_pos));
    }

	return FMOD_OK;
}

bool CoreCueRepository::hash_compare( const void *key, void* data )
{
    return *static_cast<const unsigned int*>(key) == reinterpret_cast<FMOD_UINT_NATIVE>(data);
}

CoreCueRepository *CoreCueRepository::s_instance = 0;

CoreCueRepository* CoreCueRepository::repository()
{
	if(!s_instance)
	{
		s_instance = EventSystem_Object_Alloc(CoreCueRepository);
	}

	return s_instance;
}

FMOD_RESULT CoreCueRepository::releaseRepository()
{
	if(s_instance)
    {
        CHECK_RESULT(s_instance->initialize());
        EventSystem_Memory_Free(s_instance);

        s_instance = 0;
    }

    return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreCueRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

//    MusicEntityListing m_listing;

    return FMOD_OK;
}

#endif

FMOD_RESULT CoreParameterRepository::initialize()
{
	for(size_t i=0; i<m_count; ++i)
	{
		m_parameters[i].release();
	}

    if(m_parameters)
    {
	    EventSystem_Memory_Free(m_parameters);
    }
    if(m_hash)
    {
        CHECK_RESULT(m_hash->release());
    }

	m_parameters = 0;
	m_hash = 0;
	m_count = 0;

    m_listing.initialize();

	return FMOD_OK;
}

Parameter* CoreParameterRepository::getParameter( unsigned int id ) const
{
	if(m_hash)
	{
		return (Parameter*)m_hash->find(&id);
	}

	return 0;
}

FMOD_RESULT CoreParameterRepository::readChunk( const ChunkHeader& header, File* file,
                                                unsigned int fileversion )
{
	ChunkHeader child;
    size_t i;

    unsigned int chunk_end;
    CHECK_RESULT(file->tell(&chunk_end));
    chunk_end += header.getDataSize();
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_PARAMETER_CONTAINER_HEADER));
	
    unsigned short count = 0;
	CHECK_RESULT(file->read(&count, 2, 1));
    m_count = count;
	
	m_hash = EventSystem_Object_Alloc(BucketHash);
	if(!m_hash)
	{
		return FMOD_ERR_MEMORY;
	}
	CHECK_RESULT(m_hash->init(m_count, &hash_compare, BucketHash::hash_uint));

	m_parameters = (CoreParameter*)EventSystem_Memory_Calloc(static_cast<unsigned int>(m_count*sizeof(CoreParameter)));
	if(!m_parameters)
	{
		return FMOD_ERR_MEMORY;
	}
	
    // initialise the whole array so we don't crash on cleanup if reading fails
	for(i=0; i<m_count; ++i)
	{
        new (&m_parameters[i]) CoreParameter;
    }

	for(i=0; i<m_count; ++i)
	{
		CHECK_RESULT(read_chunk_header(&child, file, fileversion));
		CHECK_RESULT(check_tag(child, CHUNKTAG_PARAMETER_DATA));
		
		unsigned int parameterid;
		CHECK_RESULT(file->read(&parameterid, 4, 1));
		
		CHECK_RESULT(m_parameters[i].init(parameterid, 0.0));
		CHECK_RESULT(m_hash->insert(&parameterid, &m_parameters[i]));
	}

    unsigned int chunk_pos;
    CHECK_RESULT(file->tell(&chunk_pos));
    while(chunk_pos < chunk_end)
    {
        CHECK_RESULT(read_chunk_header(&child, file, fileversion));
        if(child.tag == CHUNKTAG_ENTITY_LISTING && !(g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DONTUSENAMES))
        {
            FMOD_MUSIC_ENTITY *listing = NULL; 
            size_t count = 0;
            read_entity_listing_chunk(&listing, &count, child, file, fileversion);
            m_listing = MusicEntityListing((int)count, listing);
        }
        else
        {
            // Skip over chunk
            CHECK_RESULT(file->seek(child.getDataSize(), SEEK_CUR));
        }

        CHECK_RESULT(file->tell(&chunk_pos));
    }
	
	return FMOD_OK;
}

CoreParameterRepository *CoreParameterRepository::s_instance = 0;

CoreParameterRepository* CoreParameterRepository::repository()
{
	if(!s_instance)
	{
		s_instance = EventSystem_Object_Alloc(CoreParameterRepository);
	}

	return s_instance;
}

FMOD_RESULT CoreParameterRepository::releaseRepository()
{
	if(s_instance)
    {
        CHECK_RESULT(s_instance->initialize());
        EventSystem_Memory_Free(s_instance);

        s_instance = 0;
    }

    return FMOD_OK;
}

bool CoreParameterRepository::hash_compare( const void *key, void* parameter )
{
	return ((CoreParameter*)parameter)->getID() == *static_cast<const unsigned int *>(key);
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreParameterRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

    if (m_parameters)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_count * sizeof(CoreParameter)));
    }

    if (m_hash)
    {
	    CHECK_RESULT(m_hash->getMemoryUsed(tracker));
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*m_hash));
    }

//  MusicEntityListing m_listing;

    return FMOD_OK;
}

#endif

FMOD_RESULT CoreSceneRepository::initialize()
{
	for(size_t i=0; i<m_count; ++i)
	{
		m_scenes[i].release();
	}

    if(m_scenes)
    {
	    EventSystem_Memory_Free(m_scenes);
    }
    if(m_hash)
    {
        CHECK_RESULT(m_hash->release());
    }

	m_scenes = 0;
	m_hash = 0;
	m_count = 0;

	return FMOD_OK;
}

Scene* CoreSceneRepository::getScene( unsigned int id ) const
{
	if(m_hash)
	{
		return (Scene*)m_hash->find(&id);
	}

	return 0;
}

FMOD_RESULT CoreSceneRepository::readChunk( const ChunkHeader& header, File* file,
                                            unsigned int fileversion )
{
	ChunkHeader child;
    size_t i;
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_SCENE_CONTAINER_HEADER));
	
    unsigned short count = 0;
	CHECK_RESULT(file->read(&count, 2, 1));
    m_count = count;
	
	m_hash = EventSystem_Object_Alloc(BucketHash);
	if(!m_hash)
	{
		return FMOD_ERR_MEMORY;
	}
	CHECK_RESULT(m_hash->init(m_count, &hash_compare, BucketHash::hash_uint));

	m_scenes = (CoreScene*)EventSystem_Memory_Calloc(static_cast<unsigned int>(m_count*sizeof(CoreScene)));
	if(!m_scenes)
	{
		return FMOD_ERR_MEMORY;
	}
	
    // initialise the whole array so we don't crash on cleanup if reading fails
	for(i=0; i<m_count; ++i)
	{
        new (&m_scenes[i]) CoreScene;
    }

	for(i=0; i<m_count; ++i)
	{
		CHECK_RESULT(read_chunk_header(&child, file, fileversion));
		CHECK_RESULT(check_tag(child, CHUNKTAG_SCENE_DATA));
		
		unsigned int sceneid;
		unsigned short entries;
		CHECK_RESULT(file->read(&sceneid, 4, 1));
		CHECK_RESULT(file->read(&entries, 2, 1));
		
		unsigned int *cuesheet = (unsigned int*)EventSystem_Memory_Calloc(entries*sizeof(unsigned int)*2);
        if(!cuesheet)
        {
            return FMOD_ERR_MEMORY;
        }
		CHECK_RESULT(file->read(cuesheet, 4, entries*2));
		
		CHECK_RESULT(m_scenes[i].init(sceneid, entries, cuesheet));
		CHECK_RESULT(m_hash->insert(&sceneid, &m_scenes[i]));
	}
	
	return FMOD_OK;
}

CoreSceneRepository *CoreSceneRepository::s_instance = 0;

CoreSceneRepository* CoreSceneRepository::repository()
{
	if(!s_instance)
	{
		s_instance = EventSystem_Object_Alloc(CoreSceneRepository);
	}

	return s_instance;
}

FMOD_RESULT CoreSceneRepository::releaseRepository()
{
	if(s_instance)
    {
        CHECK_RESULT(s_instance->initialize());
        EventSystem_Memory_Free(s_instance);

        s_instance = 0;
    }

    return FMOD_OK;
}

bool CoreSceneRepository::hash_compare( const void *key, void* scene )
{
	return ((CoreScene*)scene)->getID() == *static_cast<const unsigned int *>(key);
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreSceneRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

	if (m_scenes)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_count * sizeof(CoreScene)));

        for (unsigned int i=0; i < m_count; i++)
        {
            CHECK_RESULT(m_scenes[i].getMemoryUsed(tracker));
        }
    }

    if (m_hash)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*m_hash));
        CHECK_RESULT(m_hash->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif

FMOD_RESULT CoreThemeRepository::initialize()
{
	for(size_t i=0; i<m_count; ++i)
	{
		m_themes[i].release();
	}

    if(m_themes)
    {
	    EventSystem_Memory_Free(m_themes);
    }
    if(m_hash)
    {
        CHECK_RESULT(m_hash->release());
    }

	m_themes = 0;
	m_hash = 0;
	m_count = 0;

	return FMOD_OK;
}

Theme* CoreThemeRepository::getTheme( unsigned int id ) const
{
	if(m_hash)
	{
		return (Theme*)m_hash->find(&id);
	}

	return 0;
}

FMOD_RESULT CoreThemeRepository::readChunk( const ChunkHeader& header, File* file,
                                            unsigned int fileversion )
{
	ChunkHeader child;
    size_t i;
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_THEME_CONTAINER_HEADER));
	
    unsigned short count = 0;
	CHECK_RESULT(file->read(&count, 2, 1));
    m_count = count;
	
	m_hash = EventSystem_Object_Alloc(BucketHash);
	if(!m_hash)
	{
		return FMOD_ERR_MEMORY;
	}
	CHECK_RESULT(m_hash->init(m_count, &hash_compare, BucketHash::hash_uint));

	m_themes = (CoreTheme*)EventSystem_Memory_Calloc(static_cast<unsigned int>(m_count*sizeof(CoreTheme)));
	if(!m_themes)
	{
		return FMOD_ERR_MEMORY;
	}
	
    // initialise the whole array so we don't crash on cleanup if reading fails
	for(i=0; i<m_count; ++i)
	{
        new (&m_themes[i]) CoreTheme;
    }

	for(i=0; i<m_count; ++i)
	{
		CHECK_RESULT(read_chunk_header(&child, file, fileversion));
		CHECK_RESULT(check_tag(child, CHUNKTAG_THEME));
		CHECK_RESULT(readThmChunk(m_themes+i, child, file, fileversion));
	}
	
	return FMOD_OK;
}

CoreThemeRepository *CoreThemeRepository::s_instance = 0;

CoreThemeRepository* CoreThemeRepository::repository()
{
	if(!s_instance)
	{
		s_instance = EventSystem_Object_Alloc(CoreThemeRepository);
	}

	return s_instance;
}

FMOD_RESULT CoreThemeRepository::releaseRepository()
{
	if(s_instance)
    {
        CHECK_RESULT(s_instance->initialize());
        EventSystem_Memory_Free(s_instance);

        s_instance = 0;
    }

    return FMOD_OK;
}

FMOD_RESULT CoreThemeRepository::readThmChunk( CoreTheme* theme, const ChunkHeader& header,
                                               File* file, unsigned int fileversion )
{
	ChunkHeader child;
    size_t i;
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_THEME_DATA));
	
	unsigned int themeid;
	char startmode;
	char transitionstyle;
	char syncstyle;
	unsigned int timeout;
	unsigned int crossfadelength = 2000;
	CHECK_RESULT(file->read(&themeid, 4, 1));
	CHECK_RESULT(file->read(&startmode, 1, 1));
	CHECK_RESULT(file->read(&transitionstyle, 1, 1));
	CHECK_RESULT(file->read(&syncstyle, 1, 1));
    CHECK_RESULT(file->read(&timeout, 4, 1));
	if(fileversion >= 0x00350000)
	{
		CHECK_RESULT(file->read(&crossfadelength, 4, 1));
	}

	unsigned short stopentries;
	CHECK_RESULT(file->read(&stopentries, 2, 1));

	unsigned int *stopsegments = (unsigned int*)EventSystem_Memory_Calloc(stopentries*sizeof(unsigned int));
	if(!stopsegments)
	{
		return FMOD_ERR_MEMORY;
	}
	CHECK_RESULT(file->read(stopsegments, 4, stopentries));

	unsigned short entries;
	CHECK_RESULT(file->read(&entries, 2, 1));
	
	unsigned int *segments = (unsigned int*)EventSystem_Memory_Calloc(entries*sizeof(unsigned int));
	if(!segments)
	{
		return FMOD_ERR_MEMORY;
	}
	CHECK_RESULT(file->read(segments, 4, entries));
	
	Condition *conditions = (Condition*)EventSystem_Memory_Calloc(entries*sizeof(Condition));
	if(!conditions)
	{
		return FMOD_ERR_MEMORY;
	}
	
    // initialise the whole array so we don't crash on cleanup if reading fails
	for(i=0; i<entries; ++i)
	{
        new (&conditions[i]) Condition;
    }

	for(i=0; i<entries; ++i)
	{
		CHECK_RESULT(read_chunk_header(&child, file, fileversion));
		CHECK_RESULT(check_tag(child, CHUNKTAG_CONDITION_CONTAINER));
		
		CHECK_RESULT(read_condition_chunk(conditions+i, child, file, fileversion));
	}

    CHECK_RESULT(theme->init(themeid,
                             (Theme::StartMode)startmode,
                             (Theme::TransitionStyle)transitionstyle,
                             (Theme::SyncStyle)syncstyle,
                             timeout, crossfadelength, entries,
                             segments, conditions,
							 stopentries, stopsegments));
	CHECK_RESULT(m_hash->insert(&themeid, theme));
	
	return FMOD_OK;
}

bool CoreThemeRepository::hash_compare( const void *key, void* theme )
{
	return ((CoreTheme*)theme)->getID() == *static_cast<const unsigned int *>(key);
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreThemeRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

	if (m_themes)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_count * sizeof(CoreTheme)));

        for (unsigned int i=0; i < m_count; i++)
        {
            CHECK_RESULT(m_themes[i].getMemoryUsed(tracker));
        }
    }

    if (m_hash)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*m_hash));
        CHECK_RESULT(m_hash->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif

FMOD_RESULT CoreTimelineRepository::initialize()
{
	for(size_t i=0; i<m_count; ++i)
	{
		m_timelines[i].release();
	}

    if(m_timelines)
    {
	    EventSystem_Memory_Free(m_timelines);
    }

    if(m_hash)
    {
        CHECK_RESULT(m_hash->release());
    }

	m_timelines = 0;
	m_hash = 0;
	m_count = 0;

	return FMOD_OK;
}

Timeline* CoreTimelineRepository::getTimeline( unsigned int id ) const
{
	if(m_hash)
	{
		return (Timeline*)m_hash->find(&id);
	}

	return 0;
}

FMOD_RESULT CoreTimelineRepository::readChunk( const ChunkHeader& header, File* file, unsigned int fileversion )
{
	ChunkHeader child;
    size_t i;
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_TIMELINE_CONTAINER_HEADER));
	
    unsigned short count = 0;
	CHECK_RESULT(file->read(&count, 2, 1));
    m_count = count;
	
	m_hash = EventSystem_Object_Alloc(BucketHash);
	if(!m_hash)
	{
		return FMOD_ERR_MEMORY;
	}
	CHECK_RESULT(m_hash->init(m_count, &hash_compare, BucketHash::hash_uint));

	m_timelines = (CoreTimeline*)EventSystem_Memory_Calloc(static_cast<unsigned int>(m_count*sizeof(CoreTimeline)));
	if(!m_timelines)
	{
		return FMOD_ERR_MEMORY;
	}
	
    // initialise the whole array so we don't crash on cleanup if reading fails
	for(i=0; i<m_count; ++i)
	{
        new (&m_timelines[i]) CoreTimeline;
    }

	for(i=0; i<m_count; ++i)
	{
		CHECK_RESULT(read_chunk_header(&child, file, fileversion));
		CHECK_RESULT(check_tag(child, CHUNKTAG_TIMELINE_DATA));
		
		unsigned int timelineid;
		CHECK_RESULT(file->read(&timelineid, 4, 1));
		
		CHECK_RESULT(m_timelines[i].init(timelineid));
		CHECK_RESULT(m_hash->insert(&timelineid, &m_timelines[i]));
	}
	
	return FMOD_OK;
}

CoreTimelineRepository *CoreTimelineRepository::s_instance = 0;

CoreTimelineRepository* CoreTimelineRepository::repository()
{
	if(!s_instance)
	{
		s_instance = EventSystem_Object_Alloc(CoreTimelineRepository);
	}

	return s_instance;
}

FMOD_RESULT CoreTimelineRepository::releaseRepository()
{
	if(s_instance)
    {
        CHECK_RESULT(s_instance->initialize());
        EventSystem_Memory_Free(s_instance);

        s_instance = 0;
    }

    return FMOD_OK;
}

bool CoreTimelineRepository::hash_compare( const void *key, void* timeline )
{
	return ((CoreTimeline*)timeline)->getID() == *static_cast<const unsigned int *>(key);
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreTimelineRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

//	CoreTimeline *m_timelines;
//	size_t m_count;
//	BucketHash *m_hash;

    return FMOD_OK;
}

#endif

FMOD_RESULT SoundBankEntryList::init(SoundBank *soundbank, int *entries, int numentries)
{
    m_soundbank = soundbank;
    m_numentries = numentries;
    m_entries = (int *)EventSystem_Memory_Alloc(sizeof(*m_entries) * numentries);
    if(!m_entries)
    {
        return FMOD_ERR_MEMORY;
    }
    m_loaded = false;
    
    for(int i = 0; i < numentries; ++i)
    {
        m_entries[i] = entries[i];
    }

    return FMOD_OK;
}

FMOD_RESULT SoundBankEntryList::release()
{
    CHECK_RESULT(freeSoundData(true));

    if(m_entries)
    {
        EventSystem_Memory_Free(m_entries);
    }

    return FMOD_OK;
}

FMOD_RESULT SoundBankEntryList::loadSoundData(FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE mode)
{
    if(m_loaded)
    {
        return FMOD_OK;
    }

    if(m_soundbank && m_entries)
    {
        if(resource == FMOD_EVENT_RESOURCE_SAMPLES &&
           m_soundbank->m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE))
        {
            CHECK_RESULT(m_soundbank->createSamples(mode, m_entries, m_numentries));
        }

        m_loaded = true;

        return FMOD_OK;
    }
    else
    {
        return FMOD_ERR_INTERNAL;
    }
}

FMOD_RESULT SoundBankEntryList::freeSoundData(bool waituntilready)
{
    if(!m_loaded)
    {
        return FMOD_OK;
    }

    if(m_soundbank && m_entries)
    {
        if(m_soundbank->m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE))
        {
            CHECK_RESULT(m_soundbank->releaseSamples(m_entries, m_numentries));
        }

        m_loaded = false;

        return FMOD_OK;
    }
    else
    {
        return FMOD_ERR_INTERNAL;
    }
}

FMOD_RESULT SoundBankEntryList::isFullyLoaded(bool* loaded)
{
    if(!loaded)
    {
        return FMOD_ERR_INTERNAL;
    }

    if(!m_loaded)
    {
        *loaded = false;
        return FMOD_OK;
    }

    if(m_soundbank && m_entries)
    {
        *loaded = true;

        if(m_soundbank->m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE))
        {
            Sound* sound = m_soundbank->m_sound;

            if(!sound)
            {
                *loaded = false;
                return FMOD_OK;
            }

            for(int i = 0; i < m_numentries; ++i)
            {
                FMOD_OPENSTATE state = FMOD_OPENSTATE_LOADING;

                Sound* subsound;
                CHECK_RESULT(sound->getSubSound(m_entries[i], &subsound));

                if(subsound)
                {
                    FMOD_RESULT result = subsound->getOpenState(&state, 0, 0, 0);

                    if(result != FMOD_OK)
                    {
                        *loaded = false;
                        return FMOD_OK;
                    }
                }

                if(state != FMOD_OPENSTATE_READY && state != FMOD_OPENSTATE_PLAYING)
                {
                    *loaded = false;
                    return FMOD_OK;
                }
            }
        }

        return FMOD_OK;
    }
    else
    {
        return FMOD_ERR_INTERNAL;
    }
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT SoundBankEntryList::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (m_entries)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, m_numentries * sizeof(*m_entries));
    }

    return FMOD_OK;
}

#endif


FMOD_RESULT CoreSegmentRepository::initialize()
{
    size_t i;
	for(i = 0; i < m_count; ++i)
	{
		m_segments[i].release();
	}

    if(m_segments)
    {
	    EventSystem_Memory_Free(m_segments);
    }
    if(m_sample_filename_memory)
    {
        EventSystem_Memory_Free(m_sample_filename_memory);
    }
    if(m_hash)
    {
        CHECK_RESULT(m_hash->release());
    }

	for(i = 0; i < m_numsoundbanks; ++i)
	{
		m_soundbanks[i].release();
	}
    if(m_soundbanks)
    {
	    EventSystem_Memory_Free(m_soundbanks);
    }

    m_numsoundbanks = 0;
    m_soundbanks = 0;
	m_segments = 0;
	m_hash = 0;
	m_count = 0;

	return FMOD_OK;
}

Segment* CoreSegmentRepository::getSegment( unsigned int id ) const
{
	if(m_hash)
	{
		return (CoreSegment*)m_hash->find(&id);
	}

	return 0;
}

FMOD_RESULT CoreSegmentRepository::loadSoundData(FMOD_EVENT_RESOURCE resource,
                                                 FMOD_EVENT_MODE mode)
{
    for(unsigned int i = 0; i < m_numsoundbanks; ++i)
    {
        CHECK_RESULT(m_soundbanks[i].loadSoundData(resource, mode));
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::freeSoundData(bool waituntilready)
{
    for(unsigned int i = 0; i < m_numsoundbanks; ++i)
    {
        CHECK_RESULT(m_soundbanks[i].freeSoundData(waituntilready));
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::reset()
{
    for (unsigned int i = 0; i < m_count; i++)
    {
        CHECK_RESULT(m_segments[i].reset());
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::getInfo(FMOD_MUSIC_INFO* info)
{
    if(!info)
    {
        return FMOD_ERR_INTERNAL;
    }

    info->all_samples_loaded = true;

    for(unsigned int i = 0; i < m_numsoundbanks; ++i)
    {
        bool loaded;
        CHECK_RESULT(m_soundbanks[i].isFullyLoaded(&loaded));

        if(!loaded)
        {
            info->all_samples_loaded = false;
            return FMOD_OK;
        }
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::postLoadFixup()
{
    // now that all segments have been loaded, determine soundbank usage
    CHECK_RESULT(calcSoundBankUsage());

    return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::readChunk( const ChunkHeader& header, File* file,
                                              unsigned int fileversion )
{
    unsigned int chunk_end;
    CHECK_RESULT(file->tell(&chunk_end));
    chunk_end += header.getDataSize();

	ChunkHeader child;
    size_t i;
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_SEGMENT_CONTAINER_HEADER));
	
    unsigned short count = 0;
	CHECK_RESULT(file->read(&count, 2, 1));
    m_count = count;

	m_hash = EventSystem_Object_Alloc(BucketHash);
	if(!m_hash)
	{
		return FMOD_ERR_MEMORY;
	}
	CHECK_RESULT(m_hash->init(m_count, &hash_compare, BucketHash::hash_uint));

	m_segments = (CoreSegment*)EventSystem_Memory_Alloc(static_cast<unsigned int>(m_count*sizeof(CoreSegment)));
	if(!m_segments)
	{
		return FMOD_ERR_MEMORY;
	}

    // initialise the whole array so we don't crash on cleanup if reading fails
	for(i=0; i<m_count; ++i)
	{
        new (&m_segments[i]) CoreSegment;
    }

	for(i=0; i<m_count; ++i)
	{
		CHECK_RESULT(read_chunk_header(&child, file, fileversion));
		CHECK_RESULT(check_tag(child, CHUNKTAG_SEGMENT_DATA));
		
		unsigned int theme;
		unsigned int timeline = 0;
		unsigned int segmentid;
		unsigned char upper, lower;
		float beatsperminute;
		float length;
		unsigned int stepsequence;
        PlayMode* playmode = PlayModeSequential::instance();
        unsigned int samplecount;
        CoreMusicSample *samples = NULL;

		CHECK_RESULT(file->read(&segmentid, 4, 1));
		CHECK_RESULT(file->read(&theme, 4, 1));
		if(fileversion >= 0x00350000)
		{
			CHECK_RESULT(file->read(&timeline, 4, 1));
		}
        if(fileversion < 0x00330000)
        {
            CHECK_RESULT(readOldSampleData(header, file, fileversion,
                                           samplecount, samples));
        }
		CHECK_RESULT(file->read(&upper, 1, 1));
		CHECK_RESULT(file->read(&lower, 1, 1));
		CHECK_RESULT(file->read(&beatsperminute, 4, 1));
		CHECK_RESULT(file->read(&length, 4, 1));
		CHECK_RESULT(file->read(&stepsequence, 4, 1));

        if(fileversion >= 0x00330000)
        {
            CHECK_RESULT(readSampleContainerChunk(header, file, fileversion,
                                                  &playmode, samplecount, samples));
        }

		CHECK_RESULT(m_segments[i].init(segmentid, theme, timeline,
                                        Segment::TimeSignature(upper, lower),
                                        beatsperminute, length, stepsequence,
                                        playmode, samplecount, samples));
        CHECK_RESULT(m_hash->insert(&segmentid, &m_segments[i]));
	}

    // read any more chunks in the segment container chunk
    {
        unsigned int pos;
        CHECK_RESULT(file->tell(&pos));

        while(pos < chunk_end)
        {
		    CHECK_RESULT(read_chunk_header(&child, file, fileversion));

            if(child.hasData())
            {
                switch(child.tag)
                {
                case CHUNKTAG_SAMPLE_FILENAMES:
                    CHECK_RESULT(readSampleFilenamesChunk(child, file, fileversion));
                    break;
	            default:
		            // Skip over unsupported chunk
			        CHECK_RESULT(file->seek(child.getDataSize(), SEEK_CUR));
		            break;
                }
            }

            CHECK_RESULT(file->tell(&pos));
        }
    }

	return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::readOldSampleData(const ChunkHeader& header,
                                                     File* file,
                                                     unsigned int fileversion,
                                                     unsigned int &samplecount,
                                                     CoreMusicSample *&samples)
{
    if(fileversion >= 0x00330000)
    {
        return FMOD_ERR_INTERNAL;
    }

    samplecount = 1;
    samples = (CoreMusicSample *)EventSystem_Memory_Alloc(sizeof(CoreMusicSample));
    if(!samples)
    {
        return FMOD_ERR_MEMORY;
    }

    char soundbank_name[1024];
    unsigned int soundbank_name_length;
    unsigned int subsoundindex;

    new (&samples[0]) CoreMusicSample;

    CHECK_RESULT(file->read(&soundbank_name_length, 4, 1));
    if(soundbank_name_length > 1024)
    {
        return FMOD_ERR_MEMORY;
    }
    CHECK_RESULT(file->read(soundbank_name, 1, soundbank_name_length));
    CHECK_RESULT(file->read(&subsoundindex, 4, 1));

    SoundBank *soundbank = 0;
    if(soundbank_name_length)
    {
        if (!g_eventsystemi->m_musicproject)
        {
            return FMOD_ERR_INTERNAL;
        }

        CHECK_RESULT(g_eventsystemi->m_musicproject->getSoundbank(soundbank_name, &soundbank));
    }

    CHECK_RESULT(samples[0].init(soundbank, subsoundindex));

    return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::readSampleContainerChunk(
                                            const ChunkHeader& header,
                                            File* file,
                                            unsigned int fileversion,
                                            PlayMode** playmode,
                                            unsigned int &samplecount,
                                            CoreMusicSample *&samples)
{
	ChunkHeader child;
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
    CHECK_RESULT(check_tag(child, CHUNKTAG_SAMPLE_CONTAINER));
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
    CHECK_RESULT(check_tag(child, CHUNKTAG_SAMPLE_CONTAINER_HEADER));

    unsigned char tmp_playmode;
    CHECK_RESULT(file->read(&tmp_playmode, 1, 1));
    CHECK_RESULT(file->read(&samplecount, 4, 1));

    if(PlayMode::create(tmp_playmode, samplecount, playmode) != FMOD_OK)
    {
        return FMOD_ERR_FILE_BAD;
    }

    if(samplecount == 0)
    {
        samples = 0;
        return FMOD_OK;
    }

    samples = (CoreMusicSample *)EventSystem_Memory_Alloc(
                                        sizeof(CoreMusicSample) * samplecount);
    if(!samples)
    {
        return FMOD_ERR_MEMORY;
    }

    char soundbank_name[1024];
    unsigned int soundbank_name_length;
    unsigned int subsoundindex;
    unsigned int i;

    for(i = 0; i < samplecount; ++i)
    {
        new (&samples[i]) CoreMusicSample;
    }

    for(i = 0; i < samplecount; ++i)
    {
	    CHECK_RESULT(read_chunk_header(&child, file, fileversion));
        CHECK_RESULT(check_tag(child, CHUNKTAG_SAMPLE));

	    CHECK_RESULT(file->read(&soundbank_name_length, 4, 1));
        if(soundbank_name_length > 1024)
        {
            return FMOD_ERR_MEMORY;
        }
	    CHECK_RESULT(file->read(soundbank_name, 1, soundbank_name_length));
	    CHECK_RESULT(file->read(&subsoundindex, 4, 1));

	    SoundBank *soundbank = 0;
	    if(soundbank_name_length)
	    {
            if (!g_eventsystemi->m_musicproject)
            {
                return FMOD_ERR_INTERNAL;
            }

		    CHECK_RESULT(g_eventsystemi->m_musicproject->getSoundbank(soundbank_name, &soundbank));
	    }

        CHECK_RESULT(samples[i].init(soundbank, subsoundindex));
    }

    return FMOD_OK;
}

static FMOD_RESULT readStringDataChunk( File* file, unsigned int fileversion,
                                        char** out_buffer, int* out_buffersize,
                                        int* out_stringcount, char*** out_strings = 0 )
{
    ChunkHeader header;
	CHECK_RESULT(read_chunk_header(&header, file, fileversion));
	CHECK_RESULT(check_tag(header, CHUNKTAG_STRINGDATA));

    unsigned int stringcount;
    CHECK_RESULT(file->read(&stringcount, 4, 1));

    int* offsets = 0;

    // only read offsets if needed
    if(out_strings)
    {
        offsets = (int*)FMOD_alloca(sizeof(*offsets) * stringcount);
        if(!offsets)
        {
            return FMOD_ERR_MEMORY;
        }

        for(unsigned int i = 0; i < stringcount; ++i)
        {
            CHECK_RESULT(file->read(&offsets[i], 4, 1));
        }
    }
    else
    {
        CHECK_RESULT(file->seek(stringcount * 4, SEEK_CUR));
    }

    unsigned int buffersize;
    CHECK_RESULT(file->read(&buffersize, 4, 1));

    char* buffer = (char*)FMOD_Memory_Alloc(buffersize);
    if(!buffer)
    {
        return FMOD_ERR_MEMORY;
    }
    AutoFree buffer_cleanup(buffer);

    CHECK_RESULT(file->read(buffer, 1, buffersize));

    if(offsets)
    {
        char** strings = (char**)FMOD_Memory_Alloc(sizeof(*strings) * stringcount);
        if(!strings)
        {
            return FMOD_ERR_MEMORY;
        }
        AutoFree strings_cleanup(strings);

        for(unsigned int i = 0; i < stringcount; ++i)
        {
            strings[i] = &buffer[offsets[i]];
        }

        *out_strings = strings;
        strings_cleanup.releasePtr();
    }

    *out_buffer = buffer;
    *out_buffersize = buffersize;
    *out_stringcount = stringcount;

    buffer_cleanup.releasePtr();

    return FMOD_OK;
}

static FMOD_RESULT findStrings(const char* buffer, int buffersize,
                               const char** strings, int stringcount)
{
    if(stringcount == 0)
    {
        return FMOD_OK;
    }

    if(stringcount < 0 || buffersize <= 0)
    {
        return FMOD_ERR_INTERNAL;
    }

    strings[0] = buffer;

    int offset = 0;

    for(int i = 1; i < stringcount; ++i)
    {
        // find the next null
        while(buffer[offset])
        {
            ++offset;
            if(offset >= buffersize)
            {
                return FMOD_ERR_INTERNAL;
            }
        }

        // skip past the null
        ++offset;
        if(offset >= buffersize)
        {
            return FMOD_ERR_INTERNAL;
        }

        strings[i] = &buffer[offset];
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::readSampleFilenamesChunk(
                                              const ChunkHeader& header, File* file,
                                              unsigned int fileversion )
{
    if(!(g_eventsystemi->m_initflags & FMOD_EVENT_INIT_USER_ASSETMANAGER))
    {
        // ignore sample filenames
        CHECK_RESULT(file->seek(header.getDataSize(), SEEK_CUR));
        return FMOD_OK;
    }

    // read the string data chunk
    char* stringbuffer;
    int stringcount;
    int buffersize;
    CHECK_RESULT(readStringDataChunk(file, fileversion,
                                     &stringbuffer, &buffersize, &stringcount));
    AutoFree stringbuffer_cleanup(stringbuffer);

    /* We use alloca and call findStrings instead of having readStringDataChunk
     * read the offsets in order to avoid a temporary alloc in readStringDataChunk.
     * TODO this would probably be handled better by a StringDataChunkReader class.
    */
    const char** strings = (const char**)FMOD_alloca(sizeof(*strings) * stringcount);
    if(!strings)
    {
        return FMOD_ERR_MEMORY;
    }

    if (findStrings(stringbuffer, buffersize, strings, stringcount) != FMOD_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CoreSegmentRepository::readSampleFilenamesChunk", "Error: findStrings returned an error - %s %d\n", stringbuffer, buffersize));
#ifdef FMOD_DEBUG        
        {
            int count;
            for (count = 0; count < stringcount; count++)
            {
                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CoreSegmentRepository::readSampleFilenamesChunk", "           - string (%2d/%2d) = %s\n", count, stringcount, strings[count]));
            }
        }
#endif        
        return FMOD_ERR_FILE_BAD;
    }

    // read the sample mapping chunk
    {
        ChunkHeader child;
        CHECK_RESULT(read_chunk_header(&child, file, fileversion));
        CHECK_RESULT(check_tag(child, CHUNKTAG_SAMPLE_MAPPING));

        unsigned int samplecount;
        CHECK_RESULT(file->read(&samplecount, 4, 1));

        for(unsigned int i = 0; i < samplecount; ++i)
        {
            unsigned int segmentID;
            unsigned int sampleIndex;
            unsigned int stringIndex;

            CHECK_RESULT(file->read(&segmentID, 4, 1));
            CHECK_RESULT(file->read(&sampleIndex, 4, 1));
            CHECK_RESULT(file->read(&stringIndex, 4, 1));

            CoreSegment* segment = static_cast<CoreSegment*>(getSegment(segmentID));
            if(!segment)
            {
                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CoreSegmentRepository::readSampleFilenamesChunk", "Error: getSegment bad - id = %d\n", segmentID));
                return FMOD_ERR_FILE_BAD;
            }

            if(segment->setSampleFilename(sampleIndex, strings[stringIndex]) != FMOD_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CoreSegmentRepository::readSampleFilenamesChunk", "Error: setSampleFilename bad - id = %d\n", sampleIndex, strings[stringIndex]));
                return FMOD_ERR_FILE_BAD;
            }
        }
    }

    m_sample_filename_memory = stringbuffer;

    stringbuffer_cleanup.releasePtr();

    return FMOD_OK;
}

CoreSegmentRepository *CoreSegmentRepository::s_instance = 0;

CoreSegmentRepository* CoreSegmentRepository::repository()
{
	if(!s_instance)
	{
		s_instance = EventSystem_Object_Alloc(CoreSegmentRepository);
	}

	return s_instance;
}

FMOD_RESULT CoreSegmentRepository::releaseRepository()
{
	if(s_instance)
    {
        CHECK_RESULT(s_instance->initialize());
        EventSystem_Memory_Free(s_instance);

        s_instance = 0;
    }

    return FMOD_OK;
}

FMOD_RESULT CoreSegmentRepository::calcSoundBankUsage()
{
    LinkedListNode knownBanks;
    LinkedListNode *node;
    LinkedListNode *nodemem;
    size_t i;
    int maxEntries;
    int *entries;
    int j;
    int max_banks;

    if(m_numsoundbanks > 0)
    {
        // we've already calculated soundbank usage
        return FMOD_OK;
    }

    max_banks = g_eventsystemi->getNumSoundbanks();

    nodemem = (LinkedListNode *)FMOD_alloca(sizeof(LinkedListNode) * max_banks);
    if (!nodemem)
    {
        return FMOD_ERR_MEMORY;
    }

    // build a list of unique soundbanks used by segments
    // the somewhat peculiar LinkedListNode stuff is to avoid heap allocs
	for(i = 0; i < m_count; ++i)
	{
        SoundBank *soundbank = 0;

        // get all unique soundbanks from this segment
        do
        {
		    soundbank = m_segments[i].getUnknownSoundBank(knownBanks);

            if(soundbank)
            {
                LinkedListNode *tmp = nodemem;
                ++nodemem;
                tmp->initNode();
                tmp->setData(soundbank);
                tmp->addBefore(&knownBanks);
            }
        } while(soundbank);
	}

    m_numsoundbanks = knownBanks.count();

    if(m_numsoundbanks == 0)
    {
        // no soundbanks used, so don't need to make entry lists
        return FMOD_OK;
    }

    // calculate maximum entry list size
    // there can't be more entries used in any bank than the max subsound index + 1
    maxEntries = -1;
	for(i = 0; i < m_count; ++i)
    {
        int tmp = m_segments[i].getMaxSubsoundIndex();
        if(tmp > maxEntries)
        {
            maxEntries = tmp;
        }
    }
    ++maxEntries;

    if(maxEntries <= 0)
    {
        // no segments use subsounds, so don't calculate entry lists
        return FMOD_OK;
    }

    m_soundbanks = (SoundBankEntryList *)EventSystem_Memory_Alloc(sizeof(*m_soundbanks) * m_numsoundbanks);
    if(!m_soundbanks)
    {
        return FMOD_ERR_MEMORY;
    }
    entries = (int *)FMOD_alloca(sizeof(*entries) * maxEntries);
    if (!entries)
    {
        return FMOD_ERR_MEMORY;
    }

    // calculate entry lists
    for (node = knownBanks.getNext(), j = 0; node != &knownBanks; node = node->getNext(), ++j)
    {
        SoundBank *soundbank = (SoundBank *)node->getData();

        new (&m_soundbanks[j]) SoundBankEntryList;

        FMOD_memset(entries, 0, sizeof(*entries) * maxEntries);

        // get a list of usage per subsound index
        for(i = 0; i < m_count; ++i)
        {
            CHECK_RESULT(m_segments[i].fillEntryList(soundbank, entries, maxEntries));
        }

        // collapse the list to a list of unique subsound indices
        int numEntries = 0;
        for(int entry = 0; entry < maxEntries; ++entry)
        {
            if(entries[entry])
            {
                entries[numEntries] = entry;
                ++numEntries;
            }
        }

        m_soundbanks[j].init(soundbank, entries, numEntries);
    }

    return FMOD_OK;
}

bool CoreSegmentRepository::hash_compare( const void *key, void* segment )
{
	return ((CoreSegment*)segment)->getID() == *static_cast<const unsigned int *>(key);
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreSegmentRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

	if (m_soundbanks)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, m_numsoundbanks * sizeof(SoundBankEntryList));

        for (unsigned int i=0; i < m_numsoundbanks; i++)
        {
            CHECK_RESULT(m_soundbanks[i].getMemoryUsed(tracker));
        }
    }

	if (m_segments)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_count * sizeof(CoreSegment)));

        for (unsigned int i=0; i < m_count; i++)
        {
            CHECK_RESULT(m_segments[i].getMemoryUsed(tracker));
        }
    }

    if (m_hash)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*m_hash));
        CHECK_RESULT(m_hash->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif

FMOD_RESULT CoreLinkRepository::initialize()
{
    size_t i;

	for(i=0; i<m_count; ++i)
	{
		m_links[i].release();
	}

    if(m_links)
    {
	    EventSystem_Memory_Free(m_links);
    }
    if(m_hash)
    {
        CHECK_RESULT(m_hash->release());
    }

	m_links = 0;
	m_hash = 0;
	m_count = 0;

    if (m_lfsbuckets)
    {
	    for(i=0; i<m_lfscount; ++i)
	    {
		    LfsBucket *bucket = &m_lfsbuckets[i];
		    EventSystem_Memory_Free(bucket->links);
	    }

	    EventSystem_Memory_Free(m_lfsbuckets);
    }

    if(m_lfshash)
    {
        CHECK_RESULT(m_lfshash->release());
    }

	m_lfsbuckets = 0;
	m_lfshash = 0;
	m_lfscount = 0;

	return FMOD_OK;
}

Link* CoreLinkRepository::getLink( unsigned int id ) const
{
	if(m_hash)
	{
		return (Link*)m_hash->find(&id);
	}

	return 0;
}

FMOD_RESULT CoreLinkRepository::getLinksFromSegment( unsigned int id, unsigned int* links, int& count ) const
{
	if(!m_lfshash)
	{
        count = 0;
		return FMOD_OK;
	}

	LfsBucket *bucket = (LfsBucket*)m_lfshash->find(&id);
	if(!bucket)
	{
		return FMOD_ERR_INTERNAL;
	}

	if(bucket->count > (size_t)count)
	{
		return FMOD_ERR_INTERNAL;
	}

	FMOD_memcpy(links, bucket->links, bucket->count * sizeof(*links));
	count = static_cast<int>(bucket->count);

	return FMOD_OK;
}

FMOD_RESULT CoreLinkRepository::readChunk( const ChunkHeader& header, File* file,
                                           unsigned int fileversion )
{
	ChunkHeader child;

	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_LINK_CONTAINER_HEADER));
	
    unsigned short count = 0;
	CHECK_RESULT(file->read(&count, 2, 1));
    m_count = count;
	
	m_hash = EventSystem_Object_Alloc(BucketHash);
	if(!m_hash)
	{
		return FMOD_ERR_MEMORY;
	}
	CHECK_RESULT(m_hash->init(m_count, &hash_compare, BucketHash::hash_uint));

	m_links = (CoreLink*)EventSystem_Memory_Calloc(static_cast<unsigned int>(m_count*sizeof(CoreLink)));
	if(!m_links)
	{
		return FMOD_ERR_MEMORY;
	}
	
    size_t i;
    // initialise the whole array so we don't crash on cleanup if reading fails
	for(i=0; i<m_count; ++i)
	{
        new (&m_links[i]) CoreLink;
    }

	for(i=0; i<m_count; ++i)
	{
		CHECK_RESULT(read_chunk_header(&child, file, fileversion));
		CHECK_RESULT(check_tag(child, CHUNKTAG_LINK));
		CHECK_RESULT(readLnkChunk(m_links+i, child, file, fileversion));
	}
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_LINKSFROMSEGMENT_HEADER));
	
	unsigned short lfscount;
	CHECK_RESULT(file->read(&lfscount, 2, 1));
	m_lfscount = lfscount;
	
	m_lfshash = EventSystem_Object_Alloc(BucketHash);
	if(!m_lfshash)
	{
		return FMOD_ERR_MEMORY;
	}
    CHECK_RESULT(m_lfshash->init(m_lfscount, &hash_lfscompare, BucketHash::hash_uint));

	m_lfsbuckets = (LfsBucket*)EventSystem_Memory_Calloc(static_cast<unsigned int>(m_lfscount*sizeof(LfsBucket)));
	if(!m_lfsbuckets)
	{
		return FMOD_ERR_MEMORY;
	}
	
    // initialise the whole array so we don't crash on cleanup if reading fails
	for(i=0; i<m_lfscount; ++i)
	{
        new (&m_lfsbuckets[i]) LfsBucket;
    }

	for(i=0; i<m_lfscount; ++i)
	{
		CHECK_RESULT(read_chunk_header(&child, file, fileversion));
		CHECK_RESULT(check_tag(child, CHUNKTAG_LINKSFROMSEGMENT_DATA));
		CHECK_RESULT(readLfsdChunk(m_lfsbuckets+i, child, file));
	}
	
	return FMOD_OK;
}

CoreLinkRepository *CoreLinkRepository::s_instance = 0;

CoreLinkRepository* CoreLinkRepository::repository()
{
	if(!s_instance)
	{
		s_instance = EventSystem_Object_Alloc(CoreLinkRepository);
	}

	return s_instance;
}

FMOD_RESULT CoreLinkRepository::releaseRepository()
{
	if(s_instance)
    {
        CHECK_RESULT(s_instance->initialize());
        EventSystem_Memory_Free(s_instance);

        s_instance = 0;
    }

    return FMOD_OK;
}

FMOD_RESULT CoreLinkRepository::readLnkChunk( CoreLink* link, const ChunkHeader& header,
                                              File* file, unsigned int fileversion )
{
	ChunkHeader child;
	
	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_LINK_DATA));

	int linkid;
	int endsegmentid;
    TransitionType transitiontype;
    transitiontype.setEnd(true);

	Condition condition;
	CHECK_RESULT(file->read(&linkid, 4, 1));
	CHECK_RESULT(file->read(&endsegmentid, 4, 1));
    if(fileversion >= 0x003b0000)
    {
        unsigned int tmp;
	    CHECK_RESULT(file->read(&tmp, 4, 1));
        transitiontype.setValue(tmp);
    }

	CHECK_RESULT(read_chunk_header(&child, file, fileversion));
	CHECK_RESULT(check_tag(child, CHUNKTAG_CONDITION_CONTAINER));
	
	CHECK_RESULT(read_condition_chunk(&condition, child, file, fileversion));
	
	link->init(linkid, endsegmentid, condition, transitiontype);
	m_hash->insert(&linkid, link);
	
	return FMOD_OK;
}

FMOD_RESULT CoreLinkRepository::readLfsdChunk( LfsBucket* bucket, const ChunkHeader& header, File* file )
{
	CHECK_RESULT(file->read(&bucket->segmentid, 4, 1));
    unsigned short count;
	CHECK_RESULT(file->read(&count, 2, 1));
    bucket->count = count;
	
	bucket->links = (unsigned int*)EventSystem_Memory_Calloc(static_cast<unsigned int>(bucket->count*sizeof(unsigned int)));
	if(!bucket->links)
	{
		return FMOD_ERR_MEMORY;
	}

	CHECK_RESULT(file->read(bucket->links, 4, static_cast<unsigned int>(bucket->count)));
	m_lfshash->insert(&bucket->segmentid, bucket);
	
	return FMOD_OK;
}

bool CoreLinkRepository::hash_compare( const void *key, void* link )
{
	return ((CoreLink*)link)->getID() == *static_cast<const unsigned int *>(key);
}

bool CoreLinkRepository::hash_lfscompare( const void *key, void* bucket )
{
	return ((LfsBucket*)bucket)->segmentid == *static_cast<const unsigned int *>(key);
}

FMOD_RESULT readMusicSettingsChunk(const ChunkHeader& header, File* file, unsigned int fileversion, MusicSettings **settings)
{
    float vol;
    float rev;

    CHECK_RESULT(file->read(&vol, 4, 1));
    CHECK_RESULT(file->read(&rev, 4, 1));

    *settings = FMOD_Object_Alloc(MusicSettings);
    if (!*settings)
    {
        return FMOD_ERR_MEMORY;
    }

    (*settings)->setBaseVolume(vol);
    (*settings)->setBaseReverbLevel(rev);

    return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT CoreLinkRepository::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));

	if (m_links)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_count * sizeof(CoreLink)));

        for (unsigned int i=0; i < m_count; i++)
        {
            Condition condition = (Condition &)m_links[i].getCondition();
            AbstractCondition *abscondition = (AbstractCondition *)condition.getAbstractCondition();

            if (abscondition)
            {
                CHECK_RESULT(abscondition->getMemoryUsed(tracker));
            }
        }
    }

    if (m_hash)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*m_hash));
        CHECK_RESULT(m_hash->getMemoryUsed(tracker));
    }

    if (m_lfsbuckets)
    {
	    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_lfscount * sizeof(LfsBucket)));

        for (unsigned int i=0; i < m_lfscount; i++)
        {
            if (m_lfsbuckets[i].links)
            {
    	        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, (unsigned int)(m_lfsbuckets[i].count * sizeof(unsigned int)));
            }
        }
    }

    if (m_lfshash)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*m_lfshash));
        CHECK_RESULT(m_lfshash->getMemoryUsed(tracker));
    }

    return FMOD_OK;
}

#endif

}
#endif
