#include "fsbank_errors.h"
#include "fsbank_system.h"
#include "fsbank_misc.h"
#include "fsbank_logmanager.h"
#include "fsbank_writer_fsb4.h"
#include "fsbank_writer_fsb5.h"
#include "fmod_memory.h"
#include "fmod_autocleanup.h"
#include "fmod_systemi.h"

namespace FSBANK
{

FSBankSystem FSBankSystem::gFSBankSystem;

FSBankSystem::FSBankSystem()
{
    mInitFlags      = 0;
    mEncoderCrit    = NULL;
    mDispatcher     = NULL;
    mWriter         = NULL;
    mCancelBuild    = false;
    mInitialised    = false;

    FMOD::SystemI::getGlobals(&FMOD::gGlobal);
    FMOD_Debug_SetLevel(FMOD_DEBUG_LEVEL_NONE);
}


FSBANK_RESULT FSBankSystem::init(FSBANK_FSBVERSION version, FSBANK_INITFLAGS flags, unsigned int numSimultaneousJobs, const char *cacheDirectory)
{
    FSBANK_RESULT   fbResult            = FSBANK_OK;
    FMOD_RESULT     fmResult            = FMOD_OK;
    bool            loggerSilentMode    = (flags & FSBANK_INIT_GENERATEPROGRESSITEMS) == 0;
    FMOD::AutoRelease<Dispatcher> autoDispatcher;
    FMOD::AutoRelease<Writer> autoWriter;

    if (mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INITIALIZED);
    }

    if (version >= FSBANK_FSBVERSION_MAX || numSimultaneousJobs == 0 || numSimultaneousJobs > 256)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    mInitFlags = flags;

/*MGB
    if (mInitFlags & FSBANK_INIT_USEFILECALLBACKS)
    {
        // Cannot load cache files here because no file modified info is provided by callbacks
        mInitFlags |= FSBANK_INIT_DONTLOADCACHEFILES;
    }
*/

    fbResult = LogManager::getInstance().init(numSimultaneousJobs, loggerSilentMode);
    FSBANK_ERRCHECK(fbResult);

    fbResult = CacheFile::setWorkingDirectory(cacheDirectory, isInitFlagSet(FSBANK_INIT_UNICODE));
    FSBANK_ERRCHECK(fbResult);

    fmResult = FMOD_OS_CriticalSection_Create(&mEncoderCrit);
    FMOD_ERRCHECK(fmResult);

