#ifndef _FSBANK_DISPATCHJOB_H
#define _FSBANK_DISPATCHJOB_H

#include "fsbank.h"
#include "fsbank_subsoundsource.h"
#include "fmod_linkedlist.h"

namespace FSBANK
{
    class DispatchJob : public FMOD::LinkedListNode
    {
      public:

        DispatchJob();

        FSBANK_RESULT           init(SubSoundSource *subSoundSource);
        FSBANK_RESULT           release();
        FSBANK_RESULT           execute();
        FSBANK_RESULT           resetForRetry();
        FSBANK_RESULT           getState()          const { return mErrorResult;    }
        bool                    isFinished()        const { return mFinished;       }
        unsigned int            getRetryCount()     const { return mRetryCount;     }
        const SubSoundSource   *getSubSoundSource() const { return mSubSoundSource; }

      private:
          
        FSBANK_RESULT           processJob();

        SubSoundSource         *mSubSoundSource;
        unsigned int            mRetryCount;
        FSBANK_RESULT           mErrorResult;
        bool                    mInitialised;
        bool                    mFinished;
    };
};

#endif // _FSBANK_DISPATCHJOB_H
