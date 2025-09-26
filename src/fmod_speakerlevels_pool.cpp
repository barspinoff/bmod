#include "fmod_settings.h"

#include "fmod_speakerlevels_pool.h"
#include "fmod_systemi.h"

namespace FMOD
{

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
SpeakerLevelsPool::SpeakerLevelsPool()
{
    mLevelsPool = 0;
    mNumChannels = 0;
    mLevelBlockSize = 0;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT SpeakerLevelsPool::init(int numchannels, int maxinputchannels, int maxoutputchannels)
{
    mNumChannels = numchannels;
    mLevelBlockSize = sizeof(float) * maxinputchannels * maxoutputchannels;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT SpeakerLevelsPool::alloc(float **levels)
{
    int freepos = mNumChannels;

    if (!mLevelsPool)
    {
        mLevelsPool = (LevelsInfo *)FMOD_Memory_CallocType(sizeof(LevelsInfo) * mNumChannels, FMOD_MEMORY_PERSISTENT);
        if (!mLevelsPool)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    /*
        Search for already alloced mLevels, but not in use 
    */
    for (int i = 0; i < mNumChannels; i++)
    {
        if(!mLevelsPool[i].inuse && mLevelsPool[i].levelsmemory)
        {
            /*
                Use this
            */
            FMOD_memset(mLevelsPool[i].levelsmemory, 0, mLevelBlockSize);
            
            mLevelsPool[i].inuse = true;
            *levels              = mLevelsPool[i].levelsmemory;

            return FMOD_OK;
        }

        if(!mLevelsPool[i].levelsmemory)
        {
            if (i < freepos)
            {
                freepos = i;
            }
        }
    }

    if (freepos >= mNumChannels)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "SpeakerLevelsPool::alloc", "more levels being allocated than total number of channels!\n"));
        return FMOD_ERR_INTERNAL;
    }

    /*
        Didn't find anything, alloc a new one
    */
    mLevelsPool[freepos].levelsmemory = (float *)FMOD_Memory_CallocType(mLevelBlockSize, FMOD_MEMORY_PERSISTENT);
    if (!mLevelsPool[freepos].levelsmemory)
    {
        return FMOD_ERR_MEMORY;
    }

    mLevelsPool[freepos].inuse = true;
    *levels                    = mLevelsPool[freepos].levelsmemory;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT SpeakerLevelsPool::free(float *levels)
{
    if (mLevelsPool)
    {
        for (int i = 0; i < mNumChannels; i++)
        {
            if (mLevelsPool[i].levelsmemory == levels)
            {
                mLevelsPool[i].inuse = false;
                break;
            }
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT SpeakerLevelsPool::release()
{
    if (mLevelsPool)
    {
        for (int i = 0; i < mNumChannels; i++)
        {
            if (mLevelsPool[i].levelsmemory)
            {
                FMOD_Memory_Free(mLevelsPool[i].levelsmemory);
                mLevelsPool[i].levelsmemory = NULL;
            }
        }

        FMOD_Memory_Free(mLevelsPool);
        mLevelsPool = NULL;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT SpeakerLevelsPool::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (mLevelsPool)
    {
        tracker->add(false, FMOD_MEMBITS_CHANNEL, sizeof(LevelsInfo) * mNumChannels);

        for (int i = 0; i < mNumChannels; i++)
        {
            if (mLevelsPool[i].levelsmemory)
            {
                tracker->add(false, FMOD_MEMBITS_CHANNEL, mLevelBlockSize);
            }
        }
    }

    return FMOD_OK;
}

#endif

}
