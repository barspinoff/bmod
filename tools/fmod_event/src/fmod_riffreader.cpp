#include "fmod_riffreader.h"
#include "fmod_file.h"

// FIXME this is for SEEK_SET; it seems like there should be a better way
#include <stdio.h>

FMOD_RESULT FMOD::RIFF::ChunkHeader::read(File* file)
{
    // TODO endianness
    CHECK_RESULT(file->read(&m_id, 4, 1));
    CHECK_RESULT(file->read(&m_size, 4, 1));

    CHECK_RESULT(file->tell(&m_data_start));

    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::ChunkHeader::seekToDataEnd(File* file) const
{
    CHECK_RESULT(file->seek(m_data_start + m_size, SEEK_SET));

    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::ChunkHeader::seekToChunkEnd(File* file) const
{
    unsigned int paddedEnd = m_data_start + m_size;

    // chunks are padded to 2-byte boundaries
    paddedEnd = (paddedEnd + 1) & ~1;

    CHECK_RESULT(file->seek(paddedEnd, SEEK_SET));

    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::SimpleListLayout::beginChunk( const ChunkHeader& header,
                                                      ChunkReader** nextReader )
{
    if(mHeaderReader && !mHeaderSeen)
    {
        if(!mHeaderReader->supportsChunk(header))
        {
            return FMOD_ERR_FORMAT;
        }

        *nextReader = mHeaderReader;
        mHeaderSeen = true;
    }
    else
    {
        ChunkReader* reader = 0;
        CHECK_RESULT(findBodyReader(header, &reader));

        if(reader)
        {
            *nextReader = reader;
        }
        else
        {
            *nextReader = SkipChunkReader::instance();
        }
    }

    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::SimpleListLayout::endChunk()
{
    mHeaderSeen = false;
    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::SimpleListLayout::findBodyReader( const ChunkHeader& header,
                                                          ChunkReader** reader ) const
{
    *reader = 0;

    for(LinkedListNode* node = mBodyReaders.getNext(); node != &mBodyReaders;
        node = node->getNext())
    {
        ChunkReader* temp = (ChunkReader*)node;

        if(temp->supportsChunk(header))
        {
            *reader = temp;
            return FMOD_OK;
        }
    }

    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::ListChunkReader::beginChunk( const ChunkHeader& header,
                                                     ChunkReader** nextReader )
{
    if( mCurrentLayout )
    {
        return mCurrentLayout->beginChunk( header, nextReader );
    }

    // all sub-chunks should be handled by a ListTypeReader
    return FMOD_ERR_INTERNAL;
}

FMOD_RESULT FMOD::RIFF::ListChunkReader::read( File* file, const ChunkHeader& header )
{
    if( mCurrentLayout )
    {
        // we've already read the list type, so this is an error
        return FMOD_ERR_INTERNAL;
    }

    // TODO endianness
    int listType;
    CHECK_RESULT(file->read(&listType, 4, 1));

    CHECK_RESULT(findLayout(listType, &mCurrentLayout));

    if(!mCurrentLayout)
    {
        CHECK_RESULT(header.seekToDataEnd(file));
    }

    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::ListChunkReader::endChunk()
{
    CHECK_RESULT(mCurrentLayout->endChunk());

    mCurrentLayout = 0;
    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::ListChunkReader::findLayout( int listType,
                                                     ListChunkLayout** layout ) const
{
    *layout = 0;

    for(LinkedListNode* node = mLayouts.getNext(); node != &mLayouts;
        node = node->getNext())
    {
        ListChunkLayout* temp = (ListChunkLayout*)node;

        if(temp->supportsType(listType))
        {
            *layout = temp;
            return FMOD_OK;
        }
    }

    return FMOD_OK;
}

FMOD_RESULT FMOD::RIFF::readChunks( File* file, ChunkReader* reader )
{
    ChunkHeader header;
    CHECK_RESULT(header.read(file));

    CHECK_RESULT(reader->beginChunk(header, &reader));
    CHECK_RESULT(reader->read(file, header));

    // read any sub-chunks
    unsigned int position;
    CHECK_RESULT(file->tell(&position));

    while(position < header.dataEnd())
    {
        CHECK_RESULT(readChunks(file, reader));
        CHECK_RESULT(file->tell(&position));
    }

    if(position != header.dataEnd())
    {
        return FMOD_ERR_FILE_BAD;
    }

    // skip any padding
    CHECK_RESULT(header.seekToChunkEnd(file));

    CHECK_RESULT(reader->endChunk());

    return FMOD_OK;
}
