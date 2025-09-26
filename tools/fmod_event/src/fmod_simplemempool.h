/*
    fmod_simplemempool.h - Simple memory pool class - only does allocs, not frees
    Copyright (c), Firelight Technologies Pty, Ltd. 2007.
*/

#ifndef __FMOD_SIMPLEMEMPOOL_H__
#define __FMOD_SIMPLEMEMPOOL_H__

#include "fmod_memory.h"
#include "fmod.h"
#include <string.h>

namespace FMOD
{

/*
    These values are not written to FEV, so can be changed at will.
*/
enum TypeID
{
    TYPEID_VOID,
    TYPEID_CHAR,
    TYPEID_EVENTPROJECTI,
    TYPEID_EVENTI,
    TYPEID_EVENTENVELOPEPOINT_PTR,
    TYPEID_EVENTSOUND,
    TYPEID_EVENTSOUNDDEF,
    TYPEID_EVENTLAYER,
    TYPEID_EVENTENVELOPE,
    TYPEID_EVENTENVELOPEDEF,
    TYPEID_EVENTPARAMETERI,
    TYPEID_EVENTPARAMETERDEF,
    TYPEID_EVENTDATA_PARENT,
    TYPEID_EVENTDATA_INSTANCE,
    TYPEID_EVENTIMPLCOMPLEX,
    TYPEID_EVENTIMPLSIMPLE,
    TYPEID_FMOD_GUID,
    TYPEID_MAX
};

// the unspecialised version of this template shouldn't be used
template<typename T> struct TypeInfo;

template<class T> class IndexPointer;

class EventI;
class EventProjectI;
class EventEnvelopePoint;
class EventSound;
class EventSoundDef;
class EventLayer;
class EventEnvelope;
class EventEnvelopeDef;
class EventParameterI;
class EventParameterDef;
class EventData_Parent;
class EventData_Instance;
class EventImplComplex;
class EventImplSimple;

template<> struct TypeInfo<void> { enum { ID = TYPEID_VOID }; };
template<> struct TypeInfo<char> { enum { ID = TYPEID_CHAR }; };
template<> struct TypeInfo<EventProjectI> { enum { ID = TYPEID_EVENTPROJECTI }; };
template<> struct TypeInfo<EventI> { enum { ID = TYPEID_EVENTI }; };
template<> struct TypeInfo<IndexPointer<EventEnvelopePoint> > { enum { ID = TYPEID_EVENTENVELOPEPOINT_PTR }; };
template<> struct TypeInfo<EventSound> { enum { ID = TYPEID_EVENTSOUND }; };
template<> struct TypeInfo<EventSoundDef> { enum { ID = TYPEID_EVENTSOUNDDEF }; };
template<> struct TypeInfo<EventLayer> { enum { ID = TYPEID_EVENTLAYER }; };
template<> struct TypeInfo<EventEnvelope> { enum { ID = TYPEID_EVENTENVELOPE }; };
template<> struct TypeInfo<EventEnvelopeDef> { enum { ID = TYPEID_EVENTENVELOPEDEF }; };
template<> struct TypeInfo<EventParameterI> { enum { ID = TYPEID_EVENTPARAMETERI }; };
template<> struct TypeInfo<EventParameterDef> { enum { ID = TYPEID_EVENTPARAMETERDEF }; };
template<> struct TypeInfo<EventData_Parent> { enum { ID = TYPEID_EVENTDATA_PARENT }; };
template<> struct TypeInfo<EventData_Instance> { enum { ID = TYPEID_EVENTDATA_INSTANCE }; };
template<> struct TypeInfo<EventImplComplex> { enum { ID = TYPEID_EVENTIMPLCOMPLEX }; };
template<> struct TypeInfo<EventImplSimple> { enum { ID = TYPEID_EVENTIMPLSIMPLE }; };
template<> struct TypeInfo<FMOD_GUID> { enum { ID = TYPEID_FMOD_GUID }; };

class EventMemPool
{
public:
    // dummy is here so broken VC6 can deduce the template argument
    template <typename T>
    T* construct( T* dummy, const char *file = "", const int line = 0 )
    {
        T* temp = 0;
        if(this)
        {
            temp = (T*)alloc( sizeof(T), (TypeID)TypeInfo<T>::ID, file, line );
        }
        else
        {
            temp = (T*)FMOD::gGlobal->gSystemPool->alloc(sizeof(T), file, line);
        }

        if(temp)
        {
            new (temp) T;
        }

        return temp;
    }

