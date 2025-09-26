#include "fsbank_cache.h"
#include "fsbank_system.h"
#include "fsbank_misc.h"
#include "fsbank_logmanager.h"
#include "fsbank_platform_compat.h"
#include "fmod_memory.h"
#include "fmod_autocleanup.h"
#include "fmod_stringw.h"
#include <string.h>
#include <wchar.h>

namespace FSBANK
{

/*  Cache structure:
 *
 *  -- CACHE_PROPERTIES
 *  -- Encoded data (length defined in CACHE_PROPERTIES)
 *  -- CACHE_CHUNK 1
 *  -- Chunk data 1 (length defined in CACHE_CHUNK)
 *  -- ...
 *  -- CACHE_CHUNK N
 *  -- Chunk data N (length defined in CACHE_CHUNK)
 */

char CacheFile::mWorkingDirectory[FMOD_STRING_MAXPATHLEN * sizeof(short)] = {0};

FSBANK_RESULT CacheFile::aquireCache(const SubSoundSource *subSoundSource, bool forOutput, CacheFile **cacheFile)
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    CacheFile      *localCacheFile  = NULL;
    FMOD::AutoRelease<CacheFile> autoLocalCacheFile;

    if (cacheFile == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    autoLocalCacheFile = localCacheFile = FMOD_Object_Alloc(CacheFile);
    FSBANK_ERRCHECK(localCacheFile == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);
    
    fbResult = localCacheFile->init(subSoundSource, forOutput);
    FSBANK_ERRCHECK(fbResult);
    
    *cacheFile = localCacheFile;
    autoLocalCacheFile.releasePtr();
    
    return FSBANK_OK;
}

    
FSBANK_RESULT CacheFile::setWorkingDirectory(const char *directory, bool unicode)
{
    if (unicode)
    {
        const short *srcDir = (const short *)directory;
        short *destDir = (short *)mWorkingDirectory;
        
        if (srcDir == NULL)
        {
            srcDir = (const short *)L".fsbcache";
        }
        
        unsigned int pathLength = FMOD_strlenW(srcDir);
        if (pathLength > FMOD_STRING_MAXPATHLEN - 2)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_INVALID_PARAM, "Invalid cache path specified, path is too long.");
        }
        
        FMOD_strncpyW(destDir, srcDir, FMOD_STRING_MAXPATHLEN - 2);
        
        // Add a final slash if it is missing
        if (destDir[pathLength - 1] != L'\\' && destDir[pathLength - 1] != L'/')
        {
            FMOD_strcatW(destDir, (const short *)L"/");
        }
    }
    else
    {
        if (directory == NULL)
        {
            directory = ".fsbcache";
        }
        
        unsigned int pathLength = FMOD_strlen(directory);
        if (pathLength > FMOD_STRING_MAXPATHLEN - 2)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_INVALID_PARAM, "Invalid cache path specified, path is too long.");
        }
        
        FMOD_strncpy(mWorkingDirectory, directory, FMOD_STRING_MAXPATHLEN - 2);
        
        // Add a final slash if it is missing
        if (mWorkingDirectory[pathLength - 1] != '\\' && mWorkingDirectory[pathLength - 1] != '/')
        {
            FMOD_strcat(mWorkingDirectory, "/");
        }
    }    
    
    FSBANK_RESULT fbResult = convertToNativePath(mWorkingDirectory, unicode);
    FSBANK_ERRCHECK(fbResult);    
    
    fbResult = makeDirectory(mWorkingDirectory, unicode);
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::getCacheFilePath(const SubSoundSource *subSoundSource, char *cacheFilePath, unsigned int cacheFilePathLength, bool unicode)
{
    if (subSoundSource == NULL || cacheFilePath == NULL || cacheFilePathLength == 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }
    
    char mergedBaseName[FMOD_STRING_MAXPATHLEN * sizeof(short)] = {0};
    FSBANK_RESULT fbResult = extractMergedBaseName(subSoundSource->fileNames, subSoundSource->numFileNames, mergedBaseName, FMOD_STRING_MAXPATHLEN, unicode);
    FSBANK_ERRCHECK(fbResult);

    char hashString[(16 + 1) * sizeof(short)] = {0};
    fbResult = createHexHashString(subSoundSource->fileNames, subSoundSource->numFileNames, hashString, 16 + 1, unicode);
    FSBANK_ERRCHECK(fbResult);

    int printResult = 0;
    if (unicode)
    {
        printResult = swprintf((wchar_t *)cacheFilePath, cacheFilePathLength, L"%s%s_%s.fobj", mWorkingDirectory, mergedBaseName, hashString);
    }
    else
    {
        printResult = FMOD_snprintf(cacheFilePath, cacheFilePathLength, "%s%s_%s.fobj", mWorkingDirectory, mergedBaseName, hashString);
    }
    
    if (printResult < 0)
    {
        LOG_ERROR_RETURN(FSBANK_ERR_INVALID_PARAM, "Cache file path is too deep, perhaps use a shorter working directory path."); 
    }    

    return FSBANK_OK;
}


