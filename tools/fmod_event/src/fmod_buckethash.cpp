#include "fmod_buckethash.h"

#include "fmod_eventi.h"

namespace FMOD
{

BucketHash::~BucketHash()
{
    cleanup();
}

FMOD_RESULT BucketHash::init( size_t size, KeyComparisonFunction keycompare,
                              HashFunction hash)
{
    if(size == 0)
    {
        m_hashtable = 0;
        return FMOD_OK;
    }

    const float LOAD_FACTOR = 0.7f;

	m_size = static_cast<unsigned int>(size / LOAD_FACTOR);
	m_keycompare = keycompare;
    m_hash = hash;

	m_hashtable = (void**)EventSystem_Memory_Calloc(static_cast<unsigned int>(m_size*sizeof(void*)));
    if(!m_hashtable)
    {
        return FMOD_ERR_MEMORY;
    }

	return FMOD_OK;
}

FMOD_RESULT BucketHash::release()
{
    cleanup();

    EventSystem_Memory_Free(this);

    return FMOD_OK;
}

void BucketHash::cleanup()
{
    if(m_hashtable)
    {
        EventSystem_Memory_Free(m_hashtable);
        m_hashtable = 0;
    }
}

// this should be removed if BucketHash is ever refactored to use the
// Counted Body idiom:
// http://users.rcn.com/jcoplien/Patterns/C++Idioms/EuroPLoP98.html#CountedBody
FMOD_RESULT BucketHash::moveTo(BucketHash *dest)
{
    dest->cleanup();

    *dest = *this;

    *this = BucketHash();

    return FMOD_OK;
}

FMOD_RESULT BucketHash::insert( const void *key, void* bucket )
{
    if(!m_hashtable)
    {
        return FMOD_ERR_INTERNAL;
    }

	size_t hashindex = m_hash(key) % m_size;
	size_t index = hashindex;
	
	do
	{
		if(!m_hashtable[index])
		{
			m_hashtable[index] = bucket;
			return FMOD_OK;
		}
		
		++index %= m_size;
	}
	while(index != hashindex);
	
	return FMOD_ERR_INTERNAL;
}

void* BucketHash::find( const void *key ) const
{
    if(!m_hashtable)
    {
        return 0;
    }

    size_t hashindex = m_hash(key) % m_size;
	size_t index = hashindex;
	
	do
	{
		void *bucket = m_hashtable[index];
		if(!bucket)
		{
			return 0;
		}
		
		if(m_keycompare(key, bucket))
		{
			return bucket;
		}
		
		++index %= m_size;
	}
	while(index != hashindex);
	
	return 0;
}

size_t BucketHash::hash_uint( const void *key )
{
	return *static_cast<const unsigned int *>(key);
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT BucketHash::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_FEV, (unsigned int)(m_size * sizeof(void*)));

    return FMOD_OK;
}

#endif

}
