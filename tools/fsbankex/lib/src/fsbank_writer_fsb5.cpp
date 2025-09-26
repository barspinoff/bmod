#include "fsbank_writer_fsb5.h"
#include "fsbank_rawsound.h"
#include "fsbank_system.h"
#include "fsbank_file.h"
#include "fsbank_misc.h"
#include "fsbank_logmanager.h"
#include "fsbank_platform_compat.h"
#include "fmod_autocleanup.h"
#include "fmod_stringw.h"
#include <assert.h>

namespace FSBANK
{

FSBANK_RESULT WriterFSB5::init()
{
    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::release()
{
    FMOD_Memory_Free(this);
    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::execute(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, const char *encryptKey, const char *outputFileName)
{
    if (subSoundSources == NULL || numSubSoundSources == 0 || outputFileName == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }

    mSubSoundSources = subSoundSources;
    mNumSubSoundSources = numSubSoundSources;
    mFSBFile = NULL;
    mGUIDHash.init();

    FMOD_SOUND_FORMAT dataFormat = FMOD_SOUND_FORMAT_NONE;
    unsigned int dataFormatVersion = 0;
    FSBANK_RESULT fbResult = validateSubSounds(&dataFormat, &dataFormatVersion);
    FSBANK_ERRCHECK(fbResult);
    
    bool unicode = FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_UNICODE);
        
    fbResult = File::createFile(outputFileName, false, unicode, &mFSBFile);
    FMOD::AutoReleaseClear<File *> autoFSBFile(&mFSBFile);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFSBFile->seek(sizeof(FMOD::FSB5_HEADER));
    FSBANK_ERRCHECK(fbResult);
    
    unsigned int headerChunkSize = 0;
    fbResult = writeSubSoundBlock(&headerChunkSize);
    FSBANK_ERRCHECK(fbResult);

    bool writeNames = (mSubSoundSources[0].buildFlags & FSBANK_BUILD_FSB5_DONTWRITENAMES) == 0;
    unsigned int namesChunkSize = 0;

    if (writeNames)
    {
        fbResult = writeNamesBlock(&namesChunkSize, unicode);
        FSBANK_ERRCHECK(fbResult);
    }

    // Align the data chunk start by padding the headers
    unsigned int paddedBytes = 0;
    fbResult = alignWritePosition(mFSBFile, &paddedBytes);
    FSBANK_ERRCHECK(fbResult);

    (writeNames ? namesChunkSize : headerChunkSize) += paddedBytes;

    unsigned int dataChunkSize = 0;
    fbResult = writeAudioDataBlock(&dataChunkSize);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFSBFile->seek(0);
    FSBANK_ERRCHECK(fbResult);

    fbResult = writeFSBHeader(dataFormat, dataFormatVersion, headerChunkSize, namesChunkSize, dataChunkSize, unicode);
    FSBANK_ERRCHECK(fbResult);

    bool useEncryption = (encryptKey != NULL) && (FMOD_strlen(encryptKey) > 0);
    if (useEncryption)
    {
        fbResult = mFSBFile->encryptAll(encryptKey);
        FSBANK_ERRCHECK(fbResult);
    }

    bool createIncludeHeader = FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_CREATEINCLUDEHEADER);
    if (createIncludeHeader)
    {
        fbResult = writeIncludeHeader(outputFileName, unicode);
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::writeFSBHeader(FMOD_SOUND_FORMAT dataFormat, unsigned int dataFormatVersion, unsigned int headerChunkSize, unsigned int namesChunkSize, unsigned int dataChunkSize, bool unicode)
{
    FMOD::FSB5_HEADER fsbHeader = {0};
    fsbHeader.id[0] = 'F';
    fsbHeader.id[1] = 'S';
    fsbHeader.id[2] = 'B';
    fsbHeader.id[3] = '5';
    fsbHeader.subVersion = FMOD::FSB_SUBVERSION;
    fsbHeader.numSubSounds = mNumSubSoundSources;
    fsbHeader.headerChunkSizeBytes = headerChunkSize;
    fsbHeader.namesChunkSizeBytes = namesChunkSize;
    fsbHeader.dataChunkSizeBytes = dataChunkSize;
    fsbHeader.dataFormat = dataFormat;
    fsbHeader.dataFormatVersion = dataFormatVersion;

    bool isBigEndian = mSubSoundSources[0].format == FSBANK_FORMAT_PCM_BIGENDIAN;
    bool dontInterleave = (mSubSoundSources[0].buildFlags & FSBANK_BUILD_DONTINTERLEAVE) != 0;
    bool useGUID = (mSubSoundSources[0].buildFlags & FSBANK_BUILD_NOGUID) == 0;
    FSBANK_RESULT fbResult;

    fsbHeader.mode |= isBigEndian ? FMOD::FSB_BIGENDIANPCM : 0;
    fsbHeader.mode |= dontInterleave ? FMOD::FSB_NOTINTERLEAVED : 0;
    
    if (useGUID)
    {
        mGUIDHash.update(&fsbHeader, sizeof(fsbHeader));

        fbResult = generateCompatibilityHash(mSubSoundSources, mNumSubSoundSources, &fsbHeader.compatibilityHash, unicode);
        FSBANK_ERRCHECK(fbResult);

        unsigned char hashDigest[16] = {0};
        mGUIDHash.final(hashDigest);

        FMOD_memcpy(&fsbHeader.guid, hashDigest, sizeof(fsbHeader.guid));
    }

    fbResult = mFSBFile->write(&fsbHeader, sizeof(fsbHeader));
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::writeSubSoundBlock(unsigned int *bytesWritten)
{
    unsigned int currentDataOffset = 0;

    for (unsigned int index = 0; index < mNumSubSoundSources; index++)
    {
        CacheFile *cacheFile = NULL;
        FSBANK_RESULT fbResult = CacheFile::aquireCache(&mSubSoundSources[index], true, &cacheFile);
        FMOD::AutoRelease<CacheFile> autoCacheFile(cacheFile);
        FSBANK_ERRCHECK(fbResult);

        bool requiredMetadata[FMOD::FSB_METADATA_MAX];
        fbResult = determineRequiredMetadata(cacheFile, index, requiredMetadata);
        FSBANK_ERRCHECK(fbResult);

        bool writeMetadata = false;
        for (unsigned int i = 0; i < FMOD::FSB_METADATA_MAX && !writeMetadata; i++)
        {
            writeMetadata = writeMetadata || requiredMetadata[i];
        }

        unsigned int headerBytes = 0;
        fbResult = writeSubSoundHeader(cacheFile, currentDataOffset, writeMetadata, &headerBytes);
        FSBANK_ERRCHECK(fbResult);

        unsigned int metadataBytes = 0;
        if (writeMetadata)
        {
            fbResult = writeSubSoundMetadata(cacheFile, index, requiredMetadata, &metadataBytes);
            FSBANK_ERRCHECK(fbResult);
        }

        *bytesWritten += headerBytes + metadataBytes;
        currentDataOffset += ((cacheFile->getEncodedLengthBytes() + (SAMPLE_DATA_ALIGN - 1)) / SAMPLE_DATA_ALIGN);

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::writeSubSoundHeader(CacheFile *cacheFile, unsigned int dataOffset, bool hasMetadata, unsigned int *bytesWritten)
{
    /* All range checking is done when writing metadata since those values will override these */

    unsigned int channels = 0;
    channelsToBits(cacheFile->getNumChannels(), &channels);

    unsigned int frequency = 0;
    frequencyToBits((unsigned int)cacheFile->getSampleRate(), &frequency);

    FMOD::FSB_SUBSOUND_HEADER header = 0;
    header |= (FMOD_UINT64)(cacheFile->getEncodedLength() & FMOD::FSB_SUBSOUND_LENGTH_MASK)    << FMOD::FSB_SUBSOUND_LENGTH_SHIFT;
    header |= (FMOD_UINT64)(dataOffset                    & FMOD::FSB_SUBSOUND_OFFSET_MASK)    << FMOD::FSB_SUBSOUND_OFFSET_SHIFT;
    header |= (FMOD_UINT64)(channels                      & FMOD::FSB_SUBSOUND_CHANNELS_MASK)  << FMOD::FSB_SUBSOUND_CHANNELS_SHIFT;
    header |= (FMOD_UINT64)(frequency                     & FMOD::FSB_SUBSOUND_FREQUENCY_MASK) << FMOD::FSB_SUBSOUND_FREQUENCY_SHIFT;
    header |= (FMOD_UINT64)(hasMetadata ? 1 : 0           & FMOD::FSB_SUBSOUND_METADATA_MASK)  << FMOD::FSB_SUBSOUND_METADATA_SHIFT;

    FSBANK_RESULT fbResult = mFSBFile->write(&header, sizeof(header));
    FSBANK_ERRCHECK(fbResult);
    mGUIDHash.update(&header, sizeof(header));

    *bytesWritten = sizeof(header);

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::writeSubSoundMetadataHeader(FMOD::FSB_METADATA id, unsigned int length, bool hasMetadata, unsigned int *bytesWritten)
{
    if (length > FMOD::FSB_METADATA_LENGTH_MASK)
    {
        LOG_ERROR_RETURN(FSBANK_ERR_INVALID_PARAM, "Metadata type: %d is too large, maximum size: %d bytes.", id, FMOD::FSB_METADATA_LENGTH_MASK);        
    }

    FMOD::FSB_METADATA_HEADER header = 0;
    header |= (id                  & FMOD::FSB_METADATA_ID_MASK)       << FMOD::FSB_METADATA_ID_SHIFT;
    header |= (length              & FMOD::FSB_METADATA_LENGTH_MASK)   << FMOD::FSB_METADATA_LENGTH_SHIFT;
    header |= (hasMetadata ? 1 : 0 & FMOD::FSB_METADATA_METADATA_MASK) << FMOD::FSB_METADATA_METADATA_SHIFT;

    FSBANK_RESULT fbResult = mFSBFile->write(&header, sizeof(header));
    FSBANK_ERRCHECK(fbResult);
    mGUIDHash.update(&header, sizeof(header));

    *bytesWritten = sizeof(header);

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::writeSubSoundMetadata(CacheFile *cacheFile, unsigned int subSoundIndex, const bool requiredMetadata[FMOD::FSB_METADATA_MAX], unsigned int *bytesWritten)
{
    struct LOOP_POINT_DATA
    {
        unsigned int loopStart;
        unsigned int loopEnd;
    } loopPoints;

    FSBANK_RESULT fbResult = FSBANK_OK;
    unsigned int lengthPCM = 0;
    unsigned char channels = 0;
    unsigned int frequency = 0;
    char speakerMap = 0;

    int unwrittenMetadata = 0;
    for (unsigned int i = 0; i < FMOD::FSB_METADATA_MAX; i++)
    {
        unwrittenMetadata += requiredMetadata[i] ? 1 : 0;
    }

    for (unsigned int chunkType = 0; chunkType < FMOD::FSB_METADATA_MAX; chunkType++)
    {
        const void *chunkData = NULL;
        unsigned int chunkSize = 0;
        unsigned int chunkElementSize = 0;
        unsigned int chunkElementCount = 0;

        if (!requiredMetadata[chunkType])
        {
            continue;   // We don't require this chunk type
        }

        if (chunkType == FMOD::FSB_METADATA_LENGTH)
        {
            lengthPCM = cacheFile->getEncodedLength();

            chunkData = &lengthPCM;
            chunkSize = sizeof(lengthPCM);
        }
        else if (chunkType == FMOD::FSB_METADATA_CHANNELS)
        {
            channels = (char)cacheFile->getNumChannels();

            chunkData = &channels;
            chunkSize = sizeof(channels);
        }
        else if (chunkType == FMOD::FSB_METADATA_FREQUENCY)
        {
            frequency = (unsigned int)cacheFile->getSampleRate();

            chunkData = &frequency;
            chunkSize = sizeof(frequency);
        }
        else if (chunkType == FMOD::FSB_METADATA_LOOPPOINTS)
        {
            loopPoints.loopStart = cacheFile->getLoopStart();
            loopPoints.loopEnd = cacheFile->getLoopEnd();

            chunkData = &loopPoints;
            chunkSize = sizeof(loopPoints);
        }
        else if (chunkType == FMOD::FSB_METADATA_SYNCPOINTS || chunkType == FMOD::FSB_METADATA_SYNCPOINTSNONAMES)
        {
            fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_SYNCPOINT, &chunkData, &chunkElementSize, &chunkElementCount);
            FSBANK_ERRCHECK(fbResult);

            chunkSize = chunkElementSize * chunkElementCount;
        }
        else if (chunkType == FMOD::FSB_METADATA_XMASEEKTABLE)
        {
            fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_XMASEEKTABLE, &chunkData, &chunkElementSize, &chunkElementCount);
            FSBANK_ERRCHECK(fbResult);

            chunkSize = chunkElementSize * chunkElementCount;
        }
        else if (chunkType == FMOD::FSB_METADATA_GCADPCMCONTEXT)
        {
            fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_GCADPCMCONTEXT, &chunkData, &chunkElementSize, &chunkElementCount);
            FSBANK_ERRCHECK(fbResult);

            chunkSize = chunkElementSize * chunkElementCount;
        }
        else if (chunkType == FMOD::FSB_METADATA_SPEAKERMAP)
        {
            FMOD::FSB_SPEAKERMAP fsbSpeakerMap;

            fbResult = fetchSpeakerMap(mSubSoundSources[subSoundIndex].speakerMap, &fsbSpeakerMap);
            FSBANK_ERRCHECK(fbResult);

            speakerMap = (char)fsbSpeakerMap;
            chunkData = &speakerMap;
            chunkSize = sizeof(speakerMap);
        }
        else if (chunkType == FMOD::FSB_METADATA_AT9CONFIGDATA)
        {
            fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_AT9CONFIGDATA, &chunkData, &chunkElementSize, &chunkElementCount);
            FSBANK_ERRCHECK(fbResult);

            chunkSize = chunkElementSize * chunkElementCount;
        }
        else if (chunkType == FMOD::FSB_METADATA_XWMAFORMATDATA)
        {
            fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_XWMAFORMATDATA, &chunkData, &chunkElementSize, &chunkElementCount);
            FSBANK_ERRCHECK(fbResult);

            chunkSize = chunkElementSize * chunkElementCount;
        }
        else if (chunkType == FMOD::FSB_METADATA_VORBISCODECSETUPDATA)
        {
            fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_VORBISCODECSETUPDATA, &chunkData, &chunkElementSize, &chunkElementCount);
            FSBANK_ERRCHECK(fbResult);

            chunkSize = chunkElementSize * chunkElementCount;
        }

        unsigned int metadataHeaderBytes = 0;
        fbResult = writeSubSoundMetadataHeader((FMOD::FSB_METADATA)chunkType, chunkSize, unwrittenMetadata > 1, &metadataHeaderBytes);
        FSBANK_ERRCHECK(fbResult);

        fbResult = mFSBFile->write(chunkData, chunkSize);
        FSBANK_ERRCHECK(fbResult);
        mGUIDHash.update(chunkData, chunkSize);

        *bytesWritten += metadataHeaderBytes + chunkSize;

        unwrittenMetadata--;
    }

    assert(unwrittenMetadata == 0);

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::writeNamesBlock(unsigned int *bytesWritten, bool unicode)
{
    unsigned int offsetTableSize = mNumSubSoundSources * sizeof(unsigned int);
    unsigned int *offsetTable = (unsigned int *)FMOD_alloca(offsetTableSize);

    unsigned int namesStart = 0;
    FSBANK_RESULT fbResult = mFSBFile->tell(&namesStart);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFSBFile->seek(offsetTableSize, SEEK_CUR);
    FSBANK_ERRCHECK(fbResult);

    char stringData[1024 * sizeof(short)] = {0};
    unsigned int currentOffset = offsetTableSize;
    for (unsigned int index = 0; index < mNumSubSoundSources; index++)
    {
        fbResult = extractMergedBaseName(mSubSoundSources[index].fileNames, mSubSoundSources[index].numFileNames, stringData, 1024, unicode);
        FSBANK_ERRCHECK(fbResult);

        if (unicode)
        {
            FMOD_wtoa((short *)stringData);
        }

        unsigned int stringLength = FMOD_strlen(stringData) + 1;

        fbResult = mFSBFile->write(stringData, stringLength);
        FSBANK_ERRCHECK(fbResult);

        offsetTable[index] = currentOffset;
        currentOffset += stringLength;
    }

    unsigned int namesEnd = 0;
    fbResult = mFSBFile->tell(&namesEnd);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFSBFile->seek(namesStart);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFSBFile->write(offsetTable, offsetTableSize);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFSBFile->seek(namesEnd);
    FSBANK_ERRCHECK(fbResult);

    *bytesWritten = namesEnd - namesStart;

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::writeAudioDataBlock(unsigned int *bytesWritten)
{
    for (unsigned int index = 0; index < mNumSubSoundSources; index++)
    {
        CacheFile *cacheFile = NULL;
        FSBANK_RESULT fbResult = CacheFile::aquireCache(&mSubSoundSources[index], true, &cacheFile);
        FMOD::AutoRelease<CacheFile> autoCacheFile(cacheFile);
        FSBANK_ERRCHECK(fbResult);

        // Copy the data from the cache file into the FSB file
        fbResult = cacheFile->readEncodedData(mFSBFile);
        FSBANK_ERRCHECK(fbResult);

        // Align the start of each sub-sound data block by padding the previous one
        unsigned int paddedBytes = 0;
        fbResult = alignWritePosition(mFSBFile, &paddedBytes);
        FSBANK_ERRCHECK(fbResult);

        *bytesWritten += cacheFile->getEncodedLengthBytes() + paddedBytes;

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::writeIncludeHeader(const char *outputFileName, bool unicode)
{
    // Add .h to the end of the output FSB file path (also trim .fsb if it's there)
    char tempString[FMOD_STRING_MAXPATHLEN * sizeof(short)] = {0};
    if (unicode)
    {
        int basePathLength = FMOD_STRING_MAXPATHLEN - 3;

        short* match = FMOD_strstrW((const short *)outputFileName, (const short *)L".fsb");
        if (!match)
        {
            match = FMOD_strstrW((const short *)outputFileName, (const short *)L".FSB");
        }
        if (match)
        {
            int index = (int)(match - (short*)outputFileName);
            basePathLength = FMOD_MIN(basePathLength, index);
        }

        FMOD_strncpyW((short *)tempString, (const short *)outputFileName, basePathLength);
        FMOD_strcatW((short *)tempString, (const short *)L".h");
    }
    else
    {
        int basePathLength = FMOD_STRING_MAXPATHLEN - 3;

        char* match = FMOD_strstr(outputFileName, ".fsb");
        if (!match)
        {
            match = FMOD_strstr(outputFileName, ".FSB");
        }
        if (match)
        {
            int index = (int)(match - outputFileName);
            basePathLength = FMOD_MIN(basePathLength, index);
        }

        FMOD_strncpy(tempString, outputFileName, basePathLength);
        FMOD_strcat(tempString, ".h");
    }
    
    File *headerFile = NULL;
    FSBANK_RESULT fbResult = File::createFile(tempString, false, unicode, &headerFile);
    FSBANK_ERRCHECK(fbResult);

    // Create a base to use for ifdef guards, i.e. "C:\path\myoutput.fsb" becomes "_MYOUTPUT_H"
    fbResult = extractBaseName(outputFileName, tempString, FMOD_STRING_MAXPATHLEN, unicode);
    FSBANK_ERRCHECK(fbResult);

    if (unicode)
    {
        // Code cannot have unicode in it
        FMOD_wtoa((short *)tempString);
    }
    FMOD_strupr(tempString);

    char writeString[FMOD_STRING_MAXPATHLEN] = {0};
    sprintf(writeString, "#ifndef _%s_H\n#define _%s_H\n\n", tempString, tempString);

    fbResult = headerFile->write(writeString, FMOD_strlen(writeString));
    FSBANK_ERRCHECK(fbResult);

    for (unsigned int i = 0; i < mNumSubSoundSources; i++)
    {
        fbResult = extractMergedBaseName(mSubSoundSources[i].fileNames, mSubSoundSources[i].numFileNames, tempString, FMOD_STRING_MAXPATHLEN, unicode);
        FSBANK_ERRCHECK(fbResult);
        
        if (unicode)
        {
            // Code cannot have unicode in it
            FMOD_wtoa((short *)tempString);
        }        
        FMOD_strupr(tempString);

        // Replace all non-alphanumeric chars with underscores
        for (int ch = 0; ch < FMOD_strlen(tempString); ch++)
        {
            if (!(FMOD_isdigit(tempString[ch]) || FMOD_isalpha(tempString[ch])))
            {
                tempString[ch] = '_';
            }
        }

        sprintf(writeString, "#define %s%s %d\n", FMOD_isdigit(tempString[0]) ? "_" : "", tempString, i);

        fbResult = headerFile->write(writeString, FMOD_strlen(writeString));
        FSBANK_ERRCHECK(fbResult);
    }

    sprintf(writeString, "\n#endif\n\n");

    fbResult = headerFile->write(writeString, FMOD_strlen(writeString));
    FSBANK_ERRCHECK(fbResult);

    fbResult = headerFile->release();
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::validateSubSounds(FMOD_SOUND_FORMAT *dataFormat, unsigned int *dataFormatVersion)
{
    bool hasMultiChannel = false;
    bool hasOddChannelCount = false;
    FMOD_SOUND_FORMAT lastSourceFormat = FMOD_SOUND_FORMAT_NONE;

    for (unsigned int index = 0; index < mNumSubSoundSources; index++)
    {
        CacheFile *cacheFile = NULL;
        FSBANK_RESULT fbResult = CacheFile::aquireCache(&mSubSoundSources[index], true, &cacheFile);
        FMOD::AutoRelease<CacheFile> autoCacheFile(cacheFile);
        FSBANK_ERRCHECK(fbResult);

        if (cacheFile->getNumChannels() > 2)
        {
            hasMultiChannel = true;
        }
        if (cacheFile->getNumChannels() & 1)
        {
            hasOddChannelCount = true;
        }

        if (cacheFile->getBuildFormat() == FSBANK_FORMAT_XMA && mNumSubSoundSources > 1 && hasMultiChannel && hasOddChannelCount)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot write subsound %d to FSB. XMA runtime doesn't handle multi-subsound FSBs that contain both multichannel and odd channel count subsounds.", index);
        }

        if (cacheFile->getNumChannels() > MAX_NUM_CHANNELS)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot write subsound %d to FSB. Maximum channel count is: %d.", index, MAX_NUM_CHANNELS);
        }

        if (*dataFormat == FMOD_SOUND_FORMAT_NONE)
        {
            // Build format is the same for all subsounds, so only get it once
            fbResult = fetchFormat(cacheFile, dataFormat, dataFormatVersion);
            FSBANK_ERRCHECK(fbResult);
        }

        if (lastSourceFormat != FMOD_SOUND_FORMAT_NONE)
        {
            if ((cacheFile->getBuildFormat() == FSBANK_FORMAT_PCM || cacheFile->getBuildFormat() == FSBANK_FORMAT_PCM_BIGENDIAN) && cacheFile->getSourceFormat() != lastSourceFormat)
            {
                LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot write subsound %d to FSB. Source bit formats (i.e. PCM8, PCM16, etc) must match for all sub-sounds.", index);
            }
        }

        lastSourceFormat = cacheFile->getSourceFormat();

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::determineRequiredMetadata(CacheFile *cacheFile, unsigned int subSoundIndex, bool requiredMetadata[FMOD::FSB_METADATA_MAX])
{
    bool writeSeekTable = (mSubSoundSources[subSoundIndex].buildFlags & FSBANK_BUILD_DISABLESEEKING) == 0;
    bool writeSyncPoints = (mSubSoundSources[subSoundIndex].buildFlags & FSBANK_BUILD_DISABLESYNCPOINTS) == 0;
    unsigned int elementLength = 0;

    FMOD_memset(requiredMetadata, 0, sizeof(bool) * FMOD::FSB_METADATA_MAX);

    requiredMetadata[FMOD::FSB_METADATA_LENGTH] = (cacheFile->getEncodedLength() > FMOD::FSB_SUBSOUND_LENGTH_MASK);
    requiredMetadata[FMOD::FSB_METADATA_CHANNELS] = (channelsToBits(cacheFile->getNumChannels(), NULL) != FSBANK_OK);
    requiredMetadata[FMOD::FSB_METADATA_FREQUENCY] = (frequencyToBits((unsigned int)cacheFile->getSampleRate(), NULL) != FSBANK_OK);
    requiredMetadata[FMOD::FSB_METADATA_LOOPPOINTS] = (cacheFile->getLoopStart() != 0 || cacheFile->getLoopEnd() != (cacheFile->getEncodedLength() - 1));
    requiredMetadata[FMOD::FSB_METADATA_SYNCPOINTS] = (writeSyncPoints && (cacheFile->readChunkData(CacheFile::CHUNK_TYPE_SYNCPOINT, NULL, &elementLength, NULL) == FSBANK_OK) && elementLength == sizeof(RawSound::SyncData));
    requiredMetadata[FMOD::FSB_METADATA_SYNCPOINTSNONAMES] = (writeSyncPoints && (cacheFile->readChunkData(CacheFile::CHUNK_TYPE_SYNCPOINT, NULL, &elementLength, NULL) == FSBANK_OK) && elementLength == sizeof(RawSound::SyncData_NoName));
    requiredMetadata[FMOD::FSB_METADATA_XMASEEKTABLE] = (writeSeekTable && cacheFile->getBuildFormat() == FSBANK_FORMAT_XMA);
    requiredMetadata[FMOD::FSB_METADATA_GCADPCMCONTEXT] = (cacheFile->getBuildFormat() == FSBANK_FORMAT_GCADPCM);
    requiredMetadata[FMOD::FSB_METADATA_SPEAKERMAP] = (mSubSoundSources[subSoundIndex].speakerMap != FSBANK_SPEAKERMAP_DEFAULT);
    requiredMetadata[FMOD::FSB_METADATA_AT9CONFIGDATA] = (cacheFile->getBuildFormat() == FSBANK_FORMAT_AT9);
    requiredMetadata[FMOD::FSB_METADATA_XWMAFORMATDATA] = (cacheFile->getBuildFormat() == FSBANK_FORMAT_XWMA);
    requiredMetadata[FMOD::FSB_METADATA_VORBISCODECSETUPDATA] = (cacheFile->getBuildFormat() == FSBANK_FORMAT_VORBIS);

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::alignWritePosition(File *fsbFile, unsigned int *bytesWritten)
{
    unsigned int position = 0;
    FSBANK_RESULT fbResult = fsbFile->tell(&position);
    FSBANK_ERRCHECK(fbResult);

    unsigned int padBytes = SAMPLE_DATA_ALIGN - (position & (SAMPLE_DATA_ALIGN - 1));
    padBytes = (padBytes == SAMPLE_DATA_ALIGN) ? 0 : padBytes;

    char padBuff[SAMPLE_DATA_ALIGN] = {0};
    fbResult = fsbFile->write(padBuff, padBytes);
    FSBANK_ERRCHECK(fbResult);

    *bytesWritten = padBytes;

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::fetchFormat(CacheFile *cacheFile, FMOD_SOUND_FORMAT *format, unsigned int *version)
{
    if (cacheFile->getBuildFormat() == FSBANK_FORMAT_PCM || cacheFile->getBuildFormat() == FSBANK_FORMAT_PCM_BIGENDIAN)
    {
        if      (cacheFile->getSourceFormat() == FMOD_SOUND_FORMAT_PCM8)     *format = FMOD_SOUND_FORMAT_PCM8;
        else if (cacheFile->getSourceFormat() == FMOD_SOUND_FORMAT_PCM16)    *format = FMOD_SOUND_FORMAT_PCM16;
        else if (cacheFile->getSourceFormat() == FMOD_SOUND_FORMAT_PCMFLOAT) *format = FMOD_SOUND_FORMAT_PCMFLOAT;
    }
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_IMAADPCM)          *format = FMOD_SOUND_FORMAT_IMAADPCM;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_GCADPCM)           *format = FMOD_SOUND_FORMAT_GCADPCM;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_MP2)               *format = FMOD_SOUND_FORMAT_MPEG;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_MP3)               *format = FMOD_SOUND_FORMAT_MPEG;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_VAG)               *format = FMOD_SOUND_FORMAT_VAG;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_HEVAG)             *format = FMOD_SOUND_FORMAT_HEVAG;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_XMA)               *format = FMOD_SOUND_FORMAT_XMA;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_CELT)              *format = FMOD_SOUND_FORMAT_CELT;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_AT9)               *format = FMOD_SOUND_FORMAT_AT9;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_XWMA)              *format = FMOD_SOUND_FORMAT_XWMA;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_VORBIS)            *format = FMOD_SOUND_FORMAT_VORBIS;
    else return FSBANK_ERR_WRITER_FORMAT;

    if (cacheFile->getBuildFormat() == FSBANK_FORMAT_MP2)      *version = FMOD::FSB_MPEG_MP2_VERSION;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_MP3) *version = FMOD::FSB_MPEG_MP3_VERSION;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_CELT)
    {
        const void *chunkData = NULL;
        unsigned int chunkElementSize = 0;
        unsigned int chunkElementCount = 0;

        FSBANK_RESULT fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_CELTBITSTREAMVERSION, &chunkData, &chunkElementSize, &chunkElementCount);
        FSBANK_ERRCHECK(fbResult);

        assert(chunkElementSize == 4);
        assert(chunkElementCount == 1);

        FMOD_memcpy(version, chunkData, chunkElementSize);
    }
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_VORBIS)
    {
        *version = FMOD::FSB_VORBIS_VERSION;
    }
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_AT9)
    {
        *version = FMOD::FSB_AT9_VERSION;
    }
    else
    {
        *version = 0;
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::fetchSpeakerMap(FSBANK_SPEAKERMAP fsbankSpeakerMap, FMOD::FSB_SPEAKERMAP *fsbSpeakerMap)
{
    if      (fsbankSpeakerMap == FSBANK_SPEAKERMAP_ALLMONO)    *fsbSpeakerMap = FMOD::FSB_SPEAKERMAP_ALLMONO;
    else if (fsbankSpeakerMap == FSBANK_SPEAKERMAP_ALLSTEREO)  *fsbSpeakerMap = FMOD::FSB_SPEAKERMAP_ALLSTEREO;
    else if (fsbankSpeakerMap == FSBANK_SPEAKERMAP_PROTOOLS)   *fsbSpeakerMap = FMOD::FSB_SPEAKERMAP_PROTOOLS;
    else return FSBANK_ERR_INVALID_PARAM;

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::channelsToBits(unsigned int channels, unsigned int *bits)
{
    unsigned int tempBits = 0;

    if      (channels == 1) tempBits = 0;
    else if (channels == 2) tempBits = 1;
    else if (channels == 6) tempBits = 2;
    else if (channels == 8) tempBits = 3;
    else return FSBANK_ERR_INVALID_PARAM;

    assert(tempBits <= FMOD::FSB_SUBSOUND_CHANNELS_MASK);

    if (bits)
    {
        *bits = tempBits;
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::frequencyToBits(unsigned int frequency, unsigned int *bits)
{
    unsigned int tempBits = 0;

    if      (frequency == 4000)  tempBits = 0;
    else if (frequency == 8000)  tempBits = 1;
    else if (frequency == 11000) tempBits = 2;
    else if (frequency == 12000) tempBits = 3;
    else if (frequency == 16000) tempBits = 4;
    else if (frequency == 22050) tempBits = 5;
    else if (frequency == 24000) tempBits = 6;
    else if (frequency == 32000) tempBits = 7;
    else if (frequency == 44100) tempBits = 8;
    else if (frequency == 48000) tempBits = 9;
    else if (frequency == 96000) tempBits = 10;
//  else if (frequency == ?????) tempBits = 11;
//  else if (frequency == ?????) tempBits = 12;
//  else if (frequency == ?????) tempBits = 13;
//  else if (frequency == ?????) tempBits = 14;
//  else if (frequency == ?????) tempBits = 15;
    else return FSBANK_ERR_INVALID_PARAM;

    assert(tempBits <= FMOD::FSB_SUBSOUND_FREQUENCY_MASK);

    if (bits)
    {
        *bits = tempBits;
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB5::generateCompatibilityHash(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, FMOD_UINT64 *hash, bool unicode)
{
    if (subSoundSources == NULL || numSubSoundSources == 0 || hash == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }

    MD5Hash compatHash;
    for (unsigned int i = 0; i < numSubSoundSources; i++)
    {
        char filePath[FMOD_STRING_MAXNAMELEN * sizeof(short)] = {0};
        FSBANK_RESULT fbResult = extractMergedBaseName(subSoundSources[i].fileNames, subSoundSources[i].numFileNames, filePath, sizeof(filePath), unicode);
        FSBANK_ERRCHECK(fbResult);

        // Required to keep compatibility with Designer
        if (unicode)
        {
            FMOD_wtoa((short *)filePath);
        }

        compatHash.update(filePath, FMOD_strlen(filePath));
    }

    unsigned char digest[16] = {0};
    compatHash.final(digest);

    FMOD_memcpy(hash, digest, sizeof(FMOD_UINT64));

    return FSBANK_OK;
}

}
