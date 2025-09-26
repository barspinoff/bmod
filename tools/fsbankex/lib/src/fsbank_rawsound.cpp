#include "fsbank_rawsound.h"
#include "fmod_memory.h"

namespace FSBANK
{

RawSound::RawSound()
{
    mData                   = NULL;
    mLength                 = 0;
    mFormat                 = FMOD_SOUND_FORMAT_NONE;
    mNumChannels            = 0;
    mSampleRate             = 0.0f;
    mLoopStart              = 0;
    mLoopEnd                = 0;
    mNumSyncPoints          = 0;
    mSyncPointsHaveNames    = false;
    mSyncPoints             = NULL;
}


FSBANK_RESULT RawSound::release()
{
    if (mData != NULL)
    {
        FMOD_Memory_Free((void *)mData);
    }

    if (mSyncPoints != NULL)
    {
        FMOD_Memory_Free((RawSound::SyncData *)mSyncPoints);
    }

    FMOD_Memory_Free(this);
    return FSBANK_OK;
}

};