    autoDispatcher = mDispatcher = (Dispatcher *)FMOD_Object_Alloc(Dispatcher);
    FSBANK_ERRCHECK(mDispatcher == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    fbResult = mDispatcher->init(numSimultaneousJobs);
    FSBANK_ERRCHECK(fbResult);

    mFSBVersion = version;
    if (version == FSBANK_FSBVERSION_FSB4)
    {
        autoWriter = mWriter = (Writer *)FMOD_Object_Alloc(WriterFSB4);
        FSBANK_ERRCHECK(fbResult);
    }
    else if (version == FSBANK_FSBVERSION_FSB5)
    {
        autoWriter = mWriter = (Writer *)FMOD_Object_Alloc(WriterFSB5);
        FSBANK_ERRCHECK(fbResult);
    }
    else
    {
        return FSBANK_ERR_INVALID_PARAM;
    }

    fbResult = mWriter->init();
    FSBANK_ERRCHECK(fbResult);

    autoDispatcher.releasePtr();
    autoWriter.releasePtr();

    mInitialised = true;
    return FSBANK_OK;
}


FSBANK_RESULT FSBankSystem::release()
{
    FMOD_RESULT fmResult = FMOD_OK;

    if (!mInitialised)
    {
        return FSBANK_OK;
    }

    fmResult = FMOD_OS_CriticalSection_Free(mEncoderCrit);
    FMOD_ERRCHECK(fmResult);

    if (mDispatcher)
    {
        mDispatcher->release();
        mDispatcher = NULL;
    }

    if (mWriter)
    {
        mWriter->release();
        mWriter = NULL;
    }

    LogManager::getInstance().release();

    mCancelBuild = false;
    mInitialised = false;
    return FSBANK_OK;
}


FSBANK_RESULT FSBankSystem::createSubSoundSources(const FSBANK_SUBSOUND *subSounds, unsigned int numSubSounds, FSBANK_FORMAT encodeFormat, FSBANK_BUILDFLAGS buildFlags, unsigned int quality, SubSoundSource **sourcesOut)
{
    FMOD::AutoFree      autoSubSoundSources;
    SubSoundSource     *subSoundSources     = NULL;

    autoSubSoundSources = subSoundSources = (SubSoundSource *)FMOD_Memory_Alloc(sizeof(SubSoundSource) * numSubSounds);
    FSBANK_ERRCHECK(subSoundSources == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    for (unsigned int i = 0; i < numSubSounds; i++)
    {
        if (subSounds[i].numFileNames == 0 || subSounds[i].fileNames == NULL || subSounds[i].numFileNames > 16 || subSounds[i].overrideQuality > 100 || subSounds[i].desiredSampleRate > 192000 || subSounds[i].percentOptimizedRate < 0.0f || subSounds[i].percentOptimizedRate > 100.0f)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_INVALID_PARAM, "Invalid preferences for sub-sound index %d.", i);
        }

        subSoundSources[i].format               = encodeFormat;
        subSoundSources[i].buildFlags           = buildFlags ^ (subSounds[i].overrideFlags & FSBANK_BUILD_OVERRIDE_MASK);
        subSoundSources[i].speakerMap           = subSounds[i].speakerMap;
        subSoundSources[i].subSoundIndex        = i;
        subSoundSources[i].fileNames            = subSounds[i].fileNames;
        subSoundSources[i].numFileNames         = subSounds[i].numFileNames;
        subSoundSources[i].quality              = (subSounds[i].overrideQuality == 0) ? quality : subSounds[i].overrideQuality;
        subSoundSources[i].desiredSampleRate    = subSounds[i].desiredSampleRate;
        subSoundSources[i].percentOptimizedRate = subSounds[i].percentOptimizedRate;

        if (subSoundSources[i].buildFlags & FSBANK_BUILD_OPTIMIZESAMPLERATE)
        {
            if (encodeFormat == FSBANK_FORMAT_MP2 || encodeFormat == FSBANK_FORMAT_MP3)
            {
                LOG_WARN(FSBANK_WARN_IGNORED_OPTIMIZESAMPLERATE, "FSBANK_BUILD_OPTIMIZESAMPLERATE flag ignored: MP2 and MP3 are bitrate based, optimizing the sample rate is irrelevant");
                subSoundSources[i].buildFlags &= ~FSBANK_BUILD_OPTIMIZESAMPLERATE;
            }
            else if (encodeFormat == FSBANK_FORMAT_CELT)
            {
                LOG_WARN(FSBANK_WARN_IGNORED_OPTIMIZESAMPLERATE, "FSBANK_BUILD_OPTIMIZESAMPLERATE flag ignored: CELT has a fixed sample rate, optimizing the sample rate is irrelevant");
                subSoundSources[i].buildFlags &= ~FSBANK_BUILD_OPTIMIZESAMPLERATE;
            }
            else if (buildFlags & FSBANK_BUILD_FSB4_USEBASICHEADERS)
            {
                LOG_WARN(FSBANK_WARN_IGNORED_OPTIMIZESAMPLERATE, "FSBANK_BUILD_FSB4_USEBASICHEADERS requires each subsound have the same sample rate.");
                subSoundSources[i].buildFlags &= ~FSBANK_BUILD_OPTIMIZESAMPLERATE;
            }
        }
        if (subSoundSources[i].buildFlags & FSBANK_BUILD_FILTERHIGHFREQ && encodeFormat != FSBANK_FORMAT_XMA)
        {
            LOG_WARN(FSBANK_WARN_IGNORED_FILTERHIGHFREQ, FSBank_ErrorString(FSBANK_WARN_IGNORED_FILTERHIGHFREQ));
            subSoundSources[i].buildFlags &= ~FSBANK_BUILD_FILTERHIGHFREQ;
        }
        if (subSoundSources[i].buildFlags & FSBANK_BUILD_DISABLESEEKING && encodeFormat != FSBANK_FORMAT_XMA)
        {
            LOG_WARN(FSBANK_WARN_IGNORED_DISABLESEEKING, FSBank_ErrorString(FSBANK_WARN_IGNORED_DISABLESEEKING));
            subSoundSources[i].buildFlags &= ~FSBANK_BUILD_DISABLESEEKING;
        }
        if (subSoundSources[i].buildFlags & FSBANK_BUILD_DONTINTERLEAVE && encodeFormat != FSBANK_FORMAT_VAG && encodeFormat != FSBANK_FORMAT_GCADPCM)
        {
            LOG_WARN(FSBANK_WARN_IGNORED_DONTINTERLEAVE, FSBank_ErrorString(FSBANK_WARN_IGNORED_DONTINTERLEAVE));
            subSoundSources[i].buildFlags &= ~FSBANK_BUILD_DONTINTERLEAVE;
        }
    }

