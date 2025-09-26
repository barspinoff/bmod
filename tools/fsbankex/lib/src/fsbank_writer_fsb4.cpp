#include "fsbank_writer_fsb4.h"
#include "fsbank_rawsound.h"
#include "fsbank_system.h"
#include "fsbank_file.h"
#include "fsbank_misc.h"
#include "fsbank_logmanager.h"
#include "fsbank_platform_compat.h"
#include "fmod_stringw.h"
#include "fmod_autocleanup.h"

namespace FSBANK
{

FSBANK_RESULT WriterFSB4::init()
{
    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::release()
{
    FMOD_Memory_Free(this);
    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::execute(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, const char *encryptKey, const char *outputFileName)
{
    FSBANK_RESULT fbResult = FSBANK_OK;
    FMOD::AutoReleaseClear<File *> autoFSBFile;

    mFSBFile                = NULL;
    mHeaderChunkSize        = 0;
    mDataChunkSize          = 0;
    mSubSoundSources        = subSoundSources;
    mNumSubSoundSources     = numSubSoundSources;
    mIsBigEndian            = subSoundSources[0].format == FSBANK_FORMAT_PCM_BIGENDIAN;
    mDontInterleave         = (subSoundSources[0].buildFlags & FSBANK_BUILD_DONTINTERLEAVE) != 0;
    mUseBasicHeaders        = (subSoundSources[0].buildFlags & FSBANK_BUILD_FSB4_USEBASICHEADERS) != 0;
    mUseEncryption          = encryptKey != NULL && FMOD_strlen(encryptKey) > 0;
    mCreateIncludeHeader    = FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_CREATEINCLUDEHEADER);

    mGUIDHash.init();

    fbResult = validateSubSounds();
    FSBANK_ERRCHECK(fbResult);

    bool unicode = FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_UNICODE);

    fbResult = File::createFile(outputFileName, false, unicode, &mFSBFile);
    autoFSBFile = &mFSBFile;
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFSBFile->seek(sizeof(FSB_HEADER));
    FSBANK_ERRCHECK(fbResult);

    fbResult = writeSubSoundHeaderBlock(unicode);
    FSBANK_ERRCHECK(fbResult);

    fbResult = writeAudioDataBlock();
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFSBFile->seek(0);
    FSBANK_ERRCHECK(fbResult);

    fbResult = writeFSBHeader(unicode);
    FSBANK_ERRCHECK(fbResult);

    if (mUseEncryption)
    {
        fbResult = mFSBFile->encryptAll(encryptKey);
        FSBANK_ERRCHECK(fbResult);
    }

    if (mCreateIncludeHeader)
    {
        fbResult = createIncludeHeader(outputFileName, unicode);
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::validateSubSounds()
{
    FSBANK_RESULT       fbResult            = FSBANK_OK;
    float               lastSampleRate      = 0.0f;
    unsigned int        lastNumChannels     = 0;
    FMOD_SOUND_FORMAT   lastSourceFormat    = FMOD_SOUND_FORMAT_NONE;
    bool                hasMultiChannel     = false;
    bool                hasOddChannelCount  = false;

    for (unsigned int index = 0; index < mNumSubSoundSources; index++)
    {
        CacheFile  *cacheFile = NULL;
        FMOD::AutoRelease<CacheFile> autoCacheFile;

        fbResult = CacheFile::aquireCache(&mSubSoundSources[index], true, &cacheFile);
        autoCacheFile = cacheFile;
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

        if (mUseBasicHeaders)
        {
            bool isFirstSubSound = (index == 0);

            // Check after first sub-sound so we have something to compare with
            if (!isFirstSubSound)
            {
                if (lastSampleRate != cacheFile->getSampleRate() && lastNumChannels != cacheFile->getNumChannels())
                {
                    LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot write subsound %d to FSB. Sample rate and channel count must match for all sub-sounds when using basic headers.", index);
                }

                if ((cacheFile->getBuildFormat() == FSBANK_FORMAT_PCM || cacheFile->getBuildFormat() == FSBANK_FORMAT_PCM_BIGENDIAN) &&
                    cacheFile->getSourceFormat() != lastSourceFormat)
                {
                    LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot write subsound %d to FSB. Source bit formats (i.e. PCM8, PCM16, etc) must match for all sub-sounds when using basic headers.", index);
                }
            }

            lastSampleRate   = cacheFile->getSampleRate();
            lastNumChannels  = cacheFile->getNumChannels();
            lastSourceFormat = cacheFile->getSourceFormat();
        }

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::writeSubSoundHeaderBlock(bool unicode)
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    unsigned int    paddedBytes = 0;

    for (unsigned int index = 0; index < mNumSubSoundSources; index++)
    {
        bool                writeSeekTable      = (mSubSoundSources[index].buildFlags & FSBANK_BUILD_DISABLESEEKING) == 0;
        bool                writeSyncPoints     = (mSubSoundSources[index].buildFlags & FSBANK_BUILD_DISABLESYNCPOINTS) == 0;
        bool                isFirstSubSound     = (index == 0);
        unsigned int        headerStructSize    = (mUseBasicHeaders && !isFirstSubSound) ? sizeof(SUBSOUND_HEADER_BASIC) : sizeof(SUBSOUND_HEADER);
        unsigned int        startWriteOffset    = 0;
        unsigned int        endWriteOffset      = 0;
        unsigned int        headerTotalSize     = 0;
        CacheFile          *cacheFile           = NULL;
        FMOD::AutoRelease<CacheFile> autoCacheFile;

        fbResult = CacheFile::aquireCache(&mSubSoundSources[index], true, &cacheFile);
        autoCacheFile = cacheFile;
        FSBANK_ERRCHECK(fbResult);

        fbResult = mFSBFile->tell(&startWriteOffset);
        FSBANK_ERRCHECK(fbResult);
        fbResult = mFSBFile->seek(headerStructSize, SEEK_CUR);
        FSBANK_ERRCHECK(fbResult);

        fbResult = writeSubSoundHeaderData(cacheFile, writeSeekTable, writeSyncPoints, isFirstSubSound);
        FSBANK_ERRCHECK(fbResult);
        
        fbResult = mFSBFile->tell(&endWriteOffset);
        FSBANK_ERRCHECK(fbResult);
        fbResult = mFSBFile->seek(startWriteOffset);
        FSBANK_ERRCHECK(fbResult);

        headerTotalSize = endWriteOffset - startWriteOffset;
        
        // First sub-sound is always a full header
        if (mUseBasicHeaders && !isFirstSubSound)
        {
            fbResult = writeSubSoundBasicHeader(cacheFile);
            FSBANK_ERRCHECK(fbResult);
        }
        else
        {
            fbResult = writeSubSoundFullHeader(&mSubSoundSources[index], cacheFile, headerTotalSize, unicode);
            FSBANK_ERRCHECK(fbResult);
        }
        
        fbResult = mFSBFile->seek(endWriteOffset);
        FSBANK_ERRCHECK(fbResult);

        mHeaderChunkSize += headerTotalSize;

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    // Align the data chunk start by padding the headers
    fbResult = alignWritePosition(mFSBFile, &paddedBytes);
    FSBANK_ERRCHECK(fbResult);

    mHeaderChunkSize += paddedBytes;

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::writeSubSoundHeaderData(CacheFile *cacheFile, bool writeSeekTable, bool writeSyncPoints, bool isFirstSubSound)
{
    FSBANK_RESULT   fbResult            = FSBANK_OK;
    const void     *chunkData           = NULL;
    unsigned int    chunkElementSize    = 0;
    unsigned int    chunkElementCount   = 0;

    if (cacheFile->getBuildFormat() == FSBANK_FORMAT_GCADPCM)
    {
        fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_GCADPCMCONTEXT, &chunkData, &chunkElementSize, &chunkElementCount);
        FSBANK_ERRCHECK(fbResult);

        fbResult = mFSBFile->write(chunkData, chunkElementSize * chunkElementCount);
        FSBANK_ERRCHECK(fbResult);
        mGUIDHash.update(chunkData, chunkElementSize * chunkElementCount);
    }
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_XMA)
    {
        const char      deprecatedXMALoopInfo[12]   = {0}; // Two DWORDs and a BYTE (not packed) = 12 bytes
        unsigned int    seekTableSize               = 0;

        fbResult = mFSBFile->write(deprecatedXMALoopInfo, sizeof(deprecatedXMALoopInfo));
        FSBANK_ERRCHECK(fbResult);
        mGUIDHash.update(deprecatedXMALoopInfo, sizeof(deprecatedXMALoopInfo));
       
        if (writeSeekTable)
        {
            fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_XMASEEKTABLE, &chunkData, &chunkElementSize, &chunkElementCount);
            FSBANK_ERRCHECK(fbResult);

            seekTableSize = chunkElementSize * chunkElementCount;

            fbResult = mFSBFile->write(&seekTableSize, sizeof(seekTableSize));
            FSBANK_ERRCHECK(fbResult);
            mGUIDHash.update(&seekTableSize, sizeof(seekTableSize));

            fbResult = mFSBFile->write(chunkData, seekTableSize);
            FSBANK_ERRCHECK(fbResult);
            mGUIDHash.update(chunkData, seekTableSize);
        }
        else
        {
            fbResult = mFSBFile->write(&seekTableSize, sizeof(seekTableSize));
            FSBANK_ERRCHECK(fbResult);
            mGUIDHash.update(&seekTableSize, sizeof(seekTableSize));
        }
    }
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_CELT && isFirstSubSound)
    {
            fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_CELTBITSTREAMVERSION, &chunkData, &chunkElementSize, &chunkElementCount);
            FSBANK_ERRCHECK(fbResult);

            fbResult = mFSBFile->write(chunkData, chunkElementSize);
            FSBANK_ERRCHECK(fbResult);
            mGUIDHash.update(chunkData, chunkElementSize);
    }

    if (!mUseBasicHeaders && writeSyncPoints)
    {
        fbResult = cacheFile->readChunkData(CacheFile::CHUNK_TYPE_SYNCPOINT, &chunkData, &chunkElementSize, &chunkElementCount);
        FSBANK_ERRCHECK((fbResult != FSBANK_ERR_CACHE_CHUNKNOTFOUND) ? fbResult : FSBANK_OK);
        
        // File may not have any sync points
        if (fbResult != FSBANK_ERR_CACHE_CHUNKNOTFOUND)
        {
            const char *syncID = "SYNC";

            fbResult = mFSBFile->write(syncID, FMOD_strlen(syncID));
            FSBANK_ERRCHECK(fbResult);
            mGUIDHash.update(syncID, FMOD_strlen(syncID));

            fbResult = mFSBFile->write(&chunkElementCount, sizeof(chunkElementCount));
            FSBANK_ERRCHECK(fbResult);
            mGUIDHash.update(&chunkElementCount, sizeof(chunkElementCount));

            fbResult = mFSBFile->write(chunkData, chunkElementSize * chunkElementCount);
            FSBANK_ERRCHECK(fbResult);
            mGUIDHash.update(chunkData, chunkElementSize * chunkElementCount);
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::writeSubSoundBasicHeader(CacheFile *cacheFile)
{
    FSBANK_RESULT           fbResult        = FSBANK_OK;
    SUBSOUND_HEADER_BASIC   subSoundHeader  = {0};

    subSoundHeader.lengthBytes  = cacheFile->getEncodedLengthBytes();
    subSoundHeader.length       = cacheFile->getEncodedLength();

    fbResult = mFSBFile->write(&subSoundHeader, sizeof(SUBSOUND_HEADER_BASIC));
    FSBANK_ERRCHECK(fbResult);
    mGUIDHash.update(&subSoundHeader, sizeof(SUBSOUND_HEADER_BASIC));

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::writeSubSoundFullHeader(const SubSoundSource *subSoundSource, CacheFile *cacheFile, unsigned int headerSize, bool unicode)
{
    SUBSOUND_HEADER subSoundHeader  = {0};
    bool            writeSyncPoints = (subSoundSource->buildFlags & FSBANK_BUILD_DISABLESYNCPOINTS) == 0;

    if (fetchFormatModeBits(cacheFile) == 0)
    {
        return FSBANK_ERR_WRITER_FORMAT;
    }

    subSoundHeader.mode |= fetchFormatModeBits(cacheFile);
    subSoundHeader.mode |= writeSyncPoints ? fetchSyncPointModeBits(cacheFile) : 0;
    subSoundHeader.mode |= fetchSpeakerMapModeBits(subSoundSource->speakerMap);
    
    char tempString[FMOD_FSB_NAMELEN * sizeof(short)] = {0};
    FSBANK_RESULT fbResult = extractMergedBaseName(subSoundSource->fileNames, subSoundSource->numFileNames, tempString, FMOD_FSB_NAMELEN, unicode);
    FSBANK_ERRCHECK(fbResult);

    if (unicode)
    {
        FMOD_wtoa((short *)tempString);
    }
    FMOD_strncpy(subSoundHeader.name, tempString, FMOD_FSB_NAMELEN);

    subSoundHeader.headerSize16bit  = (headerSize > 65535) ? 65535 : (unsigned short)headerSize;
    subSoundHeader.lengthSamples    = cacheFile->getEncodedLength();
    subSoundHeader.lengthBytes      = cacheFile->getEncodedLengthBytes();
    subSoundHeader.loopStart        = cacheFile->getLoopStart();
    subSoundHeader.loopEnd          = cacheFile->getLoopEnd();
    subSoundHeader.defaultFrequency = (int)cacheFile->getSampleRate();
    subSoundHeader.defaultVolume    = DEFAULT_VOLUME;
    subSoundHeader.defaultPan       = DEFAULT_PAN;
    subSoundHeader.defaultPriority  = DEFAULT_PRIORITY;
    subSoundHeader.numChannels      = (unsigned short)cacheFile->getNumChannels();
    subSoundHeader.minDistance      = DEFAULT_MIN_DISTANCE;
    subSoundHeader.maxDistance      = DEFAULT_MAX_DISTANCE;
    subSoundHeader.headerSize32bit  = headerSize;
    subSoundHeader.variationVolume  = DEFAULT_VOLUME_VARIATION;
    subSoundHeader.variationPan     = DEFAULT_PAN_VARIATION;

    fbResult = mFSBFile->write(&subSoundHeader, sizeof(SUBSOUND_HEADER));
    FSBANK_ERRCHECK(fbResult);
    mGUIDHash.update(&subSoundHeader, sizeof(SUBSOUND_HEADER));

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::writeAudioDataBlock()
{
    FSBANK_RESULT fbResult = FSBANK_OK;

    for (unsigned int index = 0; index < mNumSubSoundSources; index++)
    {
        CacheFile      *cacheFile   = NULL;
        unsigned int    paddedBytes = 0;
        FMOD::AutoRelease<CacheFile> autoCacheFile;

        fbResult = CacheFile::aquireCache(&mSubSoundSources[index], true, &cacheFile);
        autoCacheFile = cacheFile;
        FSBANK_ERRCHECK(fbResult);

        // Copy the data from the cache file into the FSB file
        fbResult = cacheFile->readEncodedData(mFSBFile);
        FSBANK_ERRCHECK(fbResult);

        // Align the start of each sub-sound data block by padding the previous one
        fbResult = alignWritePosition(mFSBFile, &paddedBytes);
        FSBANK_ERRCHECK(fbResult);

        mDataChunkSize += cacheFile->getEncodedLengthBytes() + paddedBytes;

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::writeFSBHeader(bool unicode)
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    FSB_HEADER      fsbHeader       = {0};
    unsigned char   hashDigest[16]  = {0};

    fsbHeader.id[0]                 = 'F';
    fsbHeader.id[1]                 = 'S';
    fsbHeader.id[2]                 = 'B';
    fsbHeader.id[3]                 = '4';
    fsbHeader.numSubSounds          = mNumSubSoundSources;
    fsbHeader.headerChunkSizeBytes  = mHeaderChunkSize;
    fsbHeader.dataChunkSizeBytes    = mDataChunkSize;
    fsbHeader.subVersion            = FMOD_FSB_VERSION_4_0;

    fsbHeader.mode |= mIsBigEndian ? FMOD_FSB_SOURCE_BIGENDIANPCM : 0;
    fsbHeader.mode |= mUseBasicHeaders ? FMOD_FSB_SOURCE_BASICHEADERS : 0;
    fsbHeader.mode |= mDontInterleave ? FMOD_FSB_SOURCE_NOTINTERLEAVED : 0;
    fsbHeader.mode |= mUseEncryption ? FMOD_FSB_SOURCE_ENCRYPTED : 0;
    fsbHeader.mode |= FMOD_FSB_SOURCE_MPEG_PADDED4; // Always padded
    
    mGUIDHash.update(&fsbHeader, sizeof(fsbHeader));

    fbResult = generateCompatibilityHash(mSubSoundSources, mNumSubSoundSources, &fsbHeader.compatibilityHash, unicode);
    FSBANK_ERRCHECK(fbResult);

    mGUIDHash.final(hashDigest);
    FMOD_memcpy(&fsbHeader.guid, hashDigest, sizeof(fsbHeader.guid));

    fbResult = mFSBFile->write(&fsbHeader, sizeof(FSB_HEADER));
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}


FSBANK_RESULT WriterFSB4::alignWritePosition(File *fsbFile, unsigned int *bytesWritten)
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    unsigned int    position    = 0;
    unsigned int    padBytes    = 0;
    char            padBuff[FSB_SAMPLE_DATA_ALIGN]  = {0};

    if (bytesWritten == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }

    fbResult = fsbFile->tell(&position);
    FSBANK_ERRCHECK(fbResult);

    padBytes = FSB_SAMPLE_DATA_ALIGN - (position & (FSB_SAMPLE_DATA_ALIGN - 1));
    padBytes = (padBytes == FSB_SAMPLE_DATA_ALIGN) ? 0 : padBytes;
        
    fbResult = fsbFile->write(padBuff, padBytes);
    FSBANK_ERRCHECK(fbResult);

    *bytesWritten = padBytes;
    return FSBANK_OK;
}


unsigned int WriterFSB4::fetchFormatModeBits(const CacheFile *cacheFile)
{
    if (cacheFile->getBuildFormat() == FSBANK_FORMAT_PCM || cacheFile->getBuildFormat() == FSBANK_FORMAT_PCM_BIGENDIAN)
    {
        if      (cacheFile->getSourceFormat() == FMOD_SOUND_FORMAT_PCM8)        return FSOUND_8BITS;
        else if (cacheFile->getSourceFormat() == FMOD_SOUND_FORMAT_PCM16)       return FSOUND_16BITS;
        else if (cacheFile->getSourceFormat() == FMOD_SOUND_FORMAT_PCMFLOAT)    return FSOUND_32BITS;
    }
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_IMAADPCM)
    {
        if (cacheFile->getNumChannels()  == 2)                                  return FSOUND_IMAADPCM | FSOUND_IMAADPCMSTEREO;
        else                                                                    return FSOUND_IMAADPCM;
    }
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_GCADPCM)              return FSOUND_GCADPCM | FSOUND_HW2D;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_MP2)                  return (FSOUND_MPEG | FSOUND_MPEG_LAYER2);
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_MP3)                  return (FSOUND_MPEG | FSOUND_MPEG_LAYER3);
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_VAG)                  return FSOUND_VAG | FSOUND_HW2D;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_HEVAG)                return FSOUND_HEVAG | FSOUND_HW2D;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_XMA)                  return FSOUND_XMA;
    else if (cacheFile->getBuildFormat() == FSBANK_FORMAT_CELT)                 return FSOUND_CELT;
    
    return 0;
}


