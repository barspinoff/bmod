#ifndef _FMOD_EVENTPROJECTI_H
#define _FMOD_EVENTPROJECTI_H

#ifndef __FMOD_EVENTGROUPI_H__
#include "fmod_eventgroupi.h"
#endif
#ifndef __FMOD_EVENTENVELOPE_H__
#include "fmod_eventenvelope.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif
#ifndef __FMOD_SIMPLEMEMPOOL_H__
#include "fmod_simplemempool.h"
#endif

#define EVENTPROJECT_MAX_LANGUAGES 32

namespace FMOD
{
    class EventMemPool;
    class EventInstancePool;

    class Bundle
    {
        public :

        EventI      **m_event;
        int           m_numevents;
        SoundBank   **m_soundbank;
        int           m_numsoundbanks;
        int         **m_bankentry_array;
        EventGroupI **m_eventgroup;
        int           m_numeventgroups;

        Bundle();

        FMOD_RESULT init(EventI **eventarray, int numevents);
        FMOD_RESULT release();
        FMOD_RESULT duplicate(Bundle **bundle);
    };

    class EventEnvelopePointRepository : public Lookup<EventEnvelopePoint>
    {
    private:
        class Block : public LinkedListNode
        {
        public:
            static FMOD_RESULT create(int count, Block** block)
            {
                int size = sizeof(Block) + sizeof(EventEnvelopePoint) * count;

                Block* temp = (Block*)EventSystem_Memory_Alloc(size);
                if(!temp)
                {
                    return FMOD_ERR_MEMORY;
                }

                new (temp) Block(count, (EventEnvelopePoint*)&temp[1]);

                *block = temp;

                return FMOD_OK;
            }

            FMOD_RESULT release()
            {
                EventSystem_Memory_Free(this);
                return FMOD_OK;
            }

            int count() { return m_count; }
            EventEnvelopePoint* data() { return m_data; }

        private:
            Block(int count, EventEnvelopePoint* data)
                : m_count(count), m_data(data)
            { }

            int m_count;
            EventEnvelopePoint* m_data;
        };

    public:
        enum { DEFAULT_GROW_SIZE = 10 };

        EventEnvelopePointRepository() : m_size(0), m_size_max(0) { }

        FMOD_RESULT close()
        {
            while(m_blocks.getNext() != &m_blocks)
            {
                Block* temp = static_cast<Block*>(m_blocks.getNext());

                temp->removeNode();
                CHECK_RESULT(temp->release());
            }

            return FMOD_OK;
        }

        FMOD_RESULT get(int index, EventEnvelopePoint** point) const
        {
            if(!point)
            {
                return FMOD_ERR_INTERNAL;
            }

            Block* block = NULL;
            int blockoffset = 0;

            CHECK_RESULT(findBlock(index, &block, &blockoffset));

            *point = &block->data()[blockoffset];

            return FMOD_OK;
        }

        FMOD_RESULT append(EventEnvelopePoint** point, int* index = 0)
        {
            if(!point)
            {
                return FMOD_ERR_INTERNAL;
            }

            if(m_size == m_size_max)
            {
                CHECK_RESULT(growInternal(DEFAULT_GROW_SIZE, point));
            }
            else
            {
                Block* block;
                int blockoffset;

                CHECK_RESULT(findBlock(m_size, &block, &blockoffset));

                *point = &block->data()[blockoffset];
            }

            new (*point) EventEnvelopePoint;

            if(index)
            {
                *index = m_size;
            }

            ++m_size;

            return FMOD_OK;
        }

        // grows the repository by count entries
        FMOD_RESULT grow(int count)
        {
            CHECK_RESULT(growInternal(count));

            return FMOD_OK;
        }

    private:
        FMOD_RESULT growInternal(int count, EventEnvelopePoint** blockStart = 0)
        {
            if(count <= 0)
            {
                return FMOD_ERR_INTERNAL;
            }

            Block* block = NULL;
            CHECK_RESULT(Block::create(count, &block));

            block->addBefore(&m_blocks);

            m_size_max += count;

            if(blockStart)
            {
                *blockStart = block->data();
            }

            return FMOD_OK;
        }

        FMOD_RESULT findBlock(int index, Block** block, int* blockoffset) const
        {
            if(index < 0 || !block || !blockoffset)
            {
                return FMOD_ERR_INTERNAL;
            }

            int blockStart = 0;

            for(LinkedListNode* node = m_blocks.getNext(); node != &m_blocks;
                node = node->getNext())
            {
                Block* temp = static_cast<Block*>(node);
                int blockEnd = blockStart + temp->count();

                if(index < blockEnd)
                {
                    *blockoffset = index - blockStart;
                    *block = temp;
                    return FMOD_OK;
                }

                blockStart = blockEnd;
            }

            // index not found
            return FMOD_ERR_INTERNAL;
        }

        LinkedListNode m_blocks;
        int m_size;
        int m_size_max;
    };

    class StringRepository : public Lookup<char>
    {
    public:
        StringRepository() : m_active(false), m_num_strings(0), m_offset_table(0), m_string_data(0), m_memory_block(0) { }

        void setActive(bool active) { m_active = active; }

        FMOD_RESULT init(unsigned int num_strings, char *string_blob)
        {
            if ((num_strings > 0 && !string_blob) ||
                (num_strings == 0 && string_blob))
            {
                return FMOD_ERR_INVALID_PARAM;
            }

            m_num_strings  = num_strings;
            m_memory_block = string_blob;
            m_offset_table = (unsigned int *)string_blob;
            m_string_data  = string_blob + (m_num_strings * sizeof(unsigned int));

            return FMOD_OK;
        }