    // dummy is here so broken VC6 can deduce the template argument
    template <typename T>
    T* constructArray( T* dummy, int count, const char *file = "", const int line = 0 )
    {
        T* temp = 0;
        if(this)
        {
            temp = (T*)allocArray( sizeof(T), count, (TypeID)TypeInfo<T>::ID, file, line );
        }
        else
        {
            temp = (T*)FMOD::gGlobal->gSystemPool->alloc(sizeof(T) * count, file, line);
        }

        if(temp)
        {
            for (int i = 0; i < count; ++i)
            {
                new (temp + i) T;
            }
        }

        return temp;
    }

#ifdef PLATFORM_WINDOWS
    // VC6 needs the template function to be defined inside the class
    // the standard-compliant definition for non-MS compilers is below
    template <>
    char* constructArray<char>( char* dummy, int count, const char *file, const int line )
    {
        char* temp = 0;
        if(this)
        {
            temp = (char*)allocArray( sizeof(char), count, (TypeID)TypeInfo<char>::ID, file, line );
        }
        else
        {
            temp = (char*)FMOD::gGlobal->gSystemPool->alloc(sizeof(char) * count, file, line);
        }

        if(temp)
        {
            FMOD_memset(temp, 0, count);
        }

        return temp;
    }
#endif
        
    void free(void *buf, const char *file = "", const int line = 0)
    {
        if(this)
        {
            freeImpl(buf, file, line);
        }
        else
        {
            FMOD::gGlobal->gSystemPool->free(buf, file, line);
        }
    }

    void release()
    {
        if(this)
        {
            releaseImpl();
        }
    }

    bool supportsType(int type_id)
    {
        if(this)
        {
            return supportsTypeImpl(type_id);
        }
        return false;
    }

protected:
    virtual void* alloc( int sizebytes, TypeID type = TYPEID_VOID, const char *file = "", const int line = 0 ) = 0;
    virtual void* allocArray( int sizebytes, int count, TypeID type = TYPEID_VOID, const char *file = "", const int line = 0 ) = 0;
    virtual void freeImpl( void* buf, const char *file, const int line ) = 0;
    virtual void releaseImpl() = 0;
    virtual bool supportsTypeImpl(int type_id) = 0;
};

#ifndef PLATFORM_WINDOWS
// for non-MS compilers, follow the standard and define the function
// specialisation outside the class (VC6 needs special treatment - see above)
template <>
inline char* EventMemPool::constructArray<char>( char* dummy, int count, const char *file, const int line )
{
    char* temp = 0;
    if(this)
    {
        temp = (char*)allocArray( sizeof(char), count, (TypeID)TypeInfo<char>::ID, file, line );
    }
    else
    {
        temp = (char*)FMOD::gGlobal->gSystemPool->alloc(sizeof(char) * count, file, line);
    }

    if(temp)
    {
        FMOD_memset(temp, 0, count);
    }

    return temp;
}
#endif

template<int Alignment>
class SimpleMemPoolT : public EventMemPool
{
    private :

    int   mSize;
    char *mBuffer;
    char *mNextBlock;

    public :
    enum { BLOCK_ALIGNMENT = Alignment };

    inline SimpleMemPoolT()
    {
        mSize      = 0;
        mBuffer    = 0;
        mNextBlock = 0;
    }

    ~SimpleMemPoolT() {}

    inline bool init(int sizebytes, void *buffer = 0);
    inline void close();
    int size() const { return mSize; }
    inline bool contains(void *ptr) const;
    inline void *alloc(int sizebytes, const char *file = "", const int line = 0);
    inline void *calloc(int sizebytes, const char *file = "", const int line = 0);

    // dummy is here so broken VC6 can deduce the template argument
    template <typename T>
    static int memsize(T* dummy)
    {
        return alignedSize( sizeof(T) );
    }

    static int alignedSize(int size)
    {
        return (size + BLOCK_ALIGNMENT - 1) & ~(BLOCK_ALIGNMENT - 1);
    }

    protected :

    inline void *alloc(int sizebytes, TypeID type = TYPEID_VOID, const char *file = "", const int line = 0);
    void* allocArray( int sizebytes, int count, TypeID type = TYPEID_VOID, const char *file = "", const int line = 0 )
    {
        return alloc( sizebytes * count, type, file, line );
    }
    inline void freeImpl( void* buf, const char *file, const int line );
    inline void releaseImpl();
    bool supportsTypeImpl(int type_id) { return true; }
};

class SimpleMemPool : public SimpleMemPoolT<4> { };

class TypedMemPool : public EventMemPool
{
    public :

    struct TypeTable
    {
        TypeTable()
        { FMOD_memset(mTable, 0, sizeof(mTable)); }

        struct Entry
        {
            int mMax;
            int mCount;
        };

        Entry& operator[](int i) { return mTable[i]; }

    private:
        Entry mTable[TYPEID_MAX];
    };

    TypedMemPool();
    ~TypedMemPool() {}

