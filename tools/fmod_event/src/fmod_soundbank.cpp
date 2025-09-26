/*
    fmod_soundbank.cpp - Soundbank classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/
#include "fmod_autocleanup.h"

#ifndef __FMOD_SOUNDBANK_H__
#include "fmod_soundbank.h"
#endif
#ifndef __FMOD_EVENTI_H__
#include "fmod_eventi.h"
#endif
#ifndef __FMOD_EVENTSYSTEMI_H__
#include "fmod_eventsystemi.h"
#endif
#ifndef _FMOD_SOUNDI_H
#include "fmod_soundi.h"
#endif
#ifndef _FMOD_LOCALCRITICALSECTION_H
#include "fmod_localcriticalsection.h"
#endif
#ifndef _FMOD_ASYNC_H
#include "fmod_async.h"
#endif
#ifndef _FMOD_CODEC_FSB_BASE_H
#include "fmod_codec_fsb_base.h"
#endif
#ifndef _FMOD_CHANNEL_STREAM_H
#include "fmod_channel_stream.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif
#ifndef _FMOD_SYSTEMI_H
#include "fmod_systemi.h"
#endif

namespace FMOD
{

/*
    Global queue stuff.
*/
int                      SoundBank::gSoundbankQueueSize = 64;   /* 64 queued loads max by default. */
FMOD_OS_CRITICALSECTION *SoundBank::gSoundbankQueueCrit = 0;    /* Protects gSoundbankQueueNextEmpty, gSoundbankQueueNextUsed.  We only need 1, the operation is quick. */
SoundBankQueueEntry      SoundBank::gSoundBankQueueFreeHead;    
SoundBankQueueEntry     *SoundBank::gSoundbankQueue     = 0;
int                      SoundBank::gAsyncExit          = 0;
int                      SoundBank::gAsyncInCallback    = 0;

SoundBankQueueEntry      SoundBank::gSoundBankQueueUsedHead[FMOD_ASYNC_MAXTHREADS];
int                      SoundBank::gSoundBankQueueNumUsed[FMOD_ASYNC_MAXTHREADS];
AsyncThread             *SoundBank::gAsyncThread           [FMOD_ASYNC_MAXTHREADS] = { 0, 0, 0, 0, 0 };

#define FMOD_SOUNDBANK_GET_THREADID(_eventmode) \
                  (_eventmode & (FMOD_EVENT_NONBLOCKING_THREAD1 & ~FMOD_EVENT_NONBLOCKING)) ? 1 : \
                  (_eventmode & (FMOD_EVENT_NONBLOCKING_THREAD2 & ~FMOD_EVENT_NONBLOCKING)) ? 2 : \
                  (_eventmode & (FMOD_EVENT_NONBLOCKING_THREAD3 & ~FMOD_EVENT_NONBLOCKING)) ? 3 : \
                  (_eventmode & (FMOD_EVENT_NONBLOCKING_THREAD4 & ~FMOD_EVENT_NONBLOCKING)) ? 4 : \
                  0;


StreamInstance::StreamInstance()
{
    m_used  = false;
    m_mode  = FMOD_DEFAULT;
    m_sound = 0;
}


FMOD_RESULT StreamInstance::release(bool waituntilready)
{
    if (m_used && !waituntilready)
    {
        return FMOD_ERR_INTERNAL;
    }

    if (m_sound)
    {
        FMOD_RESULT result;
        
        if (!waituntilready)
        {
            FMOD_OPENSTATE openstate;
            FMOD::SoundI *soundi = (FMOD::SoundI *)m_sound;
            
            result = m_sound->getOpenState(&openstate, 0, 0, 0);
            if (result != FMOD_OK)
            {
                return result;
            }
            if (openstate != FMOD_OPENSTATE_READY)
            {
                return FMOD_ERR_NOTREADY;
            }
#if 1   /* Do we really need this code? */
            if (soundi->isStream())
            {
                SoundI *originalsoundi = soundi;

                if (soundi->mSubSoundShared)
                {
                    soundi = soundi->mSubSoundShared;
                }
                else if (soundi->mSubSound)
                {
                    soundi = soundi->mSubSound[soundi->mSubSoundIndex];
                }
                if (soundi)
                {
                    bool    hasplayed, busy = false;
                    Stream *stream = SAFE_CAST(Stream, soundi);

                    result = stream->mChannel->hasPlayed(&hasplayed);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    if (hasplayed && (!(originalsoundi->mFlags & FMOD_SOUND_FLAG_THREADFINISHED) && !(soundi->mFlags & FMOD_SOUND_FLAG_THREADFINISHED)))
                    {
                        return FMOD_ERR_NOTREADY;
                    }

                    /*
                        May have finished, but is the file still actively reading?
                    */
                    result = soundi->mCodec->mFile->isBusy(&busy, 0);
                    if (busy)
                    {
                        return FMOD_ERR_NOTREADY;
                    }
                }
            }
#endif
        }

        Sound *s = m_sound;
        
        m_sound = 0;

        if (!(m_mode & FMOD_OPENUSER))
        {
            result = s->release();
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "StreamInstance::release", "released %p\n", s));
    }

    removeNode();

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT StreamInstance::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_STREAMINSTANCE, sizeof(*this));

    SoundI *soundi = (SoundI *)m_sound;
    CHECK_RESULT(soundi->getMemoryUsed(tracker));

    return FMOD_OK;
}

#endif


/*===================================================================*/


SoundBank::SoundBank()
{
    m_mode             = (FMOD_MODE)0;
    m_name             = 0;
    for (int language = 0; language < FMOD_EVENT_SOUNDBANK_MAXLANGUAGES; language++)
    {
        for (int i=0; i < 2; i++)
        {
            m_fullpathname[i][language] = 0;
        }

        m_fsbsuffix[language].pointer() = (char *)"";
    }
    m_sound            = 0;
    m_streamrefcnt     = 0;
    m_subsoundrefcnt   = 0;
    m_maxstreams       = 0;
    m_encryptionkey    = 0;
    m_project          = 0;
    m_numsubsounds     = 0;
    m_crit             = 0;
}


