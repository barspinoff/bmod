#ifndef _FMOD_BUCKETHASH_H
#define _FMOD_BUCKETHASH_H

#include "fmod_memorytracker.h"
#include "fmod.h"

#include <stdlib.h>

namespace FMOD
{

    class BucketHash
    {
        DECLARE_MEMORYTRACKER

    public:
        BucketHash() : m_hashtable(0), m_size(0), m_keycompare(0), m_hash(0) { }
        ~BucketHash();

        // TODO make data const
        typedef bool (*KeyComparisonFunction)(const void *key, void *data);
        typedef size_t (*HashFunction)(const void *key);

	    FMOD_RESULT init( size_t size, KeyComparisonFunction keycompare,
                          HashFunction hash);
	    FMOD_RESULT release();
        // releases dest and moves this hash into dest, leaving this hash empty
        FMOD_RESULT moveTo(BucketHash *dest);
    	
	    FMOD_RESULT insert( const void *key, void* bucket );
	    void* find( const void *key ) const;

        static size_t hash_uint( const void *key );

    private:
	    void cleanup();

	    void **m_hashtable;
	    size_t m_size;
	    KeyComparisonFunction m_keycompare;
        HashFunction m_hash;
    };

}

#endif //_FMOD_BUCKETHASH_H
