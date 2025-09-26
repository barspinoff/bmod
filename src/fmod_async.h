#ifndef _FMOD_ASYNC_H
#define _FMOD_ASYNC_H

#ifndef _FMOD_SETTINGS_H
#include "fmod_settings.h"
#endif

#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_THREAD_H
#include "fmod_thread.h"
#endif
#ifndef _FMOD_SOUND_STREAM_H
#include "fmod_sound_stream.h"
#endif

typedef FMOD_RESULT (F_CALLBACK *FMOD_ASYNC_CALLBACK)(int threadindex);

#define FMOD_ASYNC_MAXTHREADS   5

namespace FMOD
{
    class SoundI;
   
    class AsyncThread : public LinkedListNode   /* This linked list node entry is for AsyncThread::gAsyncHead */
    {
        friend class SystemI;
        friend class Stream;
        friend class SoundI;
        friend class ChannelStream;
        friend void asyncThreadFunc(void *data);

      private:

        Thread                          mThread;
        bool                            mThreadActive;
        LinkedListNode                  mHead;
        FMOD_OS_CRITICALSECTION        *mCrit;
        bool                            mBusy;
        int                             mIndex;
        LinkedListNode                  mCallbackHead;

        FMOD_RESULT                     threadFunc();
        FMOD_RESULT                     init(SystemI *system);
        FMOD_RESULT                     release();

      public :

        static AsyncThread             *gAsyncThread[FMOD_ASYNC_MAXTHREADS];

        AsyncThread();

        FMOD_RESULT F_API               wakeupThread();
        FMOD_RESULT F_API               addCallback(FMOD_ASYNC_CALLBACK callback);
        FMOD_RESULT F_API               removeCallback(FMOD_ASYNC_CALLBACK callback);

        static FMOD_RESULT F_API        getAsyncThread(SystemI *system, int threadindex = 0, AsyncThread **asyncthread = 0);
        static FMOD_RESULT              shutDown();
    };

    struct AsyncData
    {
        char                    mName[FMOD_STRING_MAXLONGNAMELEN * 2]; // doubled to allow for Unicode strings
        unsigned int            mBufferSize;
        FMOD_TIMEUNIT           mBufferSizeType;
        AsyncThread            *mThread;
        LinkedListNode          mNode;
        void                   *mNameData;
        FMOD_CREATESOUNDEXINFO  mExInfo;
        bool                    mExInfoExists;
#ifdef FMOD_SUPPORT_NONBLOCKSETPOS
        unsigned int            mPosition;
        FMOD_TIMEUNIT           mPositionType;
#endif

        FMOD_RESULT             mResult;
    };
}

#endif