FMOD_RESULT SoundBank::init(char *mediapath, char *fevpath, bool fevpathfirst)
{
    FMOD_RESULT result;
    int language;
    
    result = FMOD_OS_CriticalSection_Create(&m_crit);
    if (result != FMOD_OK)
    {
        return result;
    }

    /*
        Create filename relative to mediapath
    */
    for (language = 0; language < m_project->m_numlanguages; language++)
    {
        CHECK_RESULT(createFilename(mediapath, m_name, m_fsbsuffix[language], &m_fullpathname[(fevpath && fevpathfirst) ? 1 : 0][language]));
    }

    /*
        Create filename relative to FEV path
    */
    if (fevpath)
    {
        for (language = 0; language < m_project->m_numlanguages; language++)
        {
            CHECK_RESULT(createFilename(fevpath, m_name, m_fsbsuffix[language], &m_fullpathname[fevpathfirst ? 0 : 1][language]));
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::createFilename(char *path, char *name, char *langsuffix, char **fullpathname)
{
    char *filename, *tempfilename;

    int fullpathlen = FMOD_strlen(name) + 5;    /* +5 = ".fsb\0" */
    if (path)
    {
        fullpathlen += FMOD_strlen(path);
    }
    if (langsuffix)
    {
        fullpathlen += FMOD_strlen(langsuffix);
    }

    filename = (char *)EventSystem_Memory_Alloc(fullpathlen);
    if (!filename)
    {
        return FMOD_ERR_MEMORY;
    }
    filename[0] = 0;

    if (path)
    {
        FMOD_strcpy(filename, path);
    }

    tempfilename = filename + FMOD_strlen(filename);

    FMOD_strcat(filename, name);
    FMOD_strcat(filename, langsuffix);
    FMOD_strcat(filename, ".fsb");

    if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_UPPERCASE_FILENAMES)
    {
        FMOD_strupr(tempfilename);
    }
    else if (g_eventsystemi->m_initflags & FMOD_EVENT_INIT_LOWERCASE_FILENAMES)
    {
        FMOD_strlwr(tempfilename);
    }

    *fullpathname = filename;

    return FMOD_OK;
}


FMOD_RESULT SoundBank::flushLoadQueue(SoundBank **soundbank, int numsoundbanks)
{
    while (isAnythingQueued(soundbank, numsoundbanks, true))
    {
        FMOD_OS_Time_Sleep(2);
    }

    return FMOD_OK;
}


bool SoundBank::isAnythingQueued(SoundBank **soundbank, int numsoundbanks, bool cancelfileoperation)
{
    bool result = false;
    int threadid;
    LocalCriticalSection crit(SoundBank::gSoundbankQueueCrit, true);
    
    for (threadid = 0; threadid < FMOD_ASYNC_MAXTHREADS; threadid++)
    {
        for (SoundBankQueueEntry *entry = (SoundBankQueueEntry *)gSoundBankQueueUsedHead[threadid].getNext(); entry != &gSoundBankQueueUsedHead[threadid]; entry = (SoundBankQueueEntry *)entry->getNext())
        {
            int soundbankid;
            
            if (soundbank && numsoundbanks)
            {
                for (soundbankid = 0; soundbankid < numsoundbanks; soundbankid++)
                {
                    if (entry->soundbank == soundbank[soundbankid])
                    {
                        result = true;
                        
                        if (cancelfileoperation)
                        {
                            if (entry->sound_filehandle)
                            {
                                entry->sound_filehandle->cancel();
                            }
                        }
                        else
                        {
                            return true;
                        }
                    }
                }
            }
            else
            {
                result = true;
                
                if (cancelfileoperation)
                {
                    if (entry->sound_filehandle)
                    {
                        entry->sound_filehandle->cancel();
                    }
                }
                else
                {
                    return true;
                }
            }
        }
    }
    
    return result;
}



FMOD_RESULT SoundBank::cancelLoadRequests(EventProjectI *project)
{
    int threadid;
    LocalCriticalSection crit(gSoundbankQueueCrit, true);

    for (threadid = 0; threadid < FMOD_ASYNC_MAXTHREADS; threadid++)
    {
        SoundBankQueueEntry *entry = (SoundBankQueueEntry *)gSoundBankQueueUsedHead[threadid].getNext();
    
        while (entry != &gSoundBankQueueUsedHead[threadid])
        {   
            SoundBankQueueEntry *next = (SoundBankQueueEntry *)entry->getNext();

            if (entry->soundbank->m_project == project && !entry->beingprocessed)
            {
                cleanupAfterLoad(entry, FMOD_ERR_FILE_DISKEJECTED);
                finalizeAndRemoveFromQueue(entry, FMOD_ERR_FILE_DISKEJECTED, threadid);
            }
            
            entry = next;
        }
    }
    
    return FMOD_OK;
}


FMOD_RESULT SoundBank::release(EventMemPool* pool, bool freethis)
{
    SoundBank *soundbank = this;
    
    flushLoadQueue(&soundbank, 1);
          
    if (m_subsoundrefcnt)
    {
        EventSystem_Memory_Free(m_subsoundrefcnt);
    }

    if (m_sound)
    {   
        if (!(m_mode & FMOD_OPENUSER))
        {
            m_sound->release();
        }
        m_sound = 0;
    }

    if (m_name)
    {
        EventMemPool_free(pool, m_name);
    }

    for (int language = 0; language < m_project->m_numlanguages; language++)
    {
        for (int i=0; i < 2; i++)
        {
            if (m_fullpathname[i][language])
            {
                EventSystem_Memory_Free(m_fullpathname[i][language]);
            }
        }
    }
    
    if (m_encryptionkey)
    {
        EventSystem_Memory_Free(m_encryptionkey);
    }

    FMOD_RESULT result = releaseStreamInstances(-1, true);
    if (result != FMOD_OK)
    {
        return result;
    }

	if (m_crit)
	{
		FMOD_OS_CriticalSection_Free(m_crit);
	}

    if (freethis)
    {
        EventSystem_Memory_Free(this);
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::getSoundInstance(FMOD_MODE mode, Sound **sound)
{  
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *sound = 0;

    if (m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE))
    {
        *sound = m_sound;
    }
    else
    {
        if (m_stream.getNext() == &m_stream)
        {
            return FMOD_OK;
        }    
              
        for (LinkedListNode *node = m_stream.getNext(); node != &m_stream; node = node->getNext())
        {
            StreamInstance *si     = (StreamInstance *)node;
            FMOD_MODE       simode = si->m_mode & (FMOD_HARDWARE | FMOD_SOFTWARE | FMOD_2D | FMOD_3D);

#ifdef FMOD_SUPPORT_DSOUND
            /*
                If both modes match exactly, we're cool.
                If both modes are software, we're cool, we can change between 2d and 3d.

                Otherwise we can't change between hw/sw, 2d/3d because of dsound limitations.
            */
            if ((simode == mode) || ((simode & FMOD_SOFTWARE) && (mode & FMOD_SOFTWARE)))
#else
            /*
                If both modes match exactly, we're cool.
                If both modes are software, we're cool, we can change between 2d and 3d.
                If both modes are hardware, we're cool, we can change between 2d and 3d.

                Otherwise, if one mode is hw and one is sw then it's no good. We can't change one into the other at this point.
            */
            if ((simode == mode) || ((simode & FMOD_SOFTWARE) && (mode & FMOD_SOFTWARE)) || ((simode & FMOD_HARDWARE) && (mode & FMOD_HARDWARE)))
#endif
            {
                if (!si->m_used)
                {
                    if (simode & FMOD_SOFTWARE)
                    {
                        FMOD_RESULT  result;
                        unsigned int soundmode;

                        result = si->m_sound->getMode(&soundmode);
                        if (result == FMOD_ERR_NOTREADY)
                        {
                            /*
                                Found a free stream but it's not ready so skip it this time
                            */
                            continue;
                        }
                        else if (result != FMOD_OK)
                        {
                            return result;
                        }

                        if ((soundmode & (FMOD_2D | FMOD_3D)) != (mode & (FMOD_2D | FMOD_3D)))
                        {
                            soundmode &= ~(FMOD_2D | FMOD_3D);
                            soundmode |= (simode & (FMOD_2D | FMOD_3D));

                            result = si->m_sound->setMode(soundmode);
                            if (result == FMOD_ERR_NOTREADY)
                            {
                                /*
                                    Found a free stream but it's not ready so skip it this time
                                */
                                continue;
                            }
                            else if (result != FMOD_OK)
                            {
                                return result;
                            }
                        }
                    }

                    si->m_used = true;
                    *sound = si->m_sound;

                    return FMOD_OK;
                }
            }
        }

        if (m_streamrefcnt < m_maxstreams)
        {
            /*
                We're not at maxstreams yet so there must be more still being created in the async thread
            */
            return FMOD_OK;
        }
        else
        {
            /*
                That's it, maxstreams have been created and they're all in use
            */
            return FMOD_ERR_TOOMANYCHANNELS;
        }

    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::releaseSoundInstance(Sound *sound)
{
    if (m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE))
    {
        return FMOD_OK;
    }

    for (LinkedListNode *node = m_stream.getNext(); node != &m_stream; node = node->getNext())
    {
        StreamInstance *si = (StreamInstance *)node;
        SoundI         *s  = (SoundI *)si->m_sound;

        if ((s == (SoundI *)sound) || (s->mSubSound[0] == (SoundI *)sound))
        {
            si->m_used = false;
            return FMOD_OK;
        }
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::releaseSoundInstance", "couldn't find sound %p in soundbank %p\n", sound, this));

    return FMOD_ERR_INVALID_PARAM;
}


FMOD_RESULT SoundBank::queueNonblockingLoad(bool is_sample, EventI *event, EventGroupI *eventgroup, Bundle *bundle, FMOD_MODE mode, FMOD_EVENT_MODE eventmode, const int *entrylist, int entrycount)
{
    FMOD_RESULT result = FMOD_OK;
    LocalCriticalSection crit(gSoundbankQueueCrit);

    result = SoundBank::staticInit(eventmode);
    if (result != FMOD_OK)
    {
        return result;
    }

    crit.enter();
       
    if (bundle)
    {
        for (int i=0; i < bundle->m_numeventgroups; i++)
        {
            CHECK_RESULT(bundle->m_eventgroup[i]->adjustLoadCount(1));
        }
    }
    else
    {
		if (eventgroup)
		{
			CHECK_RESULT(eventgroup->adjustLoadCount(1));
		}
    }

    /*
        Check if we've already queued an identical load and early out if so
    */
    if (is_sample)
    {       
        int threadid;
        
        for (threadid = 0; threadid < FMOD_ASYNC_MAXTHREADS; threadid++)
        {
            for (SoundBankQueueEntry *entry = (SoundBankQueueEntry *)gSoundBankQueueUsedHead[threadid].getNext(); entry != &gSoundBankQueueUsedHead[threadid]; entry = (SoundBankQueueEntry *)entry->getNext())
            {           
                if (entry->soundbank  == this &&
                    entry->is_sample  == is_sample &&
                    entry->event      == event &&
                    entry->eventgroup == eventgroup &&
                    entry->bundle     == bundle &&
                    entry->mode       == mode &&
                    entry->entrylist  == entrylist &&
                    entry->entrycount == entrycount)
                {
                    if (event)
                    {
                        eventgroup = event->get_eventgroupi();
                    }

                    if (eventgroup)
                    {
                        eventgroup->adjustLoadCount(-1);
                    }

                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::queueNonblockingLoad", "WARNING Bank data already queued for load, ignoring subsequent request.\n"));
                    return FMOD_OK;
                }
            }
        }
    }
    
    if (result == FMOD_OK)
    {
        int threadindex;
        SoundBankQueueEntry *entry;
               
        while (gSoundBankQueueFreeHead.isEmpty())
        {
            /*
                Ran out of slots!
            */
            crit.leave();
            
            FMOD_OS_Time_Sleep(10);          
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::queueNonblockingLoad", "WARNING! Trying to queue up %d non blocking operations at once!  This is too many!  Waiting for queue to flush...\n", gSoundbankQueueSize));

            crit.enter();
        }
        
        entry = (SoundBankQueueEntry *)gSoundBankQueueFreeHead.getNext();
  
        entry->soundbank      = this;
        entry->is_sample      = is_sample;
        entry->event          = event;
        entry->eventgroup     = eventgroup;
        entry->bundle         = bundle;
        entry->mode           = mode;
        entry->eventmode      = eventmode;
        entry->entrylist      = entrylist;
        entry->entrycount     = entrycount;
        entry->beingprocessed = false;

        if (!is_sample)
        {
            // set the parent event's loading bit
            // this has to be inside the critical section so it's part of the 
            // same atomic operation as the queue modification; this prevents
            // the async thread from stomping over the main thread's bit value
            int index = event->getBankIndex(this);
            if (index < 0)
            {
                return FMOD_ERR_INVALID_PARAM;
            }

            EventI *parent = event->isInstance() ? event->get_original() : event;
            parent->setBankLoading(index, true);
        }

        /*
            Don't return before adding to the queue or this bundle will leak memory!
        */
        if (entry->bundle)
        {
            CHECK_RESULT(entry->bundle->duplicate(&entry->bundle));
        }

        /*
            Remove from freelist and add to end of usedlist.
        */
        threadindex = FMOD_SOUNDBANK_GET_THREADID(eventmode);

        entry->removeNode();
        entry->addBefore(&gSoundBankQueueUsedHead[threadindex]);
        gSoundBankQueueNumUsed[threadindex]++;
        
        return gAsyncThread[threadindex]->wakeupThread();
    }

    return result;
}


FMOD_RESULT SoundBank::incRefcnt(EventI *eventi)
{
    return adjustRefcnt(eventi, 1);
}


FMOD_RESULT SoundBank::decRefcnt(EventI *eventi)
{
    return adjustRefcnt(eventi, -1);
}


FMOD_RESULT SoundBank::adjustRefcnt(EventI *eventi, int refcnt)
{
    int i;

    if (!m_subsoundrefcnt)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::adjustRefcnt", "soundbank %p  !m_subsoundrefcnt\n", this));
        return FMOD_OK;     /* Non blocking loads dont have a valid m_subsoundrefcnt but will adjust later. */
    }


    for (i=0; i < eventi->get_numsoundbanks(); i++)
    {
        if (eventi->get_soundbank()[i] == this)
        {
            break;
        }
    }
    if (i >= eventi->get_numsoundbanks())
    {
        return FMOD_OK;
    }

    int *entries = eventi->get_bankentry_array()[i];

    for (i=0; entries[i] != -1; i++)
    {

    }

    CHECK_RESULT(adjustRefcnt(entries, i, refcnt));

    return FMOD_OK;
}


FMOD_RESULT SoundBank::adjustRefcnt(const int *entries, int numentries, int refcnt)
{
    int i;

    if (!m_subsoundrefcnt)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::adjustRefcnt", "soundbank %p  !m_subsoundrefcnt\n", this));
        return FMOD_OK;     /* Non blocking loads dont have a valid m_subsoundrefcnt but will adjust later. */
    }

    for (i = 0; i < numentries; ++i)
    {
        m_subsoundrefcnt[entries[i]] += refcnt;
    }

    for (i = 0; i < numentries; ++i)
    {
        if (m_subsoundrefcnt[entries[i]] < 0)
        {
            m_subsoundrefcnt[entries[i]] = 0;
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::adjustRefcnt", "m_subsoundrefcnt < 0 !!!\n"));
        }
    }

    return FMOD_OK;
}



FMOD_RESULT SoundBank::getInfo(FMOD_EVENT_WAVEBANKINFO *info)
{
    FMOD_RESULT result;

    if (!info)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    FMOD_memset(info->name, 0, 256);
    FMOD_strncpy(info->name, m_name, 255);
    FMOD_strcat(info->name, m_fsbsuffix[m_project->m_currentlanguage]);

    info->streamrefcnt = m_streamrefcnt;
    info->samplerefcnt = 0;

    if (m_sound && m_subsoundrefcnt)
    {
        int numsubsounds;

        result = m_sound->getNumSubSounds(&numsubsounds);
        if (result != FMOD_OK)
        {
            return result;
        }

        for (int j=0; j < numsubsounds; j++)
        {
            info->samplerefcnt += m_subsoundrefcnt[j];
        }
    }

    info->numstreams   = m_stream.count();
    info->maxstreams   = m_maxstreams;
    info->streamsinuse = 0;

    for (LinkedListNode *instancenode = m_stream.getNext(); instancenode != &m_stream; instancenode = instancenode->getNext())
    {
        StreamInstance *si = (StreamInstance *)instancenode;
        if (si->m_used)
        {
            info->streamsinuse++;
        }
    }

    info->type = (m_mode & FMOD_CREATESTREAM) ? 0 : ((m_mode & FMOD_CREATECOMPRESSEDSAMPLE) ? 1 : 2);

    info->samplememory = 0;
    info->streammemory = 0;

    /*
        Calculate sample memory used
    */
    if (m_sound)
    {
        CHECK_RESULT(m_sound->getMemoryInfo(FMOD_MEMBITS_ALL, FMOD_EVENT_MEMBITS_ALL, &info->samplememory, 0));
    }

    /*
        Calculate stream memory used
    */
    for (LinkedListNode *streamnode = m_stream.getNext(); streamnode != &m_stream; streamnode = streamnode->getNext())
    {
        StreamInstance *si = (StreamInstance *)streamnode;

        if (si->m_sound)
        {
            unsigned int mem;
            CHECK_RESULT(si->m_sound->getMemoryInfo(FMOD_MEMBITS_ALL, FMOD_EVENT_MEMBITS_ALL, &mem, 0));
            info->streammemory += mem;
        }
    }

    return FMOD_OK;
}

bool SoundBank::isSample() const
{
    return (m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE)) != 0;
}

bool SoundBank::matchesFilename(const char *filename) const
{
    return !FMOD_stricmp(filename, m_fullpathname[0][m_project->m_currentlanguage]) ||
                                  (m_fullpathname[1][m_project->m_currentlanguage] && !FMOD_stricmp(filename, m_fullpathname[1][m_project->m_currentlanguage]));
}

FMOD_RESULT SoundBank::loadOneSample(FMOD_EVENT_MODE eventmode, FMOD_CREATESOUNDEXINFO *csinfo, Sound **tempsound, SoundBankQueueEntry *queuecurrent, bool addtosoundlist)
{
    FMOD_RESULT   result = FMOD_OK;
    int           loadattempt;

    result = FMOD_ERR_FILE_NOTFOUND;
    for (loadattempt=0; (loadattempt < 2) && (result != FMOD_OK); loadattempt++)
    {
        if (m_fullpathname[loadattempt][m_project->m_currentlanguage])
        {
            result = g_eventsystemi->getPreloadedFSB(m_fullpathname[loadattempt][m_project->m_currentlanguage], 0, tempsound);
            if (result == FMOD_OK)
            {                
                CodecFSBBase *fsb_codec = (CodecFSBBase*)((SoundI*)*tempsound)->mCodec;
                if (m_fsbhash[m_project->m_currentlanguage] && m_fsbhash[m_project->m_currentlanguage] != fsb_codec->mDescription.gethash(fsb_codec))
                {
                    return FMOD_ERR_EVENT_MISMATCH;
                }

                FMOD_MODE preloaded_mode;

                (*tempsound)->getMode(&preloaded_mode);

                if (preloaded_mode & FMOD_CREATESTREAM)
                {
                    return FMOD_ERR_EVENT_MISMATCH;
                }

                m_mode |= FMOD_OPENUSER;

                (*tempsound)->setMode(m_mode);
            }
        }
    }
    if (result != FMOD_OK)
    {
        FMOD::File *filehandle = 0;

        if (eventmode & FMOD_EVENT_ERROR_ON_DISKACCESS)
        {
            return FMOD_ERR_FILE_UNWANTED;
        }

        m_mode &= ~FMOD_OPENUSER;

        result = FMOD_ERR_FILE_NOTFOUND;
        for (loadattempt=0; (loadattempt < 2) && (result != FMOD_OK); loadattempt++)
        {
            if (m_fullpathname[loadattempt][m_project->m_currentlanguage])
            {
                FMOD::SystemI *sys = (FMOD::SystemI *)g_eventsystemi->m_system;

                *tempsound = 0;

                result = sys->createSoundInternal(m_fullpathname[loadattempt][m_project->m_currentlanguage], ((g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DONTUSELOWMEM) ? 0 : FMOD_LOWMEM) | FMOD_LOOP_NORMAL | m_mode, sys->mStreamFileBufferSize, sys->mStreamFileBufferSizeType, csinfo, &filehandle, addtosoundlist, (FMOD::SoundI **)tempsound);
                if ((result != FMOD_OK) && (result != FMOD_ERR_FILE_NOTFOUND))
                {
                    break;
                }
            }
        }

        if (result == FMOD_OK)
        {
            if (queuecurrent)
            {
                queuecurrent->sound_filehandle = filehandle;
            }

            CodecFSBBase *fsb_codec = (CodecFSBBase*)((SoundI*)*tempsound)->mCodec;
            if (m_fsbhash[m_project->m_currentlanguage] && m_fsbhash[m_project->m_currentlanguage] != fsb_codec->mDescription.gethash(fsb_codec))
            {
                (*tempsound)->release();
                return FMOD_ERR_EVENT_MISMATCH;
            }
        }
    }

    return result;
}


FMOD_RESULT SoundBank::loadSamples(FMOD_EVENT_MODE eventmode, const int *entries, int numentries, SoundBankQueueEntry *queuecurrent)
{
    int i;
    FMOD_CREATESOUNDEXINFO csinfo;
    int *realentries    = (int *)FMOD_alloca(sizeof(int) * numentries);
    int  numrealentries = 0;

    if (m_sound)
    {
        for (i=0; i < numentries; i++)
        {
            Sound *subsound = 0;

            CHECK_RESULT(m_sound->getSubSound(entries[i], &subsound));

            if (!subsound)
            {
                realentries[numrealentries++] = entries[i];
            }
        }
    }
    else
    {
        numrealentries = numentries;

        for (int j=0; j < numrealentries; j++)
        {
            realentries[j] = entries[j];
        }
    }

    FMOD_memset(&csinfo, 0, sizeof(csinfo));
    csinfo.cbsize             = sizeof(csinfo);
    csinfo.encryptionkey      = m_encryptionkey;
    csinfo.suggestedsoundtype = FMOD_SOUND_TYPE_FSB;

    csinfo.inclusionlistnum = numrealentries;
    csinfo.inclusionlist    = realentries;

    if (csinfo.inclusionlistnum)
    {
        Sound *tempsound;

        CHECK_RESULT(loadOneSample(eventmode, &csinfo, &tempsound, queuecurrent, m_sound ? false : true));
        AutoRelease<Sound> tempsound_cleanup(tempsound);

        if (m_sound)
        {
            /*
                If there was an existing m_sound then we need to merge the subsounds we just loaded (tempsound) into it
            */
            Sound *subsound;

            for (i=0; i < numrealentries; i++)
            {
                CHECK_RESULT(tempsound->getSubSound(realentries[i], &subsound));

                if (!subsound)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::loadSamples", "getSubSound failed : entry %d\n", realentries[i]));
                    return FMOD_ERR_INTERNAL;
                }

                CHECK_RESULT(tempsound->setSubSound(realentries[i], 0));
                ((SoundI *)subsound)->mCodec = ((SoundI *)m_sound)->mCodec;
                ((SoundI *)subsound)->mOpenState = FMOD_OPENSTATE_LOADING;  /* Before putting it in new wavebank, mark it as not ready. */

                CHECK_RESULT(m_sound->setSubSound(realentries[i], subsound));
            }

            ((SoundI *)m_sound)->mMemoryUsed += ((SoundI *)tempsound)->mMemoryUsed;
                      
            /*
                And we can release the (now) empty container of the tempsound
            */
            tempsound_cleanup.releasePtr();
            CHECK_RESULT(tempsound->release());

            /*
                Reset the sound to be ready.
            */                    
            for (i=0; i < numrealentries; i++)
            {
                CHECK_RESULT(m_sound->getSubSound(realentries[i], &subsound));

                if (!subsound)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::loadSamples", "getSubSound failed : entry %d\n", realentries[i]));
                    return FMOD_ERR_INTERNAL;
                }
                
                ((SoundI *)subsound)->mOpenState = FMOD_OPENSTATE_READY;
            }
            
        }
        else
        {
            /*
                There was no existing m_sound so tempsound becomes it
            */
            int numsubsounds;

            CHECK_RESULT(tempsound->getNumSubSounds(&numsubsounds));

            if (!m_subsoundrefcnt)
            {
                m_numsubsounds   = numsubsounds;
                m_subsoundrefcnt = (int *)EventSystem_Memory_Calloc(numsubsounds * sizeof(int));
                if (!m_subsoundrefcnt)
                {
                    return FMOD_ERR_MEMORY;
                }
            }
            else
            {
                FMOD_memset(m_subsoundrefcnt, 0, numsubsounds * sizeof(int));
            }

            m_sound = tempsound;
            tempsound_cleanup.releasePtr();
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::freeSamples(const int *entries, int numentries)
{
    if (m_mode & FMOD_OPENUSER)
    {
        /*
            If there are no more references to any subsounds then this bank can be fully unloaded
        */
        int numsubsounds;
        CHECK_RESULT(m_sound->getNumSubSounds(&numsubsounds));

        bool outstanding_refs = false;

        for (int i = 0; i < numsubsounds; ++i)
        {
            if (m_subsoundrefcnt[i])
            {
                outstanding_refs = true;
                break;
            }
        }

        if (!outstanding_refs)
        {
            /*
                This is a preloadFSB bank, so don't release the sound.
            */
            m_sound = 0;

            if (m_subsoundrefcnt)
            {
                EventSystem_Memory_Free(m_subsoundrefcnt);
                m_subsoundrefcnt = 0;
            }
        }

        return FMOD_OK;
    }

    if (m_sound)
    {
        SoundBank *soundbank = this;
        
        flushLoadQueue(&soundbank, 1);

        if (entries)
        {
            int i;

            if (!m_subsoundrefcnt)
            {
                return FMOD_ERR_INTERNAL;
            }

            for (i = 0; i < numentries; ++i)
            {
                if (!m_subsoundrefcnt[entries[i]])
                {
                    SoundI *s;
                    SoundI *subsound;

                    FMOD_RESULT result = SoundI::validate(m_sound, &s);
                    if (result != FMOD_OK)
                    {
                        return FMOD_ERR_INTERNAL;
                    }

                    CHECK_RESULT(s->getSubSound(entries[i], &subsound));

                    if (subsound)
                    {
                        ((SoundI *)subsound)->mCodec = 0;

                        CHECK_RESULT(s->setSubSound(entries[i], 0));

                        CHECK_RESULT(subsound->release());
                    }
                }
            }
        }

        /*
            If there are no more references to any subsounds then this bank can be fully unloaded
        */
        int numsubsounds;
        int i = 0;

        CHECK_RESULT(m_sound->getNumSubSounds(&numsubsounds));

        for (i = 0; i < numsubsounds; ++i)
        {
            if (m_subsoundrefcnt[i])
            {
                break;
            }
        }

        if (i == numsubsounds)
        {
            Sound *s = m_sound;

            m_sound = 0;

            CHECK_RESULT(s->release());

            if (m_subsoundrefcnt)
            {
                EventSystem_Memory_Free(m_subsoundrefcnt);
            }
            m_subsoundrefcnt = 0;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::createSamples(FMOD_EVENT_MODE eventmode, const int *entries, int numentries)
{
    if (eventmode & FMOD_EVENT_NONBLOCKING)
    {
        return queueNonblockingLoad(true, 0, 0, 0, 0, eventmode, entries, numentries);
    }
    else
    {
        CHECK_RESULT(loadSamples(eventmode, entries, numentries));
        CHECK_RESULT(adjustRefcnt(entries, numentries, 1));
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::createSampleInstance(FMOD_EVENT_MODE eventmode, EventI *event, EventGroupI *eventgroup, Bundle *bundle, SoundBankQueueEntry *queuecurrent)
{
    int         i;

    if (event)
    {
        eventgroup = event->get_eventgroupi();
    }
    if (!eventgroup && !bundle)
    {
        return FMOD_ERR_INTERNAL;
    }

    if (!(m_mode & (FMOD_CREATESAMPLE | FMOD_CREATECOMPRESSEDSAMPLE)))
    {
        return FMOD_OK;
    }

    if (eventmode & FMOD_EVENT_NONBLOCKING)
    {       
        return queueNonblockingLoad(true, event, eventgroup, bundle, 0, eventmode);
    }
    else
    {
        int *entries = 0;

        LocalCriticalSection crit(m_crit, true);

        if (event)
        {
            for (i=0; i < event->get_numsoundbanks(); i++)
            {
                if (event->get_soundbank()[i] == this)
                {
                    break;
                }
            }
            if (i >= event->get_numsoundbanks())
            {
                return FMOD_ERR_INVALID_PARAM;
            }

            entries = event->get_bankentry_array()[i];
        }
        else if (eventgroup)
        {
            for (i=0; i < eventgroup->m_numsoundbanks; i++)
            {
                if (eventgroup->m_soundbank[i] == this)
                {
                    break;
                }
            }
            if (i >= eventgroup->m_numsoundbanks)
            {
                return FMOD_ERR_INVALID_PARAM;
            }

            entries = eventgroup->m_bankentry_array[i];
        }
        else if (bundle)
        {
            for (i=0; i < bundle->m_numsoundbanks; i++)
            {
                if (bundle->m_soundbank[i] == this)
                {
                    break;
                }
            }
            if (i >= bundle->m_numsoundbanks)
            {
                return FMOD_ERR_INVALID_PARAM;
            }

            entries = bundle->m_bankentry_array[i];
        }

        {
            for (i=0; entries[i] != -1; i++) ;

            int numentries = i;

            CHECK_RESULT(loadSamples(eventmode, entries, numentries, queuecurrent));

            if (event)
            {
                CHECK_RESULT(incRefcnt(event));

                for (i=0; i < event->get_numsoundbanks(); i++)
                {
                    if (event->get_soundbank()[i] == this)
                    {
                        event->setBankLoading(i, false);
                        break;
                    }
                }
            }
            else if (eventgroup)
            {
                for (LinkedListNode *node = eventgroup->m_eventhead.getNext(); node != &eventgroup->m_eventhead; node = node->getNext())
                {
                    EventI *event = (EventI *)node;

                    for (i=0; i < event->get_numsoundbanks(); i++)
                    {
                        if (event->get_soundbank()[i] == this)
                        {
                            break;
                        }
                    }
                    if (event->getBankLoading(i))
                    {
                        CHECK_RESULT(incRefcnt(event));

                        event->setBankLoading(i, false);
                    }
                }
            }
            else if (bundle)
            {
                for (int j=0; j < bundle->m_numevents; j++)
                {
                    EventI *event = bundle->m_event[j];

                    for (i=0; i < event->get_numsoundbanks(); i++)
                    {
                        if (event->get_soundbank()[i] == this)
                        {
                            break;
                        }
                    }
                    if (event->getBankLoading(i))
                    {
                        CHECK_RESULT(incRefcnt(event));

                        event->setBankLoading(i, false);
                    }
                }
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::releaseSamples(const int *entries, int numentries)
{
    CHECK_RESULT(adjustRefcnt(entries, numentries, -1));
    CHECK_RESULT(freeSamples(entries, numentries));

    return FMOD_OK;
}


FMOD_RESULT SoundBank::releaseSampleInstance(EventI *eventi, bool releasesound)
{
    FMOD_RESULT result;

    if (m_mode & FMOD_OPENUSER)
    {
        /*
            This is a preloadFSB bank, so don't release anything.
        */
        releasesound = false;
    }
    
    if (m_sound)
    {
        if (releasesound)
        {
            SoundBank *soundbank = this;
            
            flushLoadQueue(&soundbank, 1);

            if (eventi)
            {
                int i;

                if (!m_subsoundrefcnt)
                {
                    return FMOD_ERR_INTERNAL;
                }

                for (i=0; i < eventi->get_numsoundbanks(); i++)
                {
                    if (eventi->get_soundbank()[i] == this)
                    {
                        break;
                    }
                }
                if (i >= eventi->get_numsoundbanks())
                {
                    return FMOD_ERR_INVALID_PARAM;
                }

                int *entries = eventi->get_bankentry_array()[i];

                for (i=0; entries[i] != -1; i++)
                {
                    if (!m_subsoundrefcnt[entries[i]])
                    {
                        SoundI *s;
                        SoundI *subsound = 0;

                        result = SoundI::validate(m_sound, &s);
                        if (result != FMOD_OK)
                        {
                            return FMOD_ERR_INTERNAL;
                        }

                        result = s->getSubSound(entries[i], &subsound);
                        /*
                            21/05/09  Ignore this return code on purpose. A valid error return code may be returned if the FSB is out of sync
                                      with the FEV. In this case, we ignore the error and keep going rather than abort the release prematurely
                                      and cause issues upstream. This is merely a band-aid - we should never ever load an FSB that's out of
                                      sync with the FEV.
                        */

                        if (subsound)
                        {
                            ((SoundI *)subsound)->mCodec = 0;

                            result = s->setSubSound(entries[i], 0);
                            if (result != FMOD_OK)
                            {
                                return result;
                            }

                            result = subsound->release();
                            if (result != FMOD_OK)
                            {
                                return result;
                            }
                        }
                    }
                }
            }
        }

        /*
            If there are no more references to any subsounds then this bank can be fully unloaded
        */
        int numsubsounds;
        int i = 0;

        result = m_sound->getNumSubSounds(&numsubsounds);
        if (result != FMOD_OK)
        {
            return result;
        }

        for (i=0; i < numsubsounds; i++)
        {
            if (m_subsoundrefcnt[i])
            {
                break;
            }
        }

        if (i == numsubsounds)
        {
            Sound *s = m_sound;

            m_sound = 0;

            if (releasesound)
            {
                result = s->release();
                if (result != FMOD_OK)
                {
                    return result;
                }
            }

            if (m_subsoundrefcnt)
            {
                EventSystem_Memory_Free(m_subsoundrefcnt);
            }
            m_subsoundrefcnt = 0;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::createStreamInstance(FMOD_MODE mode, FMOD_EVENT_MODE eventmode, EventI *event, EventGroupI *eventgroup, SoundBankQueueEntry *queueentry)
{
    FMOD_RESULT result;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::createStreamInstance", "ev=%p evmode=%d mode=%d\n", event, eventmode, mode));

    if (event)
    {
        eventgroup = event->get_eventgroupi();
    }
    if (!eventgroup)
    {
        return FMOD_ERR_INTERNAL;
    }

    if (m_streamrefcnt >= m_maxstreams)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::createStreamInstance", "m_maxstreams reached (%d)\n", m_maxstreams));

        CHECK_RESULT(event->get_original()->callEventCallback(FMOD_EVENT_CALLBACKTYPE_MAXSTREAMS, (void *)m_streamrefcnt, (void *)m_maxstreams));

        m_streamrefcnt++;

        return FMOD_OK;
    }

    /*
        Don't create a new stream if there's already enough streams in the list
    */
    if (m_stream.count() >= (m_streamrefcnt + 1))
    {
        m_streamrefcnt++;
        return FMOD_OK;
    }

    if (eventmode & FMOD_EVENT_NONBLOCKING)
    {
        return queueNonblockingLoad(false, event, eventgroup, 0, mode, eventmode);
    }
    else
    {
        FMOD_CREATESOUNDEXINFO csinfo;
        LocalCriticalSection   crit(m_crit, true);
        StreamInstance *si;
        SoundI *soundi;
        int numsubsounds, loadattempt;

        si = FMOD_Object_Alloc(StreamInstance);
        if (!si)
        {
            return FMOD_ERR_MEMORY;
        }

        si->m_mode = mode & (~FMOD_NONBLOCKING);

        FMOD_memset(&csinfo, 0, sizeof(csinfo));
        csinfo.cbsize             = sizeof(csinfo);
        csinfo.encryptionkey      = m_encryptionkey;
        csinfo.suggestedsoundtype = FMOD_SOUND_TYPE_FSB;

        result = FMOD_ERR_FILE_NOTFOUND;
        for (loadattempt=0; (loadattempt < 2) && (result != FMOD_OK); loadattempt++)
        {
            if (m_fullpathname[loadattempt][m_project->m_currentlanguage])
            {
                result = g_eventsystemi->getPreloadedFSB(m_fullpathname[loadattempt][m_project->m_currentlanguage], m_streamrefcnt, &si->m_sound);
                if (result == FMOD_OK)
                {
                    FMOD_MODE preloaded_mode;

                    result = si->m_sound->getMode(&preloaded_mode);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    if (!(preloaded_mode & FMOD_CREATESTREAM))
                    {
                        return FMOD_ERR_EVENT_MISMATCH;
                    }

                    si->m_sound->setMode(m_mode | si->m_mode);
                    si->m_mode |= FMOD_OPENUSER;
                }
            }
        }
        if (result != FMOD_OK)
        {
            if (eventmode & FMOD_EVENT_ERROR_ON_DISKACCESS)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::createStreamInstance", "ERROR - failed on unwanted disk access - trying to open %s\n", m_fullpathname[0][m_project->m_currentlanguage]));
                return FMOD_ERR_FILE_UNWANTED;
            }

            result = FMOD_ERR_FILE_NOTFOUND;
            for (loadattempt=0; (loadattempt < 2) && (result != FMOD_OK); loadattempt++)
            {
                if (m_fullpathname[loadattempt][m_project->m_currentlanguage])
                {
                    FMOD::SystemI *sys = (FMOD::SystemI *)g_eventsystemi->m_system;
                    FMOD::File *filehandle = 0;
                    
                    si->m_sound = 0;
                    
                    result = sys->createSoundInternal(m_fullpathname[loadattempt][m_project->m_currentlanguage], ((g_eventsystemi->m_initflags & FMOD_EVENT_INIT_DONTUSELOWMEM) ? 0 : FMOD_LOWMEM) | FMOD_LOOP_NORMAL | m_mode | si->m_mode, sys->mStreamFileBufferSize, sys->mStreamFileBufferSizeType, &csinfo, &filehandle, true, (FMOD::SoundI **)&si->m_sound);
                    if ((result != FMOD_OK) && (result != FMOD_ERR_FILE_NOTFOUND))
                    {
                        si->release();
                        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::createStreamInstance", "createSound failed %d\n", result));
                        return result;
                    }

                    if (queueentry) 
                    {
                        queueentry->sound_filehandle = filehandle;
                    }
                }
            }
        }

        if (result != FMOD_OK)
        {
            return result;
        }
        
        soundi = (SoundI *)si->m_sound;
        
        if (!soundi)
        {
            si->release();
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::createStreamInstance", "createSound failed ??\n"));
            return result;
        }

        /*
            It may have loaded to somewhere different than where we requested so update the mode
            bits to reflect where it actually is
        */
        FMOD_MODE m;
        result = soundi->getMode(&m);
        if (result != FMOD_OK)
        {
            return result;
        }
        si->m_mode &= ~(FMOD_SOFTWARE | FMOD_HARDWARE);
        si->m_mode |= (m & (FMOD_SOFTWARE | FMOD_HARDWARE));

        /*
            Set sound and all subsounds' userdata to point to this soundbank so we can track them back here later on
        */
        result = soundi->setUserDataInternal(this);
        if (result != FMOD_OK)
        {
            return result;
        }

        result = soundi->getNumSubSounds(&numsubsounds);
        if (result != FMOD_OK)
        {
            return result;
        }
        
        for (int i=0; i < numsubsounds; i++)
        {
            SoundI *subsound = (SoundI *)soundi->mSubSound[i];

            result = subsound->setUserDataInternal(this);
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        /*
            If this event is flagged as nonblocking, make this sound really nonblocking
        */
        if (mode & FMOD_NONBLOCKING && !(si->m_mode & FMOD_OPENUSER))
        {
            int threadindex = FMOD_SOUNDBANK_GET_THREADID(eventmode);

            soundi->mMode |= FMOD_NONBLOCKING;          
            soundi->mAsyncData = (AsyncData *)FMOD_Memory_Calloc(sizeof(AsyncData));
            if (!soundi->mAsyncData)
            {
                return FMOD_ERR_MEMORY;
            }
            AsyncThread::getAsyncThread((FMOD::SystemI *)g_eventsystemi->m_system, threadindex, &soundi->mAsyncData->mThread);

            for (int i=0; i < soundi->mNumSubSounds; i++)
            {
                SoundI *subsound = (SoundI *)soundi->mSubSound[i];
                if (subsound)
                {
                    subsound->mAsyncData = soundi->mAsyncData;
                    subsound->mMode |= FMOD_NONBLOCKING;
                }
            }
        }

        /* Increment refcnt before updating list so the comparison at the start
           of this function can't jump in and use the instance
        */
        m_streamrefcnt++;

        si->addBefore(&m_stream);
           
        return FMOD_OK;
    }
}


FMOD_RESULT SoundBank::releaseStreamInstances(int numinstances, bool waituntilready)
{
    FMOD_RESULT result;
    SoundBank *soundbank = this;
    
    /*
        -1 means free all stream instances
    */
    if (numinstances == -1)
    {
        LinkedListNode *nextnode, *node;

        flushLoadQueue(&soundbank, 1);

        for (node = m_stream.getNext(); node != &m_stream; node = nextnode)
        {
            nextnode = node->getNext();

            result = ((StreamInstance *)node)->release(true);
            if (result != FMOD_OK)
            {
                return result;
            }
        }

        m_streamrefcnt = 0;

        return FMOD_OK;
    }

    if (!m_streamrefcnt || !numinstances)
    {
        return FMOD_OK;
    }

    flushLoadQueue(&soundbank, 1);

    for (; numinstances; numinstances--)
    {
        if (m_streamrefcnt && (m_streamrefcnt <= m_maxstreams))
        {
            bool freed = false;
            
            for (LinkedListNode *node = m_stream.getNext(); node != &m_stream; node = node->getNext())
            {
                if (!((StreamInstance *)node)->m_used)
                {                   
                    result = ((StreamInstance *)node)->release(waituntilready);
                    if (result != FMOD_OK)
                    {
                        return result;
                    }

                    freed = true;

                    break;
                }
            }

            if (!freed)
            {
                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::releaseStreamInstances", "Couldn't find a streaminstance to free! m_streamrefcnt=%d  m_maxstreams=%d\n", m_streamrefcnt, m_maxstreams));

                int numstreaminstances     = 0;
                int numstreaminstancesused = 0;

                for (LinkedListNode *node = m_stream.getNext(); node != &m_stream; node = node->getNext())
                {
                    numstreaminstances++;

                    if (((StreamInstance *)node)->m_used)
                    {
                        numstreaminstancesused++;
                    }
                }

                FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::releaseStreamInstances", "%d streaminstances in list. %d used\n", numstreaminstances, numstreaminstancesused));

                /*
                    We can allow this because there's probably a new stream being created nonblocking so it will balance in the end
                */
            }
        }

        m_streamrefcnt--;
        if (m_streamrefcnt < 0)
        {
            m_streamrefcnt = 0;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::staticInit(FMOD_EVENT_MODE eventmode)
{
    int threadindex = 0;
    
    if (!gSoundbankQueueCrit)
    {
        FMOD_RESULT result;
        FMOD_ADVANCEDSETTINGS settings;
        int count;

        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::staticInit", "initialising\n"));

        gAsyncExit		= 0;

        result = FMOD_OS_CriticalSection_Create(&gSoundbankQueueCrit);
        if (result != FMOD_OK)
        {
            return result;
        }
        
        FMOD_memset(&settings, 0, sizeof(FMOD_ADVANCEDSETTINGS));
        settings.cbsize = sizeof(FMOD_ADVANCEDSETTINGS);

        g_eventsystemi->m_system->getAdvancedSettings(&settings);

        if (settings.eventqueuesize)
        {
            gSoundbankQueueSize = settings.eventqueuesize;
        }
        
        gSoundbankQueue = (SoundBankQueueEntry *)FMOD_Memory_CallocType(sizeof(SoundBankQueueEntry) * gSoundbankQueueSize, FMOD_MEMORY_PERSISTENT);
        if (!gSoundbankQueue)
        {
            return FMOD_ERR_MEMORY;
        }

        gSoundBankQueueFreeHead.initNode();
        for (count = 0; count < FMOD_ASYNC_MAXTHREADS; count++)
        {
            gSoundBankQueueUsedHead[count].initNode();
            gSoundBankQueueNumUsed[count] = 0;
        }
        for (count = 0; count < gSoundbankQueueSize; count++)
        {
            gSoundbankQueue[count].initNode();
            gSoundbankQueue[count].addBefore(&gSoundBankQueueFreeHead);
        }       
    }
    
    threadindex = FMOD_SOUNDBANK_GET_THREADID(eventmode);
    if (!gAsyncThread[threadindex])
    {                      
        FMOD_RESULT result;
        
        result = AsyncThread::getAsyncThread((FMOD::SystemI *)g_eventsystemi->m_system, threadindex, &gAsyncThread[threadindex]);
        if (result != FMOD_OK)
        {
            return result;
        }
        
        result = gAsyncThread[threadindex]->addCallback(asyncCallback);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::staticRelease()
{
    FMOD_RESULT result = FMOD_OK;

    if (gSoundbankQueueCrit)
    {
        int threadid;
        
        /*
            Wait for current load to finish (if any)
        */
        gAsyncExit = 1;

        while (gAsyncInCallback)
        {
            FMOD_OS_Time_Sleep(1);
        }

        for (threadid = 0; threadid < FMOD_ASYNC_MAXTHREADS; threadid++)
        {
            if (gAsyncThread[threadid])
            {
                gAsyncThread[threadid]->removeCallback(asyncCallback);
                gAsyncThread[threadid] = 0;
            }
        }

        if (gSoundbankQueue)
        {
            FMOD_Memory_Free(gSoundbankQueue);
            gSoundbankQueue = 0;
        }

        if (gSoundbankQueueCrit)
        {
            FMOD_OS_CriticalSection_Free(gSoundbankQueueCrit);
            gSoundbankQueueCrit = 0;
        }
    }

    return result;
}


FMOD_RESULT SoundBank::cleanupAfterLoad(SoundBankQueueEntry *queuecurrent, FMOD_RESULT result)
{
    EventGroupI *eventgroup = queuecurrent->eventgroup;

    /*
        Remove loaded flag
    */
    if (result != FMOD_OK)
    {
        if (queuecurrent->event)
        {
            int i;
            EventI *parent = queuecurrent->event->get_original();
            parent = parent ? parent : queuecurrent->event;

            for (i = 0; i < parent->get_numsoundbanks(); i++)
            {
                if (parent->get_soundbank()[i] == queuecurrent->soundbank)
                {
                    queuecurrent->event->setBankLoaded(i, false);
                }
            }
        }
        else if (queuecurrent->eventgroup)
        {
            for (LinkedListNode *node = queuecurrent->eventgroup->m_eventhead.getNext(); node != &queuecurrent->eventgroup->m_eventhead; node = node->getNext())
            {
                int i;
                EventI *event = (EventI *)node;

                for (i = 0; i < event->get_numsoundbanks(); i++)
                {
                    if (event->get_soundbank()[i] == queuecurrent->soundbank)
                    {
                        event->setBankLoaded(i, false);
                    }
                }
            }
        }
        else if (queuecurrent->bundle)
        {
            for (int i=0; i < queuecurrent->bundle->m_numevents; i++)
            {
                EventI *event = queuecurrent->bundle->m_event[i];

                for (int j=0; j < event->get_numsoundbanks(); j++)
                {
                    if (event->get_soundbank()[j] == queuecurrent->soundbank)
                    {
                        event->setBankLoaded(j, false);
                    }
                }
            }
        }
    }

    /*
        This always happens after success or failure.
    */
    if (queuecurrent->event)
    {
        queuecurrent->event->set_asyncresult(result);
        eventgroup = queuecurrent->event->get_eventgroupi();
    }

    LocalCriticalSection crit(gSoundbankQueueCrit);
    if (eventgroup || queuecurrent->bundle)
    {
        crit.enter();
    }

    if (eventgroup)
    {
        if (eventgroup->m_asyncresult == FMOD_OK)
        {
            eventgroup->m_asyncresult = result;
        }
        eventgroup->adjustLoadCount(-1);
    }
    if (queuecurrent->bundle)
    {
        for (int i=0; i < queuecurrent->bundle->m_numeventgroups; i++)
        {
            EventGroupI *eg = queuecurrent->bundle->m_eventgroup[i];
            eg->m_asyncresult = result;
            eg->adjustLoadCount(-1);
        }
    }

    return FMOD_OK;
}


FMOD_RESULT SoundBank::finalizeAndRemoveFromQueue(SoundBankQueueEntry *queuecurrent, FMOD_RESULT result, int threadid)
{
    EventGroupI *eventgroup = queuecurrent->eventgroup;

    if (!queuecurrent->is_sample)
    {
        bool loads_pending = false;
        int tid, index;
        EventI *parent;
        
        /*
           Clear the parent event's loading bit if there are no more
           loads pending for instances of this event and this soundbank
           this has to be inside the critical section so it's part of the 
           same atomic operation as the queue modification; this prevents
           the async thread from stomping over the main thread's bit value
        */
        parent = queuecurrent->event;
        parent = parent->isInstance() ? parent->get_original() : parent;

        index = parent->getBankIndex(queuecurrent->soundbank);
        if (index < 0)
        {
            if (queuecurrent->bundle)
            {
                queuecurrent->bundle->release();
            }

            /*
                Remove from used list and return to free list.
            */
            queuecurrent->removeNode();
            queuecurrent->addBefore(&gSoundBankQueueFreeHead);        
            gSoundBankQueueNumUsed[threadid]--;

            return FMOD_ERR_INVALID_PARAM;
        }
        
        for (tid = 0; tid < FMOD_ASYNC_MAXTHREADS && !loads_pending; tid++)
        {
            SoundBankQueueEntry *entry = (SoundBankQueueEntry *)gSoundBankQueueUsedHead[tid].getNext();
            while (entry != &gSoundBankQueueUsedHead[tid])
            {
                if (entry != queuecurrent && entry->soundbank == queuecurrent->soundbank && entry->event->get_original() == parent)
                {
                    loads_pending = true;
                    break;
                }

                entry = (SoundBankQueueEntry *)entry->getNext();
            }
        }
        
        if (!loads_pending)
        {
            parent->setBankLoading(index, false);
        }
    }

    if (queuecurrent->bundle)
    {
        queuecurrent->bundle->release();
    }
    
    queuecurrent->sound_filehandle = 0; 

    /*
        Remove from used list and return to free list.
    */
    queuecurrent->removeNode();
    queuecurrent->addBefore(&gSoundBankQueueFreeHead);        
    gSoundBankQueueNumUsed[threadid]--;
    
    return result;
}

FMOD_RESULT F_CALLBACK SoundBank::asyncCallback(int threadid)
{
    SoundBankQueueEntry *queuecurrent;
    FMOD_RESULT          result = FMOD_OK;
    LocalCriticalSection crit(gSoundbankQueueCrit);

    crit.enter();

    gAsyncInCallback++;

    queuecurrent = (SoundBankQueueEntry *)gSoundBankQueueUsedHead[threadid].getNext();
    
    while (queuecurrent != &gSoundBankQueueUsedHead[threadid])
    {
        if (gAsyncExit >= 1)
        {
            gAsyncExit = 2;
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SoundBank::asyncCallback", "gAsyncExit = 2\n"));
            result = FMOD_OK;
            break;
        }
        
        queuecurrent->beingprocessed = true;

        crit.leave();

        /*
            Slow part below - dont stall the gSoundbankQueueCrit as that criticalsection is supposed to be fast.
            It's ok to reference queuecurrent outside of the criticalsection, it's still in the usedlist and can't be touched until returned to the freelist at the bottom of this loop.
        */
        if (queuecurrent->is_sample)
        {
            if (queuecurrent->event || queuecurrent->eventgroup || queuecurrent->bundle)
            {
                result = queuecurrent->soundbank->createSampleInstance(queuecurrent->eventmode & ~FMOD_EVENT_NONBLOCKING, queuecurrent->event, queuecurrent->eventgroup, queuecurrent->bundle, queuecurrent);
            }
            else
            {
                // result not checked here - why not?
                queuecurrent->soundbank->loadSamples(FMOD_EVENT_DEFAULT, queuecurrent->entrylist, queuecurrent->entrycount, queuecurrent);
                queuecurrent->soundbank->adjustRefcnt(queuecurrent->entrylist, queuecurrent->entrycount, 1);
            }
        }
        else
        {
            result = queuecurrent->soundbank->createStreamInstance(queuecurrent->mode | FMOD_NONBLOCKING, queuecurrent->eventmode & ~FMOD_EVENT_NONBLOCKING, queuecurrent->event, queuecurrent->eventgroup, queuecurrent);
        }
        cleanupAfterLoad(queuecurrent, result);

        /*
            Slow part over - re-enter the list criticalsection.
        */
        crit.enter();
        
        queuecurrent->beingprocessed = false;

        result = finalizeAndRemoveFromQueue(queuecurrent, result, threadid);
        if (result != FMOD_OK)
        {
            break;
        }
        
        queuecurrent = (SoundBankQueueEntry *)gSoundBankQueueUsedHead[threadid].getNext();
    }

    gAsyncInCallback--;

    crit.leave();

    return result;
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT SoundBank::getMemoryUsedImpl(MemoryTracker *tracker)
{
    int count;
    
//    tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDBANKCLASS, sizeof(*this));  // This is pooled in EventProject

    if (m_name)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_name) + 1);
    }

    for (count = 0; count < m_project->m_numlanguages; count++)
    {
        if (m_fullpathname[0][count])
        {
            tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_fullpathname[0][count]) + 1);
        }
        if (m_fullpathname[1][count])
        {
            tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_fullpathname[1][count]) + 1);
        }
    }
    
    if (m_sound)
    {
        SoundI *soundi = (SoundI *)m_sound;
        CHECK_RESULT(soundi->getMemoryUsed(tracker));
    }

    for (LinkedListNode *node = m_stream.getNext(); node != &m_stream; node = node->getNext())
    {
        StreamInstance *streaminstance = (StreamInstance *)node;
        streaminstance->getMemoryUsed(tracker);
    }

    if (m_subsoundrefcnt)
    {
        tracker->add(true, FMOD_EVENT_MEMBITS_SOUNDBANKCLASS, m_numsubsounds * sizeof(int));
    }

    if (m_encryptionkey)
    {
        tracker->add(false, FMOD_MEMBITS_STRING, FMOD_strlen(m_encryptionkey) + 1);
    }

    return FMOD_OK;
}

#endif

FMOD_RESULT SoundBank::accept( EventDataVisitor* visitor )
{
    return visitor->visitSoundBank( this );
}


}