unsigned int WriterFSB4::fetchSyncPointModeBits(CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    unsigned int    syncPointLength = 0;
    unsigned int    mode            = 0;

    fbResult = cacheFile->readChunkData(FSBANK::CacheFile::CHUNK_TYPE_SYNCPOINT, NULL, &syncPointLength, NULL);
    FSBANK_ERRCHECK(fbResult == FSBANK_ERR_CACHE_CHUNKNOTFOUND ? FSBANK_OK : fbResult);

    if (syncPointLength == sizeof(RawSound::SyncData_NoName))
    {
        mode = FSOUND_SYNCPOINTS | FSOUND_SYNCPOINTS_NONAMES;
    }
    else if (syncPointLength == sizeof(RawSound::SyncData))
    {
        mode = FSOUND_SYNCPOINTS;
    }

    return mode;
}


unsigned int WriterFSB4::fetchSpeakerMapModeBits(FSBANK_SPEAKERMAP speakerMap)
{
    if (speakerMap == FSBANK_SPEAKERMAP_ALLMONO)
    {
        return FSOUND_CHANNELMODE_ALLMONO;
    }
    else if(speakerMap == FSBANK_SPEAKERMAP_ALLSTEREO)
    {
        return FSOUND_CHANNELMODE_ALLSTEREO;
    }
    else if(speakerMap == FSBANK_SPEAKERMAP_PROTOOLS)
    {
        return FSOUND_CHANNELMODE_PROTOOLS;
    }

    return 0;
}


