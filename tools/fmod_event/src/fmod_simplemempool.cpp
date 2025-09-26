/*
    fmod_simplemempool.cpp - Simple memory pool class - only does allocs, not frees
    Copyright (c), Firelight Technologies Pty, Ltd. 2007.
*/

#include "fmod_simplemempool.h"
#include "fmod_autocleanup.h"
#include "fmod_memory.h"
#include "fmod_string.h"
#include "string.h"

#include "fmod_eventprojecti.h"
#include "fmod_eventenvelope.h"
#include "fmod_eventsound.h"
#include "fmod_eventimpl_complex.h"
#include "fmod_eventimpl_simple.h"
#include "fmod_eventparameteri.h"
#include "fmod_eventlayer.h"

namespace FMOD
{


TypedMemPool::TypedMemPool()
{
    mTypeTable = 0;
}


int TypedMemPool::sizeOfType(TypeID type)
{
    switch(type)
    {
    case TYPEID_EVENTPROJECTI: return SimpleMemPool::memsize(static_cast<EventProjectI*>(0));
    case TYPEID_EVENTI: return SimpleMemPool::memsize(static_cast<EventI*>(0));
    case TYPEID_EVENTENVELOPEPOINT_PTR: return SimpleMemPool::memsize(static_cast<IndexPointer<EventEnvelopePoint>*>(0));
    case TYPEID_EVENTSOUND: return SimpleMemPool::memsize(static_cast<EventSound*>(0));
    case TYPEID_EVENTSOUNDDEF: return SimpleMemPool::memsize(static_cast<EventSoundDef*>(0));
    case TYPEID_EVENTLAYER : return SimpleMemPool::memsize(static_cast<EventLayer*>(0));
    case TYPEID_EVENTENVELOPE :  return SimpleMemPool::memsize(static_cast<EventEnvelope*>(0));
    case TYPEID_EVENTENVELOPEDEF : return SimpleMemPool::memsize(static_cast<EventEnvelopeDef*>(0));
    case TYPEID_EVENTPARAMETERI : return SimpleMemPool::memsize(static_cast<EventParameterI*>(0));
    case TYPEID_EVENTPARAMETERDEF: return SimpleMemPool::memsize(static_cast<EventParameterDef*>(0));
    case TYPEID_EVENTDATA_PARENT : return SimpleMemPool::memsize(static_cast<EventData_Parent*>(0));
    case TYPEID_EVENTDATA_INSTANCE : return SimpleMemPool::memsize(static_cast<EventData_Instance*>(0));
    case TYPEID_EVENTIMPLCOMPLEX : return SimpleMemPool::memsize(static_cast<EventImplComplex*>(0));
    case TYPEID_EVENTIMPLSIMPLE : return SimpleMemPool::memsize(static_cast<EventImplSimple*>(0));
    case TYPEID_FMOD_GUID : return SimpleMemPool::memsize(static_cast<FMOD_GUID*>(0));

    case TYPEID_VOID:
    default: 
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "TypedMemPool::sizeOfType", "invalid type ID: %d\n", type));
        return -1;
    }
}

FMOD_RESULT TypedMemPool::init(TypedMemPool::TypeTable* typeTable)
{
    mTypeTable = typeTable;

    int bufferSize = 0;

    for(int i = 0; i < TYPEID_MAX; ++i)
    {
        // strings are held separately in mStringPool
        if(i != TYPEID_CHAR)
        {
            bufferSize += sizeOfType((TypeID)i) * (*mTypeTable)[i].mMax;
        }
    }

    if(!mSimplePool.init(bufferSize))
    {
        return FMOD_ERR_MEMORY;
    }

    AutoClose<SimpleMemPool> poolCleanup(&mSimplePool);

    bufferSize = (*mTypeTable)[TYPEID_CHAR].mMax;
    if(bufferSize > 0)
    {
        if(!mStringPool.init(bufferSize))
        {
            return FMOD_ERR_MEMORY;
        }
    }

    poolCleanup.releasePtr();

    return FMOD_OK;
}


void* TypedMemPool::allocArray( int sizebytes, int count, TypeID type, const char *file, const int line )
{
    if (!mTypeTable)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "TypedMemPool::allocArray", "pool uninitialised or allocation ended\n"));
        return 0;
    }

    if (count <= 0)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "TypedMemPool::allocArray", "invalid count: %d\n", count));
        return 0;
    }

    void* temp = 0;
    int blocksize = sizebytes * count;

    if(supportsType(type))
    {
        if(!typeLimitExceeded(type, count))
        {
            incrementTypeCount(type, count);
            if(type == TYPEID_CHAR)
            {
                temp = mStringPool.alloc(blocksize, file, line);
            }
            else
            {
                temp = mSimplePool.alloc(blocksize, file, line);
            }
        }
        else
        {
            // error: tried to exceed limit for this type
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
                  "TypedMemPool::allocArray",
                  "allocating %d blocks would exceed limit for type %d (max = %d, current = %d)\n",
                  count, type, (*mTypeTable)[type].mMax, (*mTypeTable)[type].mCount));
            return 0;
        }
    }
    else
    {
        temp = FMOD::gGlobal->gSystemPool->alloc(blocksize, file, line);
    }

    return temp;
}

void TypedMemPool::freeImpl( void* buf, const char *file, const int line )
{
    if(mStringPool.contains(buf))
    {
        mStringPool.free(buf);
    }
    else
    {
        mSimplePool.free(buf);
    }
}

void TypedMemPool::releaseImpl()
{
    mSimplePool.close();
    mStringPool.close();

    FMOD_Memory_Free(this);
}

bool TypedMemPool::supportsTypeImpl(int type_id)
{
    if(type_id < 0 || type_id >= TYPEID_MAX)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__,
              "TypedMemPool::supportsTypeImpl", "invalid type ID: %d\n", type_id));
        return false;
    }

    if(mTypeTable)
    {
        return (*mTypeTable)[type_id].mMax > 0;
    }
    else
    {
        return false;
    }
}

#ifdef PLATFORM_WINDOWS
// disable bogus warning on VC6:
//     "template-class specialization 'SimpleMemPoolT<4>' is already instantiated"
#pragma warning(push)
#pragma warning(disable: 4660)
#endif

template class SimpleMemPoolT<4>; // for SimpleMemPool

#ifdef PLATFORM_WINDOWS
#pragma warning(pop)
#endif

}
