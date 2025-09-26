/*
    fmod_riffreader.h - Tools for reading RIFF file formats
    Copyright (c), Firelight Technologies Pty, Ltd. 2010-2011.
*/

#ifndef FMOD_RIFFREADER_H
#define FMOD_RIFFREADER_H

#include "fmod.h"
#include "fmod_types.h"
#include "fmod_linkedlist.h"

namespace FMOD
{

class File;

namespace RIFF
{
    enum
    {
        CHUNKID_RIFF                     = FMOD_SWAPENDIAN_DWORD('RIFF'),

        FORMID_FEV                       = FMOD_SWAPENDIAN_DWORD('FEV '),

        CHUNKID_LIST                     = FMOD_SWAPENDIAN_DWORD('LIST'),
        CHUNKID_LEGACY_DATA              = FMOD_SWAPENDIAN_DWORD('LGCY'),
        CHUNKID_FORMAT_INFO              = FMOD_SWAPENDIAN_DWORD('FMT '),
        CHUNKID_OBJECT_COUNT_TABLE       = FMOD_SWAPENDIAN_DWORD('OBCT'),
        CHUNKID_PROPERTIES               = FMOD_SWAPENDIAN_DWORD('PROP'),
        CHUNKID_ENVELOPEPOINT_REPOSITORY = FMOD_SWAPENDIAN_DWORD('EPRP'),
        CHUNKID_STRING_REPOSITORY        = FMOD_SWAPENDIAN_DWORD('STRR'),
        CHUNKID_LANGUAGES                = FMOD_SWAPENDIAN_DWORD('LANG'),

        LISTID_PROJECT                   = FMOD_SWAPENDIAN_DWORD('PROJ')
    };

    typedef unsigned int CHUNK_ID;
    typedef unsigned int CHUNK_SIZE;

    class ChunkHeader
    {
    public:
        ChunkHeader() : m_id(0), m_size(0), m_data_start(0) {}

        FMOD_RESULT read(File* file);
        FMOD_RESULT seekToDataEnd(File* file) const;
        FMOD_RESULT seekToChunkEnd(File* file) const;

        CHUNK_ID id() const { return m_id; }
        CHUNK_SIZE size() const { return m_size; }
        unsigned int dataEnd() const { return m_data_start + m_size; }

    private:
        CHUNK_ID m_id;
        CHUNK_SIZE m_size;
        unsigned int m_data_start;
    };

    class Consumable
    {
    public:
        Consumable() : mConsumed(false) { }

        FMOD_RESULT consume()
        {
            if(!mConsumed)
            {
                mConsumed = true;
                return FMOD_OK;
            }
            else
            {
                return FMOD_ERR_INTERNAL;
            }
        }

    private:
        bool mConsumed;
    };

    class ChunkReader : public LinkedListNode, public Consumable
    {
    public:
        virtual bool supportsChunk( const ChunkHeader& header ) = 0;
        virtual FMOD_RESULT beginChunk( const ChunkHeader& header,
                                        ChunkReader** nextReader ) = 0;
        virtual FMOD_RESULT read( File* file, const ChunkHeader& header ) = 0;
        virtual FMOD_RESULT endChunk() = 0;
    };

    class AtomicChunkReader : public ChunkReader
    {
    public:
        // ChunkReader functions
        FMOD_RESULT beginChunk( const ChunkHeader& header, ChunkReader** nextReader )
        {
            return FMOD_ERR_INTERNAL;
        }

        FMOD_RESULT endChunk()
        {
            return FMOD_OK;
        }
    };

    class SkipChunkReader : public AtomicChunkReader
    {
    public:
        static SkipChunkReader* instance()
        {
            static SkipChunkReader sInstance;
            return &sInstance;
        }

        // ChunkReader functions
        bool supportsChunk( const ChunkHeader& header ) { return true; }

        FMOD_RESULT read( File* file, const ChunkHeader& header )
        {
            CHECK_RESULT(header.seekToDataEnd(file)); // FIXME seek to data end, not chunk end
            return FMOD_OK;
        }

    private:
        SkipChunkReader() { }
    };

    class ListChunkLayout : public LinkedListNode, public Consumable
    {
    public:
        virtual bool supportsType( int listType ) const = 0;
        virtual FMOD_RESULT beginChunk( const ChunkHeader& header, ChunkReader** nextReader ) = 0;
        virtual FMOD_RESULT endChunk() = 0;
    };

    class SimpleListLayout : public ListChunkLayout
    {
    public:
        SimpleListLayout(int listType)
            : mListType(listType), mHeaderSeen(false), mHeaderReader(0)
        { }

        void setHeaderReader( ChunkReader* reader ) { mHeaderReader = reader; }
        void addBodyReader( ChunkReader* reader ) { reader->addBefore(&mBodyReaders); }

        // ListChunkLayout functions
        bool supportsType( int listType ) const { return listType == mListType; }
        FMOD_RESULT beginChunk( const ChunkHeader& header, ChunkReader** nextReader );
        FMOD_RESULT endChunk();

    private:
        FMOD_RESULT findBodyReader( const ChunkHeader& header, ChunkReader** reader ) const;

        int mListType;
        bool mHeaderSeen;
        ChunkReader* mHeaderReader;
        LinkedListNode mBodyReaders; // holds ChunkReader objects
    };

    class ListChunkReader : public ChunkReader
    {
    public:
        ListChunkReader() : mCurrentLayout(0) { }

        void addLayout( ListChunkLayout* layout ) { layout->addBefore(&mLayouts); }

        // ChunkReader functions
        bool supportsChunk( const ChunkHeader& header )
        {
            return header.id() == CHUNKID_LIST;
        }

        FMOD_RESULT beginChunk( const ChunkHeader& header, ChunkReader** nextReader );
        FMOD_RESULT read( File* file, const ChunkHeader& header );
        FMOD_RESULT endChunk();

    private:
        FMOD_RESULT findLayout( int listType, ListChunkLayout** layout ) const;
        ListChunkLayout* mCurrentLayout;
        LinkedListNode mLayouts; // holds ListChunkLayout objects
    };

    FMOD_RESULT readChunks( File* file, ChunkReader* reader );
}

}

#endif // FMOD_RIFFREADER_H