        FMOD_RESULT close()
        {
            if (m_memory_block)
            {
                FMOD_Memory_Free(m_memory_block);
            }

            return FMOD_OK;
        }

        FMOD_RESULT get(int index, char **string) const
        {
            if (((unsigned int)index >= m_num_strings) || !string)
            {
                return FMOD_ERR_INVALID_PARAM;
            }

            *string = m_string_data + m_offset_table[index];

            return FMOD_OK;
        }

        FMOD_RESULT free(EventMemPool *pool, char *string)
        {
            if (!m_active)
            {
                EventMemPool_free(pool, string);
            }

            return FMOD_OK;
        }

    private:
        bool          m_active;
        unsigned int  m_num_strings;
        unsigned int *m_offset_table;
        char         *m_string_data;
        char         *m_memory_block;
    };

    class EventProjectI : public EventProject, public LinkedListNode, public Lookup<SoundBank>
    {
        DECLARE_MEMORYTRACKER

        private :
        EventEnvelopePointRepository m_envelopepoint_repository;
        StringRepository             m_string_repository;

        public :

        char              *m_name;
        bool               m_hasmusicdata; // FIXME this is temporary
        unsigned int       m_flags;
        LinkedListNode     m_eventgrouphead;
        unsigned int       m_numevents;
        unsigned int       m_numeventgroups;
        EventI           **m_eventtable;
        EventInstancePool *m_instancepool;
        SimpleMemPool     *m_sounddef_pool;
        SoundBank         *m_soundbankmemory;
        int                m_sizeof_soundbankmemory;
        EventGroupI       *m_eventgroupmemory;
        int                m_sizeof_eventgroupmemory;
        SoundDef          *m_sounddefmemory;
        int                m_sizeof_sounddefmemory;
        SoundDefDef       *m_sounddefdefmemory;
        int                m_sizeof_sounddefdefmemory;
        EventSystemI      *m_eventsystem;
        void              *m_userdata;
        LinkedListNode     m_updatetimeparameter_head;
        unsigned int       m_id;
        EventMemPool      *m_mempool;
        LinkedListNode     m_sounddefhead;
        LinkedListNode     m_soundbankhead;
        int                m_numlanguages;
        char              *m_language[EVENTPROJECT_MAX_LANGUAGES];
        int                m_currentlanguage;
        int                m_primarylanguage;
        void              *m_languagebuffer;

        EventProjectI();

        FMOD_RESULT        init                      ();
        FMOD_RESULT        init                      (EventProjectI *that);

        EventI            *getEventPtr               (const char *name);
        EventGroupI       *getGroupPtr               (const char *name);
        EventGroupI       *getGroupPtrFromIDPath     (char *path);
        FMOD_RESULT        createEventTable          (unsigned int numevents, EventGroupI *group);
        FMOD_RESULT        createInstancePool        (unsigned int numinstances);
        void               setId                     (unsigned int p) { m_id = p; }
        unsigned int       getId                     () { return m_id; }
        FMOD_RESULT        addLSDGroup               (EventGroupI **eventgrouparray, int &num_added_groups, EventGroupI *eventgroup, EventI **eventarray, int sizeof_eventarray, int &num_added_events);
        FMOD_RESULT        getSoundDef               (const char *sounddefname, SoundDef **sounddef);
        FMOD_RESULT        releaseSoundDefs          ();
        FMOD_RESULT        dereferenceSoundname      (int fileversion, EventSound *eventsound);
        FMOD_RESULT        dereferenceSoundnames     (int fileversion, EventGroupI *eventgroupi);
        FMOD_RESULT        getSoundbank              (const char *soundbankname, SoundBank **soundbank);
        FMOD_RESULT        get                       (int index, SoundBank **soundbank) const { return getSoundbankByIndex(index, soundbank); }
        FMOD_RESULT        getSoundbankByIndex       (const unsigned int index, SoundBank **soundbank) const;
        FMOD_RESULT        releaseSoundBanks         ();
        EventEnvelopePointRepository& pointRepository()  { return m_envelopepoint_repository; } 
        StringRepository&             stringRepository() { return m_string_repository; } 

        FMOD_RESULT        accept                    ( EventDataVisitor* visitor ) { return visitor->visitEventProjectI( this ); }
        FMOD_RESULT        getLanguageIndex          (const char *language, int *index);

        virtual FMOD_RESULT F_API release            ();
        virtual FMOD_RESULT F_API getInfo            (FMOD_EVENT_PROJECTINFO *info);
        virtual FMOD_RESULT F_API getGroup           (const char *name, bool cacheevents, EventGroup **group);
        virtual FMOD_RESULT F_API getGroupByIndex    (int index, bool cacheevents, EventGroup **group);
        virtual FMOD_RESULT F_API getNumGroups       (int *numgroups);
        virtual FMOD_RESULT F_API getEvent           (const char *name, FMOD_EVENT_MODE mode, Event **event);
        virtual FMOD_RESULT F_API getEventByProjectID(unsigned int projectid, FMOD_EVENT_MODE mode, Event **event);
        virtual FMOD_RESULT F_API getNumEvents       (int *numevents);
        virtual FMOD_RESULT F_API loadSampleData     (int *eventid_array, int sizeof_eventid_array, char **groupname_array, int sizeof_groupname_array, FMOD_EVENT_MODE eventmode);
        virtual FMOD_RESULT F_API stopAllEvents      (bool immediate = false);
        virtual FMOD_RESULT F_API cancelAllLoads     ();
        virtual FMOD_RESULT F_API setUserData        (void *userdata);
        virtual FMOD_RESULT F_API getUserData        (void **userdata);

        virtual FMOD_RESULT F_API getMemoryInfo      (unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);
    };
}

#endif
