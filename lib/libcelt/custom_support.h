#ifndef CUSTOM_SUPPORT_H
#define CUSTOM_SUPPORT_H

#include "../../src/fmod_types.h"
#include "../../src/fmod_memory.h"

#ifdef PLATFORM_PS3_SPU
    #include <spu_printf.h>

    extern char            *gCELTModeMemory;
    extern unsigned int     gCELTMemoryCursor;

    #define fprintf(__stream__, __format__, ...)    (0)
#endif  /* PLATFORM_PS3_SPU */


#define OVERRIDE_CELT_ALLOC
static FMOD_INLINE void *celt_alloc (int size)
{
   /* WARNING: this is not equivalent to malloc(). If you want to use malloc() 
      or your own allocator, YOU NEED TO CLEAR THE MEMORY ALLOCATED. Otherwise
      you will experience strange bugs */

#ifdef PLATFORM_PS3_SPU
    
    void *mem = (void *)(gCELTModeMemory + gCELTMemoryCursor);

    gCELTMemoryCursor += size;

    return mem;

#else

    #ifdef FMOD_CELT_ENCODER
        return calloc(1, size);
    #else
        return FMOD_Memory_Calloc(size);
    #endif

#endif
}


#define OVERRIDE_CELT_ALLOC_SCRATCH
static FMOD_INLINE void *celt_alloc_scratch (int size)
{
   /* Scratch space doesn't need to be cleared */

#ifdef PLATFORM_PS3_SPU
    
    void *mem = (void *)(gCELTModeMemory + gCELTMemoryCursor);

    gCELTMemoryCursor += size;

    return mem;

#else

    #ifdef FMOD_CELT_ENCODER
        return calloc(1, size);
    #else
       return FMOD_Memory_Calloc(size);
    #endif

#endif
}


#define OVERRIDE_CELT_REALLOC
static FMOD_INLINE void *celt_realloc (void *ptr, int size)
{
#ifdef FMOD_CELT_ENCODER
    return realloc(ptr, size);
#else
    return FMOD_Memory_ReAlloc(ptr, size);
#endif
}
#endif


#define OVERRIDE_CELT_FREE
static FMOD_INLINE void celt_free (void *ptr)
{
#ifndef PLATFORM_PS3_SPU

    #ifdef FMOD_CELT_ENCODER
        free(ptr);
    #else
        FMOD_Memory_Free(ptr);
    #endif

#endif
}

#define OVERRIDE_CELT_FREE_SCRATCH
static FMOD_INLINE void celt_free_scratch (void *ptr)
{
#ifdef FMOD_CELT_ENCODER
    free(ptr);
#else
    FMOD_Memory_Free(ptr);
#endif
}

#define OVERRIDE_CELT_COPY
#define CELT_COPY(dst, src, n) (FMOD_memcpy((dst), (src), (n)*sizeof(*(dst)) + 0*((dst)-(src)) ))

#define OVERRIDE_CELT_MEMSET
#define CELT_MEMSET(dst, c, n) (memset((dst), (c), (n)*sizeof(*(dst))))
