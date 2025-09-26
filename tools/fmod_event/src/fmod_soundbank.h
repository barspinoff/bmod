/*
    fmod_soundbank.h - Soundbank classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2009.
*/

#ifndef __FMOD_SOUNDBANK_H__
#define __FMOD_SOUNDBANK_H__

#ifndef __FMOD_EVENT_H__
#include "fmod_event.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_ASYNC_H
#include "fmod_async.h"
#endif
#ifndef _FMOD_OS_MISC
#include "fmod_os_misc.h"
#endif
#ifndef _SYSTEM_STRING_H
#include "fmod_string.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif
#ifndef _FMOD_EVENTDATAVISITOR_H
#include "fmod_eventdatavisitor.h"
#endif


#define FMOD_EVENT_SOUNDBANK_MAXLANGUAGES   32
namespace FMOD
{
    class System;
    class EventI;
    class EventGroupI;
    class EventProjectI;
    class SoundBank;
    class AsyncThread;
    class Sound;
    class Bundle;
    class EventMemPool;
    class EventDataVisitor;
    class File;
    
    class StreamInstance : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        bool       m_used;
        FMOD_MODE  m_mode;
        Sound     *m_sound;

        StreamInstance();

        FMOD_RESULT release(bool force = false);
    };

    struct SoundBankQueueEntry : public LinkedListNode
    {
        SoundBank        *soundbank;
        bool              is_sample;
        EventI           *event;
        EventGroupI      *eventgroup;
        Bundle           *bundle;
        FMOD_MODE         mode;
        FMOD_EVENT_MODE   eventmode;
        const int        *entrylist;
        int               entrycount;
        File             *sound_filehandle;  /* Pointer to file handle that is used in the middle of loading. */
        bool              beingprocessed;
    } ;

    class SoundBank : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        public :

        FMOD_MODE                m_mode;
        char                    *m_name;
        char                    *m_fullpathname[2][FMOD_EVENT_SOUNDBANK_MAXLANGUAGES];
        Sound                   *m_sound;
        StreamInstance           m_stream;
        int                      m_streamrefcnt;
        int                     *m_subsoundrefcnt;
        int                      m_maxstreams;
        char                    *m_encryptionkey;
        EventProjectI           *m_project;
        int                      m_numsubsounds;
        FMOD_UINT64              m_fsbhash[FMOD_EVENT_SOUNDBANK_MAXLANGUAGES];
        IndexPointer<char>       m_fsbsuffix[FMOD_EVENT_SOUNDBANK_MAXLANGUAGES];
        FMOD_OS_CRITICALSECTION *m_crit;

        static int                      gSoundbankQueueSize;
        static FMOD_OS_CRITICALSECTION *gSoundbankQueueCrit;
        static int                      gAsyncExit;
        static int                      gAsyncInCallback;
        static SoundBankQueueEntry      gSoundBankQueueFreeHead;
        static SoundBankQueueEntry     *gSoundbankQueue;
        static SoundBankQueueEntry      gSoundBankQueueUsedHead[FMOD_ASYNC_MAXTHREADS];
        static int                      gSoundBankQueueNumUsed[FMOD_ASYNC_MAXTHREADS];
        static AsyncThread             *gAsyncThread[FMOD_ASYNC_MAXTHREADS];


        SoundBank();

        FMOD_RESULT       init(char *mediapath, char *fevpath, bool fevpathfirst);
        FMOD_RESULT       release(EventMemPool* pool, bool freethis);
        FMOD_RESULT       createFilename(char *path, char *name, char *langsuffix, char **fullpathname);
        FMOD_RESULT       createSamples(FMOD_EVENT_MODE mode, const int *entries, int numentries);
        FMOD_RESULT       createSampleInstance(FMOD_EVENT_MODE mode, EventI *event, EventGroupI *eventgroup, Bundle *bundle, SoundBankQueueEntry *queuecurrent = 0);
        FMOD_RESULT       createStreamInstance(FMOD_MODE mode, FMOD_EVENT_MODE eventmode, EventI *event, EventGroupI *eventgroup, SoundBankQueueEntry *queueentry = 0);
        FMOD_RESULT       getSoundInstance(FMOD_MODE mode, Sound **sound);
        FMOD_RESULT       releaseSoundInstance(Sound *sound);
        FMOD_RESULT       releaseStreamInstances(int numinstances, bool waituntilready);
        FMOD_RESULT       releaseSamples(const int *entries, int numentries);
        FMOD_RESULT       releaseSampleInstance(EventI *eventi, bool releasesound = true);
        FMOD_RESULT       incRefcnt(EventI *eventi);
        FMOD_RESULT       decRefcnt(EventI *eventi);
        FMOD_RESULT       adjustRefcnt(EventI *eventi, int refcnt);
        FMOD_RESULT       getInfo(FMOD_EVENT_WAVEBANKINFO *info);

        bool              isSample() const;
        bool              matchesFilename(const char *filename) const;

        FMOD_RESULT        accept( EventDataVisitor* visitor );

        static FMOD_RESULT staticInit(FMOD_EVENT_MODE eventmode);
        static FMOD_RESULT staticRelease();
        static FMOD_RESULT cleanupAfterLoad(SoundBankQueueEntry *queuecurrent, FMOD_RESULT result);
        static FMOD_RESULT finalizeAndRemoveFromQueue(SoundBankQueueEntry *queuecurrent, FMOD_RESULT result, int threadid);
        static FMOD_RESULT F_CALLBACK asyncCallback(int threadid);
        static FMOD_RESULT flushLoadQueue(SoundBank **soundbank = 0, int numsoundbanks = 0);
        static bool        isAnythingQueued(SoundBank **soundbank = 0, int numsoundbanks = 0, bool cancelfileoperation = false);
        static FMOD_RESULT cancelLoadRequests(EventProjectI *project);

        private :

        FMOD_RESULT       queueNonblockingLoad(bool is_sample, EventI *event, EventGroupI *eventgroup, Bundle *bundle, FMOD_MODE mode, FMOD_EVENT_MODE eventmode, const int *entries = 0, int numentries = 0);
        FMOD_RESULT       loadOneSample(FMOD_EVENT_MODE eventmode, FMOD_CREATESOUNDEXINFO *csinfo, Sound **tempsound, SoundBankQueueEntry *queuecurrent = 0, bool addtosoundlist = true);
        FMOD_RESULT       loadSamples(FMOD_EVENT_MODE mode, const int *entries, int numentries, SoundBankQueueEntry *queuecurrent = 0);
        FMOD_RESULT       freeSamples(const int *entries, int numentries);
        FMOD_RESULT       adjustRefcnt(const int *entries, int numentries, int refcnt);
    };
}

#endif