    /*! Calculates the buffer size based on the object counts in typeTable
        typeTable is expected to remain valid until endAllocation is called
    */
    FMOD_RESULT init(TypeTable* typeTable);
    void endAllocation() { mTypeTable = 0; }

    static int sizeOfType(TypeID type);

    protected :

    void* alloc( int sizebytes, TypeID type = TYPEID_VOID, const char *file = "", const int line = 0 )
    {
        return allocArray( sizebytes, 1, type, file, line );
    }

    void* allocArray( int sizebytes, int count, TypeID type = TYPEID_VOID, const char *file = "", const int line = 0 );

    void freeImpl( void* buf, const char *file, const int line );
    void releaseImpl();
    bool supportsTypeImpl(int type_id);

    private :

    bool typeLimitExceeded(int type_id, int count = 1)
    {
        return (*mTypeTable)[type_id].mCount + count > (*mTypeTable)[type_id].mMax;
    }

    void incrementTypeCount(int type_id, int count = 1)
    {
        (*mTypeTable)[type_id].mCount += count;
    }

    SimpleMemPool mSimplePool;
    SimpleMemPoolT<1> mStringPool;
    TypeTable*    mTypeTable;
};

#define SimpleMemPool_alloc(_mempool, _len)                 static_cast<SimpleMemPool*>(_mempool)->alloc((_len), __FILE__, __LINE__)
#define SimpleMemPool_calloc(_mempool, _len)                static_cast<SimpleMemPool*>(_mempool)->calloc((_len), __FILE__, __LINE__)
#define SimpleMemPool_memsize(_size)                        FMOD::SimpleMemPool::alignedSize(_size)
#define EventMemPool_new(_mempool, _type)                   static_cast<EventMemPool*>(_mempool)->construct(static_cast<_type*>(0), __FILE__, __LINE__)
#define EventMemPool_newArray(_mempool, _type, _count)      static_cast<EventMemPool*>(_mempool)->constructArray(static_cast<_type*>(0), _count, __FILE__, __LINE__)
#define EventMemPool_free(_mempool, _buf)                   static_cast<EventMemPool*>(_mempool)->free((_buf), __FILE__, __LINE__)


template<int Alignment>
bool SimpleMemPoolT<Alignment>::init(int sizebytes, void *buffer)
{
    mSize   = sizebytes;
    mBuffer = (char *)buffer;

    if (!mBuffer)
    {
        mBuffer = (char *)FMOD_Memory_Alloc(sizebytes);
        if (!mBuffer)
        {
            return false;
        }
    }

    mNextBlock = mBuffer;

    return true;
}


template<int Alignment>
void SimpleMemPoolT<Alignment>::close()
{
    if (mBuffer)
    {
        FMOD_Memory_Free(mBuffer);
        mBuffer = 0;
    }
}

template<int Alignment>
bool SimpleMemPoolT<Alignment>::contains(void *ptr) const
{
    return (ptr >= mBuffer && ptr < mBuffer + mSize);
}

template<int Alignment>
void *SimpleMemPoolT<Alignment>::alloc(int sizebytes, const char *file, const int line)
{
    if (this)
    {
        return alloc(sizebytes, TYPEID_VOID, file, line);
    }
    else
    {
        return FMOD_Memory_Alloc(sizebytes);
    }
}


template<int Alignment>
void *SimpleMemPoolT<Alignment>::calloc(int sizebytes, const char *file, const int line)
{
    void *p = 0;

    if (this)
    {
        p = alloc(sizebytes, file, line);
        if (p)
        {
            FMOD_memset(p, 0, sizebytes);
        }
    }
    else
    {
        p = FMOD_Memory_Calloc(sizebytes);
    }

    return p;
}


template<int Alignment>
void *SimpleMemPoolT<Alignment>::alloc(int sizebytes, TypeID, const char *file, const int line)
{
    void *p = 0;

    if (sizebytes)
    {
        sizebytes = alignedSize(sizebytes);

        if ((mNextBlock < (mBuffer + mSize)) && ((mNextBlock + sizebytes) <= (mBuffer + mSize)))
        {
            p = mNextBlock;
            mNextBlock += sizebytes;
        }
        else
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "SimpleMemPool::alloc", "alloc %d bytes failed (called from %s (%d))\n", sizebytes, file, line));
        }
    }

    return p;
}


template<int Alignment>
void SimpleMemPoolT<Alignment>::freeImpl( void* buf, const char *file, const int line )
{
    if(contains(buf))
    {
        // pointer was allocated from within pool; do nothing
    }
    else
    {
        FMOD::gGlobal->gSystemPool->free(buf, file, line);
    }
}


template<int Alignment>
void SimpleMemPoolT<Alignment>::releaseImpl()
{
    close();

    FMOD_Memory_Free(this);
}

}

#endif
