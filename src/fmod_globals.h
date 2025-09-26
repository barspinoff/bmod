#ifndef _FMOD_GLOBALS_H
#define _FMOD_GLOBALS_H

#include "fmod_settings.h"

#include "fmod_debug.h"
#include "fmod_types.h"
#include "fmod.h"
#include "fmod_linkedlist.h"
#include "fmod_os_misc.h"

#ifdef FMOD_SUPPORT_DLMALLOC
    #include "../lib/dlmalloc/dlmalloc.h"
#endif

namespace FMOD
{
    class SystemI;
	class MemPool;
    class DSPFFT;
#ifdef FMOD_SUPPORT_PROFILE
    class Profile;
    class ProfileCodec;
    class ProfileChannel;
    class ProfileCpu;
    class ProfileDsp;
#endif

    class Global
    {
        public :

        void init();
        Global() { init(); }

        FMOD_RESULT              incRef();
        FMOD_RESULT              decRef();

#ifdef FMOD_SUPPORT_FFT
        FMOD_RESULT              getDSPFFT(DSPFFT **dspfft);
#endif

#ifndef PLATFORM_PS3_SPU
        SystemI                 *gSystemHead;
        MemPool                 *gSystemPool;
#endif
                                
#ifdef FMOD_DEBUG               
        FMOD_DEBUGLEVEL          gDebugLevel;
        FMOD_DEBUGMODE           gDebugMode;
        char                     gDebugFilename[256];
        bool                     gDebugFirstTime;
#endif                          

#if (defined(PLATFORM_MAC) || defined(PLATFORM_LINUX) || defined(PLATFORM_IPHONE) || defined(PLATFORM_ANDROID) || \
     defined(PLATFORM_NATIVE_CLIENT) || defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_ORBIS))
        unsigned int             gStartTimeSeconds;         // Common time offset that can be used by event system and low level os time functions 
#endif

        int                      gFileBusy;
        FMOD_SYSTEM_CALLBACK     gSystemCallback;
        FMOD_MEMORY_TYPE         gMemoryTypeFlags;
        
        LinkedListNode           gFileThreadHead;
        FMOD_OS_CRITICALSECTION *gFileCrit;

        FMOD_OS_CRITICALSECTION *gAsyncCrit;

#ifdef FMOD_SUPPORT_DLMALLOC
        struct malloc_params     gDLMalloc_mparams;
#endif

#ifdef FMOD_SUPPORT_PROFILE
        Profile              *gProfile;
        ProfileCodec         *gProfileCodec;
        ProfileChannel       *gProfileChannel;
        ProfileCpu           *gProfileCpu;
        ProfileDsp           *gProfileDsp;
#endif
        
        int                   gRandomValue;
    };

    extern Global *gGlobal;
}

#endif