    autoSubSoundSources.releasePtr();
    *sourcesOut = subSoundSources;

    return FSBANK_OK;
}


FSBANK_RESULT FSBankSystem::build(const FSBANK_SUBSOUND *subSounds, unsigned int numSubSounds, FSBANK_FORMAT encodeFormat, FSBANK_BUILDFLAGS buildFlags, unsigned int quality, const char *encryptKey, const char *outputFileName)
{
    FSBANK_RESULT       fbResult            = FSBANK_OK;
    SubSoundSource     *subSoundSources     = NULL;
    int                 collisionIndex      = -1;
    FMOD::AutoFree      autoSubSoundSources;
    FMOD::AutoClose<Dispatcher> autoDispatcherClose;

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    if (subSounds == NULL || numSubSounds == 0 || encodeFormat >= FSBANK_FORMAT_MAX || quality > 100 || outputFileName == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    // Reset any previously cancelled build
    mCancelBuild = false;

    buildFlags |= (mFSBVersion == FSBANK_FSBVERSION_FSB4) ? FSBANK_BUILD_XMASEEKTABLELITTLEENDIAN : 0;

    FSBANK_ERRCHECK(createSubSoundSources(subSounds, numSubSounds, encodeFormat, buildFlags, quality, &subSoundSources));
    autoSubSoundSources = subSoundSources;

    autoDispatcherClose = mDispatcher;
    for (unsigned int i = 0; i < numSubSounds; i++)
    {
        fbResult = mDispatcher->open(&subSoundSources[i]);
        FSBANK_ERRCHECK(fbResult);
    }

    fbResult = mDispatcher->execute();
    FSBANK_ERRCHECK(fbResult);

    LogManager::getInstance().logState(FSBANK_STATE_WRITING);

    fbResult = mWriter->execute(subSoundSources, numSubSounds, encryptKey, outputFileName);
    FSBANK_ERRCHECK(fbResult);

    LogManager::getInstance().logState(FSBANK_STATE_FINISHED);

    return FSBANK_OK;
}


FSBANK_RESULT FSBankSystem::fetchNextProgressItem(const FSBANK_PROGRESSITEM **progressItem)
{
    return LogManager::getInstance().fetchNextProgressItem(progressItem);
}


FSBANK_RESULT FSBankSystem::releaseProgressItem(const FSBANK_PROGRESSITEM *progressItem)
{
    return LogManager::getInstance().releaseProgressItem(progressItem);
}


FSBANK_RESULT FSBankSystem::memoryGetStats(unsigned int *currentAllocated, unsigned int *maximumAllocated)
{
    FMOD_RESULT fmResult = FMOD_Memory_GetStats((int *)currentAllocated, (int *)maximumAllocated, true);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT FSBankSystem::memoryInit(FSBANK_MEMORY_ALLOCCALLBACK userAlloc, FSBANK_MEMORY_REALLOCCALLBACK userRealloc, FSBANK_MEMORY_FREECALLBACK userFree)
{
    FMOD_RESULT fmResult = FMOD_Memory_Initialize(NULL, NULL, userAlloc, userRealloc, userFree, NULL);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}

};