CacheFile::CacheFile()
{
    reset();
}


FSBANK_RESULT CacheFile::reset()
{
    mFile                   = NULL;
    mCacheValid             = false;
    mNextEncoderWriteOffset = 0;

    FMOD_memset(&mProperties, 0, sizeof(mProperties));
    FMOD_memset(&mLoadedCacheChunks, 0, sizeof(mLoadedCacheChunks));

    mProperties.id[0]       = 'F';
    mProperties.id[1]       = 'O';
    mProperties.id[2]       = 'B';
    mProperties.id[3]       = 'J';
    mProperties.version     = CACHE_VERSION;

    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::init(const SubSoundSource *subSoundSource, bool forOutput)
{
    FSBANK_RESULT   fbResult            = FSBANK_OK;
    bool            loadExistingCache   = forOutput ? true : !FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_DONTLOADCACHEFILES);
    bool            cacheUpToDate       = false;

    bool unicode = FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_UNICODE);

    char cacheFilePath[FMOD_STRING_MAXPATHLEN * sizeof(short)] = {0};
    fbResult = getCacheFilePath(subSoundSource, cacheFilePath, FMOD_STRING_MAXPATHLEN, unicode);
    FSBANK_ERRCHECK(fbResult);

    fbResult = checkCacheUpToDate(subSoundSource, cacheFilePath, unicode, &cacheUpToDate);
    FSBANK_ERRCHECK(fbResult);

    bool openReadOnly = cacheUpToDate && loadExistingCache;

    fbResult = File::createFile(cacheFilePath, openReadOnly, unicode, &mFile);
    FSBANK_ERRCHECK(fbResult);
        
    if (openReadOnly)
    {
        unsigned int fileLength = 0;

        fbResult = mFile->getLength(&fileLength);
        FSBANK_ERRCHECK(fbResult);

        if (fileLength >= sizeof(mProperties))
        {
            fbResult = mFile->read(&mProperties, sizeof(mProperties));
            FSBANK_ERRCHECK(fbResult);

            fbResult = checkCacheValid(subSoundSource, &mCacheValid);
            FSBANK_ERRCHECK(fbResult);
        }

        if (!mCacheValid)
        {
            fbResult = mFile->release();
            FSBANK_ERRCHECK(fbResult);

            reset();

            fbResult = File::createFile(cacheFilePath, false, unicode, &mFile);
            FSBANK_ERRCHECK(fbResult);
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::release()
{
    FSBANK_RESULT fbResult = FSBANK_OK;

    for (int i = 0; i < CHUNK_TYPE_MAX; i++)
    {
        if (mLoadedCacheChunks[i].data)
        {
            FMOD_Memory_Free((void *)mLoadedCacheChunks[i].data);
            mLoadedCacheChunks[i].data = NULL;
        }
    }

    if (mFile)
    {
        fbResult = mFile->release();
        FSBANK_ERRCHECK(fbResult);
    }

    FMOD_Memory_Free(this);
    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::readEncodedData(File *outputFile)
{
    FSBANK_RESULT       fbResult                    = FSBANK_OK;
    const unsigned int  READ_BLOCK_SIZE             = 4096;
    char                readBuffer[READ_BLOCK_SIZE] = {0};
    unsigned int        bytesToCopy                 = 0;
    unsigned int        bytesRemaining              = mProperties.encodedLengthBytes;

    fbResult = mFile->seek(sizeof(CACHE_PROPERTIES));
    FSBANK_ERRCHECK(fbResult);

    while (bytesRemaining)
    {
        bytesToCopy = bytesRemaining >= READ_BLOCK_SIZE ? READ_BLOCK_SIZE : bytesRemaining;

        fbResult = mFile->read(readBuffer, bytesToCopy);
        FSBANK_ERRCHECK(fbResult);

        fbResult = outputFile->write(readBuffer, bytesToCopy);
        FSBANK_ERRCHECK(fbResult);

        bytesRemaining -= bytesToCopy;
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::writeEncodedData(const void *data, unsigned int length, int offset)
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    unsigned int    virtualOffset   = (offset >= 0) ? (unsigned int)offset : mNextEncoderWriteOffset;
    unsigned int    actualOffset    = sizeof(CACHE_PROPERTIES) + virtualOffset;

    fbResult = mFile->seek(actualOffset);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFile->write(data, length);
    FSBANK_ERRCHECK(fbResult);

    mProperties.encodedLengthBytes += length;
    mNextEncoderWriteOffset = virtualOffset + length;

    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::readChunkData(CHUNK_TYPE type, const void **data, unsigned int *length, unsigned int *count)
{
    FSBANK_RESULT fbResult = FSBANK_OK;

    if (type >= CHUNK_TYPE_MAX)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    if (mLoadedCacheChunks[type].data == NULL)
    {
        fbResult = attemptLoadChunkData(type);
        FSBANK_ERRCHECK(fbResult);
    }

    if (mLoadedCacheChunks[type].data == NULL)
    {
        return FSBANK_ERR_CACHE_CHUNKNOTFOUND;
    }
    else
    {
        if (data)
        {
            *data = mLoadedCacheChunks[type].data;
        }
        if (length)
        {
            *length = mLoadedCacheChunks[type].length;
        }
        if (count)
        {
            *count = mLoadedCacheChunks[type].count;
        }

        return FSBANK_OK;
    }
}


FSBANK_RESULT CacheFile::writeChunkData(CHUNK_TYPE type, const void *data, unsigned int length, unsigned int count)
{
    unsigned int chunkSize = length * count;
    char        *chunkData = NULL;

    if (type >= CHUNK_TYPE_MAX || data == NULL || count == 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    chunkData = (char *)FMOD_Memory_Alloc(chunkSize);
    FSBANK_ERRCHECK(chunkData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    FMOD_memcpy(chunkData, data, chunkSize);

    mLoadedCacheChunks[type].length = length;
    mLoadedCacheChunks[type].count  = count;
    mLoadedCacheChunks[type].data   = chunkData;

    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::finalise()
{
    FSBANK_RESULT fbResult = FSBANK_OK;

    if (!mCacheValid && mFile)
    {
        fbResult = writeToFile();
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::attemptLoadChunkData(CHUNK_TYPE type)
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    unsigned int    seekOffset  = sizeof(CACHE_PROPERTIES) + mProperties.encodedLengthBytes;
    unsigned int    fileLength  = 0;

    if (type >= CHUNK_TYPE_MAX)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    fbResult = mFile->getLength(&fileLength);
    FSBANK_ERRCHECK(fbResult);

    while (seekOffset < fileLength)
    {
        unsigned int chunkSize = 0;
        CACHE_CHUNK cacheChunk;

        fbResult = mFile->seek(seekOffset);
        FSBANK_ERRCHECK(fbResult);

        fbResult = mFile->read(&cacheChunk, sizeof(CACHE_CHUNK));
        FSBANK_ERRCHECK(fbResult);

        chunkSize = cacheChunk.length * cacheChunk.count;

        if (cacheChunk.type == type)
        {
            char *chunkData = NULL;
            FMOD::AutoFree autoChunkData;

            chunkData = (char *)FMOD_Memory_Alloc(chunkSize);
            autoChunkData = chunkData;
            FSBANK_ERRCHECK(chunkData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

            fbResult = mFile->read(chunkData, chunkSize);
            FSBANK_ERRCHECK(fbResult);

            mLoadedCacheChunks[type].length = cacheChunk.length;
            mLoadedCacheChunks[type].count  = cacheChunk.count;
            mLoadedCacheChunks[type].data   = chunkData;
            
            autoChunkData.releasePtr();
            return FSBANK_OK;
        }
        
        seekOffset += sizeof(CACHE_CHUNK) + chunkSize;
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::checkCacheUpToDate(const SubSoundSource *subSoundSource, const char *cacheFilePath, bool unicode, bool *cacheUpToDate)
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    unsigned int    cacheFileTime   = 0;
    unsigned int    sourceFileTime  = 0;

    if (subSoundSource == NULL || cacheFilePath == NULL || cacheUpToDate == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    /*
        Get cache last modified time, return if file doesn't exist
    */
    fbResult = getModifyTime(cacheFilePath, &cacheFileTime, unicode);
    FSBANK_ERRCHECK(fbResult);
    
    if (cacheFileTime == 0)
    {
        *cacheUpToDate = false;
        return FSBANK_OK;
    }

    /*
        Get each source file modified time, return if source file is missing or newer than cache file
    */
    for (unsigned int i = 0; i < subSoundSource->numFileNames; i++)
    {
        fbResult = getModifyTime(subSoundSource->fileNames[i], &sourceFileTime, unicode);
        FSBANK_ERRCHECK(fbResult);        

        if (sourceFileTime == 0 || sourceFileTime > cacheFileTime)
        {
            *cacheUpToDate = false;
            return FSBANK_OK;
        }
    }

    *cacheUpToDate = true;
    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::checkCacheValid(const SubSoundSource *subSoundSource, bool *isValid)
{
    unsigned int    fileSize    = 0;
    FSBANK_RESULT   fbResult    = FSBANK_OK;

    if (isValid == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    fbResult = mFile->getLength(&fileSize);
    FSBANK_ERRCHECK(fbResult);

    *isValid = (mProperties.id[0] == 'F' &&
                mProperties.id[1] == 'O' &&
                mProperties.id[2] == 'B' &&
                mProperties.id[3] == 'J' && 
                mProperties.version == CACHE_VERSION &&
                mProperties.fileSize == fileSize &&
                mProperties.buildFormat == subSoundSource->format &&
                mProperties.buildQuality == subSoundSource->quality &&
                mProperties.buildDesiredSampleRate == subSoundSource->desiredSampleRate &&
                mProperties.buildPercentOptimizedRate == subSoundSource->percentOptimizedRate &&
                ((mProperties.buildFlags & FSBANK_BUILD_CACHE_VALIDATION_MASK) == (subSoundSource->buildFlags & FSBANK_BUILD_CACHE_VALIDATION_MASK)));
    
    return FSBANK_OK;
}


FSBANK_RESULT CacheFile::writeToFile()
{
    FSBANK_RESULT fbResult = FSBANK_OK;

    fbResult = mFile->seek(sizeof(CACHE_PROPERTIES) + mProperties.encodedLengthBytes);
    FSBANK_ERRCHECK(fbResult);

    for (int i = 0; i < CHUNK_TYPE_MAX; i++)
    {
        if (mLoadedCacheChunks[i].data)
        {
            CACHE_CHUNK header;

            header.type     = (CHUNK_TYPE)i;
            header.length   = mLoadedCacheChunks[i].length;
            header.count    = mLoadedCacheChunks[i].count;

            fbResult = mFile->write(&header, sizeof(header));
            FSBANK_ERRCHECK(fbResult);

            fbResult = mFile->write(mLoadedCacheChunks[i].data, header.length * header.count);
            FSBANK_ERRCHECK(fbResult);
        }
    }

    fbResult = mFile->getLength(&mProperties.fileSize);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFile->seek(0);
    FSBANK_ERRCHECK(fbResult);

    fbResult = mFile->write(&mProperties, sizeof(mProperties));
    FSBANK_ERRCHECK(fbResult);

    mCacheValid = true;
    return FSBANK_OK;
}


};
