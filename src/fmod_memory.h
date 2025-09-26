#ifndef _FMOD_MEMORY_H
#define _FMOD_MEMORY_H

#include "fmod_settings.h"

#ifdef __cplusplus

#ifndef PLATFORM_PS3
extern "C++" /* in case it included inside an extern "C" */
{
#endif

#include "fmod.h"

#include <new>
#include "fmod_os_misc.h"
#include "fmod_debug.h"
#include "fmod_globals.h"

#define FMOD_MEMORY_THREADSAFE
#define FMOD_MEMORY_USEBITS

#include "../lib/dlmalloc/dlmalloc.h"
#define FMOD_MEMORY_DEFAULTBLOCKSIZE  256

namespace FMOD
{
    typedef struct
    {
        int              mSize;
        union
        {
            FMOD_MEMORY_TYPE mType;
            int              mBlockOffset;
        } mBlockSpecific;
    } MemBlockHeader;

    /*
        MemoryPool class.  Does all the memory management work.
    */
    class MemPool
    {
      private:
        unsigned char               *mBitmap;
        unsigned char               *mData;
                                    
        bool                         mCustomPool;
        int                          mSizeBytes;
        int                          mSizeBlocks;
        unsigned int                 mCurrentAllocated;
        unsigned int                 mMaxAllocated;
        unsigned int                 mMaxAllocatedSecondary;
        unsigned int                 mCurrentAllocatedSecondary;
        int                          mFirstFreeBlock;
        FMOD_MEMORY_ALLOCCALLBACK    mAlloc;
        FMOD_MEMORY_REALLOCCALLBACK  mRealloc;
        FMOD_MEMORY_FREECALLBACK     mFree;

        mspace                       mDLMallocSpace;

#ifdef FMOD_MEMORY_THREADSAFE
        FMOD_OS_CRITICALSECTION      *mCrit;
#endif
#ifdef FMOD_DEBUG
        int                          mAllocCount;
#endif
        inline int               findFreeBlocks(int offset, int to, int numblocks);

      public:

        void                     set(int blockoffset, int value, int numblocks);
        int                      mBlockSize;

        MemPool();
        ~MemPool();
     
        FMOD_RESULT     init      (void *poolmem, int poolsize, int blocksize);
        FMOD_RESULT     initCustom(void *poolmem, int poolsize, int blocksize);
        void            close();

        void           *alloc  (int len,             const char *file = "", const int line = 0, FMOD_MEMORY_TYPE type = FMOD_MEMORY_NORMAL, bool clear = false);
        void           *calloc (int len,             const char *file = "", const int line = 0, FMOD_MEMORY_TYPE type = FMOD_MEMORY_NORMAL);
        void           *realloc(void *ptr, int len,  const char *file = "", const int line = 0, FMOD_MEMORY_TYPE type = FMOD_MEMORY_NORMAL);
        void            free   (void *ptr,           const char *file = "", const int line = 0);
        int             getSize(void *ptr,           const char *file = "", const int line = 0);

        inline FMOD_RESULT setCallbacks(FMOD_MEMORY_ALLOCCALLBACK useralloc, FMOD_MEMORY_REALLOCCALLBACK userrealloc, FMOD_MEMORY_FREECALLBACK userfree)
        {
            mAlloc   = useralloc;
            mRealloc = userrealloc;
            mFree    = userfree;

            return FMOD_OK;
        }

        inline unsigned int getCurrentAllocated()   
        { 
            return mCurrentAllocated;
        }
        inline unsigned int getCurrentAllocatedSecondary()
        {
            return mCurrentAllocatedSecondary;
        }

        inline unsigned int     getMaxAllocated()          { return mMaxAllocated; }
        inline unsigned int     getMaxAllocatedSecondary() { return mMaxAllocatedSecondary; }
        inline unsigned char   *getData()                  { return mData; }
        inline int              getSizeBytes()             { return mSizeBytes; }
    };

    /*
        Base class for Memory overriding to access the global memory pool.
    */
    class MemSingleton
    {
        void *mBuffer;
        int   mRefCount;
        
      public:
        
        MemSingleton() : mBuffer(0), mRefCount(0) {}
        ~MemSingleton() { free(); }

        void *alloc(int len, const char *file = "", const int line = 0);
        void  free(const char *file = "", const int line = 0);
        void *getData() { return mBuffer; }
    };

    void * F_CALLBACK Memory_DefaultMalloc(unsigned int size, FMOD_MEMORY_TYPE type, const char *sourcestr);
    void * F_CALLBACK Memory_DefaultRealloc(void *data, unsigned int size, FMOD_MEMORY_TYPE type, const char *sourcestr);
    void   F_CALLBACK Memory_DefaultFree(void *ptr, FMOD_MEMORY_TYPE type, const char *sourcestr);

    /*
        Standard alloc functions.
    */
#ifndef PLATFORM_PS3_SPU

    #define FMOD_Memory_Alloc(_len)             FMOD::gGlobal->gSystemPool->alloc((_len), __FILE__, __LINE__, false)
    #define FMOD_Memory_Calloc(_len)            FMOD::gGlobal->gSystemPool->calloc((_len), __FILE__, __LINE__)
    #define FMOD_Memory_ReAlloc(_ptr, _len)     FMOD::gGlobal->gSystemPool->realloc((_ptr), _len, __FILE__, __LINE__)
    #define FMOD_Memory_Free(_ptr)              FMOD::gGlobal->gSystemPool->free((_ptr), __FILE__, __LINE__)

    #define FMOD_Memory_AllocType(_len, _type)         FMOD::gGlobal->gSystemPool->alloc((_len), __FILE__, __LINE__, _type)
    #define FMOD_Memory_CallocType(_len, _type)        FMOD::gGlobal->gSystemPool->calloc((_len), __FILE__, __LINE__, _type)
    #define FMOD_Memory_ReAllocType(_ptr, _len, _type) FMOD::gGlobal->gSystemPool->realloc((_ptr), _len, __FILE__, __LINE__, _type)
    
    #define FMOD_Object_Alloc(_objtype)            new (FMOD::gGlobal->gSystemPool->alloc(sizeof(_objtype), __FILE__, __LINE__)) (_objtype)
    #define FMOD_Object_Calloc(_objtype)           new (FMOD::gGlobal->gSystemPool->calloc(sizeof(_objtype), __FILE__, __LINE__)) (_objtype)
    #define FMOD_Object_AllocSize(_objtype, _len)  new (FMOD::gGlobal->gSystemPool->alloc((_len) < sizeof(_objtype) ? sizeof(_objtype) : (_len), __FILE__, __LINE__)) (_objtype)
    #define FMOD_Object_CallocSize(_objtype, _len) new (FMOD::gGlobal->gSystemPool->calloc((_len) < sizeof(_objtype) ? sizeof(_objtype) : (_len), __FILE__, __LINE__)) (_objtype)

    #define FMOD_Object_AllocType(_objtype, _memtype) new (FMOD::gGlobal->gSystemPool->alloc(sizeof(_objtype), __FILE__, __LINE__, _memtype)) (_objtype)
    #define FMOD_Object_CallocType(_objtype, _memtype) new (FMOD::gGlobal->gSystemPool->calloc(sizeof(_objtype), __FILE__, __LINE__, _memtype)) (_objtype)

#ifndef PLATFORM_PS3
} /* extern "C++" */
#endif

#else

    #define FMOD_Memory_Alloc(_len)             (0)
    #define FMOD_Memory_Calloc(_len)            (0)
    #define FMOD_Memory_ReAlloc(_ptr, _len)     (0)
    #define FMOD_Memory_Free(_ptr)              (0)
    #define FMOD_Memory_GetSize(_ptr)           (0)
    #define FMOD_Memory_AddCounter(_ptr)        (0)
    #define FMOD_Memory_RemoveCounter(_ptr)     (0)
    #define FMOD_Memory_PauseCounter(_ptr, _p)  (0)

    #define FMOD_Object_Alloc(_type)            (0)
    #define FMOD_Object_Calloc(_type)           (0)
    #define FMOD_Object_AllocSize(_type, _len)  (0)
    #define FMOD_Object_CallocSize(_type, _len) (0)
//    #define FMOD_Object_AllocArray(_type, _num)

#endif


}

#else   /* __cplusplus */

    void *FMOD_Memory_allocC  (int len,             const char *file, const int line);
    void *FMOD_Memory_callocC (int len,             const char *file, const int line);
    void *FMOD_Memory_reallocC(void *ptr, int len,  const char *file, const int line);
    void  FMOD_Memory_freeC   (void *ptr,           const char *file, const int line);

    #define FMOD_Memory_Alloc(_len)             FMOD_Memory_allocC((_len), __FILE__, __LINE__)
    #define FMOD_Memory_Calloc(_len)            FMOD_Memory_callocC((_len), __FILE__, __LINE__)
    #define FMOD_Memory_ReAlloc(_ptr, _len)     FMOD_Memory_reallocC((_ptr), _len, __FILE__, __LINE__)
    #define FMOD_Memory_Free(_ptr)              FMOD_Memory_freeC((_ptr), __FILE__, __LINE__)

#endif  /* __cplusplus */
    

#endif
