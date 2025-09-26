#include "fmod_globals.h"

#include "fmod_memory.h"
#include "fmod_string.h"
#ifdef FMOD_SUPPORT_FFT
    #include "fmod_dsp_fft.h"
#endif
#include "fmod_profile.h"

#include <new>

#include "fmod_systemi.h"
#include "fmod_async.h"

namespace FMOD
{

#ifdef FMOD_USE_GETGLOBALS

Global *gGlobal = 0;

#else

static Global  gGlobalMem;

#ifndef PLATFORM_PS3_SPU
static SystemI gSystemHeadMem(false);
static MemPool gSystemPoolMem;
#endif

Global *gGlobal = &gGlobalMem;
int     gSystemInitCount = 0;

#ifdef FMOD_SUPPORT_FFT
DSPFFT *gDSPFFT = 0;
#endif

/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[REMARKS]

	[SEE_ALSO]
*/
void Global::init()
{
#ifndef PLATFORM_PS3_SPU
    gSystemHead = &gSystemHeadMem;
    gSystemPoolMem.mBlockSize = FMOD_MEMORY_DEFAULTBLOCKSIZE;
    gSystemPool = &gSystemPoolMem;
#endif

#ifdef FMOD_DEBUG
    gDebugLevel = FMOD_DEBUG_LEVEL_ALL;// FMOD_DEBUG_LEVEL_LOG | FMOD_DEBUG_LEVEL_WARNING | FMOD_DEBUG_LEVEL_ERROR;
    #ifdef FMOD_DEBUG_TOFILE
    gDebugMode  = DEBUG_FILE;
    #else
    gDebugMode  = DEBUG_STDOUT;
    #endif

    FMOD_strcpy(FMOD::gGlobal->gDebugFilename, "fmod.log");

    gDebugFirstTime = true;

#endif

#if defined(PLATFORM_MAC) || defined(PLATFORM_LINUX) || defined(PLATFORM_JUNGLE) || defined(PLATFORM_IPHONE) || defined(PLATFORM_ANDROID) || defined(PLATFORM_BLACKBERRY)
    gStartTimeSeconds          = 0;
#endif

    gSystemInitCount           = 0;
    gFileBusy                  = 0;
    gSystemCallback            = 0;
    gMemoryTypeFlags           = 0xFFFFFFFF;
    gFileCrit                  = 0;

#ifdef FMOD_SUPPORT_FFT
    gDSPFFT                    = 0;
#endif

#ifdef FMOD_SUPPORT_PROFILE
    gProfile                   = 0;
    gProfileCodec              = 0;
    gProfileChannel            = 0;
    gProfileCpu                = 0;
    gProfileDsp                = 0;
#endif
}


#ifdef FMOD_SUPPORT_FFT
/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT Global::getDSPFFT(DSPFFT **dspfft)
{
    if (!gDSPFFT) /* initialize on first use */
    {
        gDSPFFT = new (FMOD_Memory_AllocType(sizeof(DSPFFT), FMOD_MEMORY_PERSISTENT)) (DSPFFT);

        if (!gDSPFFT)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    *dspfft = gDSPFFT;
    return FMOD_OK;
}
#endif


#ifndef PLATFORM_PS3_SPU
/*
	[DESCRIPTION]

	[PARAMETERS]
 
    [REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT Global::incRef()
{
    gSystemInitCount++;
    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT Global::decRef()
{
    gSystemInitCount--;
    
    if (gSystemInitCount < 0)
    {
        return FMOD_ERR_INTERNAL;
    }

    if (gSystemInitCount == 0)
    {
        FMOD_RESULT result;

#ifdef FMOD_SUPPORT_FFT
        if (gDSPFFT)
        {
            FMOD_Memory_Free(gDSPFFT);
            gDSPFFT = 0;
        }
#endif
        
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "Global::decRef", "Shut down streamer and FMOD_NONBLOCKING and FileSystem thread.\n"));

#ifdef FMOD_SUPPORT_NONBLOCKING
        result = AsyncThread::shutDown();
        if (result != FMOD_OK)
        {
            return result;
        }
#endif

        if (gAsyncCrit)
        {
            FMOD_OS_CriticalSection_Free(gAsyncCrit);
            gAsyncCrit = 0;
        }

        if (SystemI::gSoundListCrit)
        {
            FMOD_OS_CriticalSection_Free(SystemI::gSoundListCrit);
            SystemI::gSoundListCrit = 0;
        }
        
#ifdef FMOD_SUPPORT_PROFILE
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "Global::decRef", "Shut down profiler.\n"));
        if (gProfile)
        {
            /* Note: Profile_Release recursively frees all profile
               objects and sets all the gGlobal profile pointers
               to null. */
            result = FMOD_Profile_Release();
            if (result != FMOD_OK)
            {
                return result;
            }
        }
#endif        

        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "Global::decRef", "Shut down file system.\n"));
        result = File::shutDown();
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    return FMOD_OK;
}
#endif
#endif


}