FSBANK_RESULT WriterFSB4::createIncludeHeader(const char *outputFileName, bool unicode)
{
    // Add .h to the end of the output FSB file path
    char tempString[FMOD_STRING_MAXPATHLEN * sizeof(short)] = {0};
    if (unicode)
    {
        FMOD_strncpyW((short *)tempString, (const short *)outputFileName, FMOD_STRING_MAXPATHLEN - 3);
        FMOD_strcatW((short *)tempString, (const short *)L".h");
    }
    else
    {
        FMOD_strncpy(tempString, outputFileName, FMOD_STRING_MAXPATHLEN - 3);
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


FSBANK_RESULT WriterFSB4::generateCompatibilityHash(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, FMOD_UINT64 *hash, bool unicode)
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    unsigned char   digest[16]  = {0};
    MD5Hash         mCompatibilityHash;

    mCompatibilityHash.init();

    for (unsigned int i = 0; i < numSubSoundSources; i++)
    {
        char filePath[FMOD_STRING_MAXNAMELEN * sizeof(short)] = {0};

        fbResult = extractMergedBaseName(subSoundSources[i].fileNames, subSoundSources[i].numFileNames, filePath, sizeof(filePath), unicode);
        FSBANK_ERRCHECK(fbResult);

        // Required to keep compatibility with Designer
        if (unicode)
        {
            FMOD_wtoa((short *)filePath);
        }

        mCompatibilityHash.update(filePath, FMOD_strlen(filePath));
    }

    mCompatibilityHash.final(digest);
    FMOD_memcpy(hash, digest, sizeof(FMOD_UINT64));

    return FSBANK_OK;
}

};
