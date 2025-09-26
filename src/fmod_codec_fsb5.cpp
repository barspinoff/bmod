#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_FSB5

#include "fmod.h"
#include "fmod_async.h"
#include "fmod_codec_fsb5.h"
#include "fmod_debug.h"
#include "fmod_dsp_codec.h"
#include "fmod_file.h"
#include "fmod_localcriticalsection.h"
#include "fmod_metadata.h"
#include "fmod_outputi.h"
#include "fmod_soundi.h"
#include "fmod_speakermap.h"
#include "fmod_string.h"

#ifdef PLATFORM_PS3_SPU
    #include "fmod_common_spu.h"
    #include "fmod_spu_printf.h"
    #include "fmod_systemi_spu.h"
    #include <cell/dma.h>
#else
    #include "fmod_systemi.h"
#endif

#ifdef FMOD_SUPPORT_IMAADPCM
    #include "fmod_codec_wav_imaadpcm.h"
#endif

#ifdef FMOD_SUPPORT_GCADPCM
    #include "fmod_codec_gcadpcm.h"
#endif

#if defined(FMOD_SUPPORT_XMA) || defined(FMOD_SUPPORT_ACPXMA)
    #include "fmod_codec_xma.h"
#endif

#if defined(FMOD_SUPPORT_XWMA)
    #include "fmod_codec_xwma.h"
#endif

#ifdef FMOD_SUPPORT_MPEG
    #include "fmod_codec_mpeg.h"
#endif

#ifdef FMOD_SUPPORT_VAG
    #include "fmod_codec_swvag.h"
#endif

#ifdef FMOD_SUPPORT_CELT
    #include "fmod_codec_celt.h"
#endif

#ifdef FMOD_SUPPORT_FSB_VORBIS
	#include "fmod_codec_fsbvorbis.h"
#endif

#if defined(FMOD_SUPPORT_AT9) || defined(FMOD_SUPPORT_ACPAT9)
    #include "fmod_codec_at9.h"
#endif

namespace FMOD
{

#ifndef PLATFORM_PS3_SPU

#ifdef FMOD_FSB5_USEHEADERCACHE
CodecFSB5Cache CodecFSB5::gCacheHead;
#endif

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_CODEC_DESCRIPTION_EX *CodecFSB5::getDescriptionEx()
{
    static FMOD_CODEC_DESCRIPTION_EX fsbcodec5;

    FMOD_memset(&fsbcodec5, 0, sizeof(FMOD_CODEC_DESCRIPTION_EX));

    fsbcodec5.name          = "FMOD FSB 5 Codec";
    fsbcodec5.version       = 0x00010100;
    fsbcodec5.timeunits     = FMOD_TIMEUNIT_PCM | FMOD_TIMEUNIT_RAWBYTES;
    fsbcodec5.open          = &CodecFSB5::openCallback;
    fsbcodec5.close         = &CodecFSB5::closeCallback;
    fsbcodec5.read          = &CodecFSB5::readCallback;
    fsbcodec5.setposition   = &CodecFSB5::setPositionCallback;
    fsbcodec5.getposition   = &CodecFSB5::getPositionCallback;
    fsbcodec5.soundcreate   = &CodecFSB5::soundcreateCallback;
    fsbcodec5.getwaveformat = &CodecFSB5::getWaveFormatCallback;
    fsbcodec5.reset         = &CodecFSB5::resetCallback;
    fsbcodec5.canpoint      = &CodecFSB5::canPointCallback;
    fsbcodec5.gethash       = &CodecFSB5::getHashCallback;
    fsbcodec5.getcontext    = &CodecFSB5::getContextCallback;
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    fsbcodec5.getmemoryused = &CodecFSB5::getMemoryUsedCallback;
#endif

    fsbcodec5.mType         = FMOD_SOUND_TYPE_FSB;
    fsbcodec5.mSize         = sizeof(CodecFSB5);

    return &fsbcodec5;
}

/*
    Use this instead of memcpy, because on some platforms, the compiler optimises out the
    memcpy with just a ldm instruction, since it is memcpying 8 bytes.
*/
inline void subsoundHeaderCopy(FSB_SUBSOUND_HEADER *dest, const FSB_SUBSOUND_HEADER *src)
{
    char *destChar = (char *)dest;
    char *srcChar = (char *)src;

    destChar[0] = srcChar[0];
    destChar[1] = srcChar[1];
    destChar[2] = srcChar[2];
    destChar[3] = srcChar[3];
    destChar[4] = srcChar[4];
    destChar[5] = srcChar[5];
    destChar[6] = srcChar[6];
    destChar[7] = srcChar[7];
}


/*
[
	[DESCRIPTION]
    Read and validate the FSB5 header

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::headerReadCheck()
{
    unsigned int headerSize = sizeof(FSB5_HEADER);

	FMOD_RESULT result = mFile->seek(0, SEEK_SET);
    CHECK_RESULT(result);

    // Assume the version is the latest, ID and sub-version are consistent across versions
    result = mFile->read(&mHeader, 1, sizeof(FSB5_HEADER));
    CHECK_RESULT(result);

    if (FMOD_strncmp(mHeader.id, "FSB5", 4))
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::headerReadCheck", "Header check failed. Not an FSB5\n"));
        return FMOD_ERR_FORMAT;
    }

#ifdef PLATFORM_ENDIAN_BIG
    unsigned int subVersion = FMOD_SWAPENDIAN_DWORD(mHeader.subVersion);
#else
    unsigned int subVersion = mHeader.subVersion;
#endif

    if (subVersion > FSB_SUBVERSION)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::headerReadCheck", "Header check failed. Unknown FSB5 sub-version\n"));
        return FMOD_ERR_FORMAT;
    }

    // Old version detected, restart read and munge
    if (subVersion == 0)
    {
        // In version 0 the header was not packed, so Windows built a 64 byte header with a pad
        // where indicated by FSB5_HEADER_0::pad. Mac would build the correct 60 byte header, so
        // check the header size and only munge if the incorrect 64 byte header is encountered.
        
        unsigned int fileSize;
        result = mFile->getSize(&fileSize);
        CHECK_RESULT(result);

        // These members are unaffected, they are before the pad so this is safe
#ifdef PLATFORM_ENDIAN_BIG
        headerSize = fileSize - FMOD_SWAPENDIAN_DWORD(mHeader.headerChunkSizeBytes) - FMOD_SWAPENDIAN_DWORD(mHeader.namesChunkSizeBytes) - FMOD_SWAPENDIAN_DWORD(mHeader.dataChunkSizeBytes);
#else
        headerSize = fileSize - mHeader.headerChunkSizeBytes - mHeader.namesChunkSizeBytes - mHeader.dataChunkSizeBytes;
#endif

        if (headerSize == sizeof(FSB5_HEADER_0))
        {
	        result = mFile->seek(0, SEEK_SET);
            CHECK_RESULT(result);

            FSB5_HEADER_0 oldHeader;
            result = mFile->read(&oldHeader, 1, sizeof(oldHeader));
            CHECK_RESULT(result);

            FMOD_memset(&mHeader, 0, sizeof(mHeader));
            FMOD_memcpy(&mHeader.id, oldHeader.id, sizeof(mHeader.id));
            mHeader.subVersion              = oldHeader.subVersion;
            mHeader.numSubSounds            = oldHeader.numSubSounds;
            mHeader.headerChunkSizeBytes    = oldHeader.headerChunkSizeBytes;
            mHeader.namesChunkSizeBytes     = oldHeader.namesChunkSizeBytes;
            mHeader.dataChunkSizeBytes      = oldHeader.dataChunkSizeBytes;
            mHeader.dataFormat              = oldHeader.dataFormat;
            mHeader.dataFormatVersion       = oldHeader.dataFormatVersion;
            mHeader.mode                    = oldHeader.mode;
            mHeader.compatibilityHash       = oldHeader.compatibilityHash;
            FMOD_memcpy(&mHeader.guid, &oldHeader.guid, sizeof(mHeader.guid));
        }
    }

#ifdef PLATFORM_ENDIAN_BIG
    mHeader.subVersion           = FMOD_SWAPENDIAN_DWORD(mHeader.subVersion);           
    mHeader.numSubSounds         = FMOD_SWAPENDIAN_DWORD(mHeader.numSubSounds);         
    mHeader.headerChunkSizeBytes = FMOD_SWAPENDIAN_DWORD(mHeader.headerChunkSizeBytes); 
    mHeader.namesChunkSizeBytes  = FMOD_SWAPENDIAN_DWORD(mHeader.namesChunkSizeBytes);  
    mHeader.dataChunkSizeBytes   = FMOD_SWAPENDIAN_DWORD(mHeader.dataChunkSizeBytes);   
    mHeader.dataFormat           = (FMOD_SOUND_FORMAT)FMOD_SWAPENDIAN_DWORD(mHeader.dataFormat);           
    mHeader.dataFormatVersion    = FMOD_SWAPENDIAN_DWORD(mHeader.dataFormatVersion);    
    mHeader.mode                 = FMOD_SWAPENDIAN_DWORD(mHeader.mode);
    // Don't endian swap the hash or guid
#endif
    
    if (mHeader.numSubSounds < 1)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::headerReadCheck", "Header check failed. No reported sub-sounds\n"));
        return FMOD_ERR_FILE_BAD;
    }

    mSrcDataOffset = headerSize + mHeader.headerChunkSizeBytes + mHeader.namesChunkSizeBytes;
    
    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    int             count, numsamples, subsoundindex;
    char           *shdrblock = 0;
    unsigned int    soffset;
    bool            mixedchannels = false;
	bool            swapHeaderEndian = true;

    init(FMOD_SOUND_TYPE_FSB);
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::openInternal", "attempting to open as FSB5..\n"));

    FMOD_RESULT result = headerReadCheck();
    CHECK_RESULT(result);
    
#ifdef FMOD_FSB5_USEHEADERCACHE
    mCacheEntry = 0;
#endif

    mShdrBlock = 0;
    mFlags |= (FMOD_CODEC_FROMFSB | FMOD_CODEC_PADDED4);

    /*
        If there is an inclusion list and the number of subsounds has been set by the user, go into 'sorted mode'.
    */
    numsamples = mHeader.numSubSounds;
    if (userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum && userexinfo->numsubsounds == userexinfo->inclusionlistnum)
    {
        numsamples = userexinfo->inclusionlistnum;
    }

    mNonInterleaved = (mHeader.mode & FSB_NOTINTERLEAVED) ? true : false;
    if (mNonInterleaved)
    {
        if (usermode & FMOD_CREATESTREAM)
        {
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Cannot open a non interleaved FSB as a stream.\n"));
            return FMOD_ERR_FORMAT;
        }

        if (usermode & FMOD_SOFTWARE)
        {
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Cannot open a non interleaved FSB with FMOD_SOFTWARE mode.\n"));
            return FMOD_ERR_FORMAT;
        }
    }

    if ((usermode & FMOD_OPENMEMORY_POINT) && ((mHeader.dataFormat == FMOD_SOUND_FORMAT_PCM16) || (mHeader.dataFormat == FMOD_SOUND_FORMAT_PCM24) ||
                                               (mHeader.dataFormat == FMOD_SOUND_FORMAT_PCM32) || (mHeader.dataFormat == FMOD_SOUND_FORMAT_PCMFLOAT)) &&
#if defined(PLATFORM_ENDIAN_LITTLE)
        (mHeader.mode & FSB_BIGENDIANPCM))
#elif defined(PLATFORM_ENDIAN_BIG)
       !(mHeader.mode & FSB_BIGENDIANPCM))
#endif
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Cannot FMOD_OPENMEMORY_POINT big endian PCM data on little endian platform or vice versa.\n"));
        return FMOD_ERR_MEMORY_CANTPOINT;
    }

#ifdef FMOD_FSB5_USEHEADERCACHE
    bool found = false, noguid = false;
    CodecFSB5Cache *current = 0;
	FSB5_HEADER header;
	FMOD_GUID nullguid = { 0 };
    LocalCriticalSection asynccrit(FMOD::gGlobal->gAsyncCrit, true);
	    
	FMOD_memcpy(&header, &mHeader, sizeof(FSB5_HEADER));
	header.numSubSounds = numsamples;

	if (!FMOD_memcmp(&header.guid, &nullguid, sizeof(FMOD_GUID)))
	{
		found = false;
        noguid = true;
	}
	else
	{
		for (current = (CodecFSB5Cache *)gCacheHead.getNext(); current != &gCacheHead; current = (CodecFSB5Cache *)current->getNext())
		{
			if (!FMOD_memcmp(&header, &current->mHeader, sizeof(FSB5_HEADER)))
			{
				found = true;
				break;
			}
		}
	}

    if (!noguid)
    {
        if (found)
        {
		    current->mShareCount++;
		    swapHeaderEndian = false;

            asynccrit.leave();

            /*
                Busy loop here until other thread has finished loading cache data, we don't want to use the crit because
                we are sharing gAsyncCrit which would mean we would block multiple non-blocking loads from main thread.
            */
            while (current->mStillLoading)
            {
                FMOD_OS_Time_Sleep(5);
            }

            result = mFile->seek(mHeader.headerChunkSizeBytes, SEEK_CUR);
            if (result != FMOD_OK)
            {
                current->mShareCount--;
                return result;
            }

            shdrblock   = current->mShdrData;
            mShdr       = current->mShdr;
            mNamesChunk = current->mNamesChunk;

            mCacheEntry = current;
        }
        else
        {
            shdrblock = 0;
        
		    mCacheEntry = FMOD_Object_Calloc(CodecFSB5Cache);
		    if (!mCacheEntry)
		    {
			    return FMOD_ERR_MEMORY;
		    }

            mCacheEntry->mShdr  = 0;
            mCacheEntry->mShdrData = 0;
            mCacheEntry->mNamesChunk = 0;

		    mCacheEntry->addBefore(&gCacheHead);
		    mCacheEntry->mShareCount = 0;
		    FMOD_memcpy(&mCacheEntry->mHeader, &mHeader, sizeof(FSB5_HEADER));
			
		    if (numsamples != mHeader.numSubSounds)
		    {
			    mCacheEntry->mHeader.numSubSounds = numsamples;      /* Dont cache this stuff. */
			    mCacheEntry->mShdr = 0;
		    }

            mCacheEntry->mStillLoading = true;
        
            asynccrit.leave();
	    }
    }
#endif

    /*
        Allocate and read FSB sample header data, as well as name data if required.
    */
    if (!mShdr)
    {
        mShdr = (FSB_SUBSOUND_HEADER **)FMOD_Memory_Calloc(sizeof(void *) * numsamples);
        if (!mShdr)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    if (!shdrblock)
    {
        int memchunksize = usermode & FMOD_LOWMEM ? mHeader.headerChunkSizeBytes : mHeader.headerChunkSizeBytes + mHeader.namesChunkSizeBytes;

        /*
            Allocate and read FSB sample header data
        */   
        shdrblock = (char *)FMOD_Memory_Calloc(memchunksize);
        if (!shdrblock)
        {
            return FMOD_ERR_MEMORY;
        }
        
        result = mFile->read(shdrblock, 1, memchunksize);
        if (result != FMOD_OK)
        {
            FMOD_Memory_Free(shdrblock);
            return result;
        }

        if (!(usermode & FMOD_LOWMEM) && mHeader.namesChunkSizeBytes)
        {
            mNamesChunk = shdrblock + mHeader.headerChunkSizeBytes;
        }
        else
        {
            mNamesChunk = 0;
        }
    }

#ifdef FMOD_FSB5_USEHEADERCACHE
    if (mCacheEntry)
    {
        if (!found)
        {
            mCacheEntry->mShdrData = shdrblock;       /* pointer to sample header block */
            mCacheEntry->mNamesChunk = mNamesChunk;

            if (numsamples == mHeader.numSubSounds)
            {
	            mCacheEntry->mShdr = mShdr;               /* array of sample header pointers */
            }
        }
    }
    else
#endif
    {
        mShdrBlock = shdrblock;
    }

    waveformat = 0;

    if ((usermode & (FMOD_SOFTWARE | FMOD_HARDWARE)) && !(mOriginalMode & (FMOD_SOFTWARE | FMOD_HARDWARE)))
    {
        usermode &= ~(FMOD_SOFTWARE | FMOD_HARDWARE);
    }
    if ((mMode & (FMOD_SOFTWARE | FMOD_HARDWARE)) && !(mOriginalMode & (FMOD_SOFTWARE | FMOD_HARDWARE)))
    {
        mMode &= ~(FMOD_SOFTWARE | FMOD_HARDWARE);
    }

    mUserMode = usermode;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::openInternal", "FSB contains %d sounds\n", mHeader.numSubSounds));

    /*
        Cache inclusion list to be used in getWaveFormatInternal when getting names
    */
    if (mNamesChunk && userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum && userexinfo->numsubsounds == userexinfo->inclusionlistnum)
    {
        mInclusionList = (unsigned int *)FMOD_Memory_Calloc(userexinfo->inclusionlistnum * sizeof(unsigned int));
        if (!mInclusionList)
        {
            return FMOD_ERR_MEMORY;
        }
    }
    
    /*
        Fill out base class members, also pointing to or allocating storage for them.
    */
    int numchannelsfirst;
    int frequencyfirst;
#ifdef FMOD_SUPPORT_XWMA
    unsigned int maxPCMSize = 0;
    unsigned int maxReadSize = 0;
#endif
    for (soffset = 0, subsoundindex = 0, count = 0; count < mHeader.numSubSounds; count++)
    {
        bool found = true;
        int numchannels, frequency;

        if (userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum && userexinfo->numsubsounds == userexinfo->inclusionlistnum)
        {
            int count2;

            for (count2 = 0; count2 < userexinfo->inclusionlistnum; count2++)
            {
                if (userexinfo->inclusionlist[count2] >= mHeader.numSubSounds)
                {
                    return FMOD_ERR_INVALID_PARAM;
                }

                if (userexinfo->inclusionlist[count2] == count)
                {
                    if (mInclusionList)
                    {
                        mInclusionList[subsoundindex] = userexinfo->inclusionlist[count2];
                    }
                    break;
                }
            }
            if (count2 == userexinfo->inclusionlistnum)
            {
                found = false;
            }
        }

        FSB_SUBSOUND_HEADER *s = (FSB_SUBSOUND_HEADER *)((char *)shdrblock + soffset);
        FSB_SUBSOUND_HEADER tempheader;

        subsoundHeaderCopy(&tempheader, s); /* Copy onto the stack instead of point for alignment reasons, 3DS cannot load a 64bit int from a non 8 byte aligned address. */
        
        #ifdef PLATFORM_ENDIAN_BIG
        if (swapHeaderEndian)	/* Don't swap more than once! */
        {
            tempheader = FMOD_SWAPENDIAN_QWORD(tempheader);
            subsoundHeaderCopy(s, &tempheader);
        }
        #endif        

        int hasmetadata = (int)((tempheader >> FSB_SUBSOUND_METADATA_SHIFT ) & FSB_SUBSOUND_METADATA_MASK);

       /* Sub-sound metadata endian fixup */
        #ifdef PLATFORM_ENDIAN_BIG
        if (hasmetadata && swapHeaderEndian)
        {
            unsigned int metadataoffset = soffset + sizeof(FSB_SUBSOUND_HEADER);
            while (true)
            {
                FSB_METADATA_HEADER *chunkheader = (FSB_METADATA_HEADER *)(shdrblock + metadataoffset);
                FSB_METADATA_HEADER tempmetadataheader;

                FMOD_memcpy(&tempmetadataheader, chunkheader, sizeof(FSB_METADATA_HEADER));
                tempmetadataheader = FMOD_SWAPENDIAN_DWORD(tempmetadataheader);
                FMOD_memcpy(chunkheader, &tempmetadataheader, sizeof(FSB_METADATA_HEADER));
                
                unsigned int metadatalength = (tempmetadataheader >> FSB_METADATA_LENGTH_SHIFT) & FSB_METADATA_LENGTH_MASK;
                unsigned int nextchunk      = (tempmetadataheader >> FSB_METADATA_METADATA_SHIFT) & FSB_METADATA_METADATA_MASK;
                
                /*
                    Add on metadata size to soffset
                */
                metadataoffset += (sizeof(FSB_METADATA_HEADER) + metadatalength);

                if (!nextchunk)
                {
                    /*
                        No more metadata chunks for this subsound
                    */
                    break;
                }
            }
        }
        #endif

        if (found)
        {
            FMOD_CODEC_WAVEFORMAT waveformat;

            mShdr[subsoundindex] = s;

            getWaveFormatInternal(subsoundindex, &waveformat, true);

            numchannels = waveformat.channels;
            frequency   = waveformat.frequency;

            if (!subsoundindex)
            {
                numchannelsfirst = numchannels; // Store the number of channels that the first sample has.
                frequencyfirst = frequency;
            }

            /*
                Some additional compatibility testing
            */
            if (numchannels > 2 && !(usermode & FMOD_CREATESTREAM))
            {
                if (mHeader.dataFormat == FMOD_SOUND_FORMAT_MPEG)
                {
                    FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Error!  Tried to load %d channel MP2/MP3.  Static codecs can only support stereo maximum.  Multichannel MP2/MP3 can only be streamed.\n", numchannels));
                    return FMOD_ERR_TOOMANYCHANNELS;
                }
                else if (mHeader.dataFormat == FMOD_SOUND_FORMAT_CELT)
                {
                    FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Error!  Tried to load %d channel CELT.  Static codecs can only support stereo maximum.  Multichannel CELT can only be streamed.\n", numchannels));
                    return FMOD_ERR_TOOMANYCHANNELS;
                }
            }
        }

        /*
            For getWaveFormat to calculate lenbytes of last subsound
        */
        if (count + 1 == mHeader.numSubSounds)
        {
            mLastHeader = s;
        }

        /*
            Offset to next subsound header
        */
        soffset += sizeof(FSB_SUBSOUND_HEADER);

        /*
            Go through metadata if it exists
        */
        if (hasmetadata)
        {
            while (true)
            {
                FSB_METADATA_HEADER *chunkheader = (FSB_METADATA_HEADER *)(shdrblock + soffset);
                FSB_METADATA_HEADER tempmetadataheader;

                FMOD_memcpy(&tempmetadataheader, chunkheader, sizeof(FSB_METADATA_HEADER));
                
                FSB_METADATA metadatatype   = (FSB_METADATA)((tempmetadataheader >> FSB_METADATA_ID_SHIFT) & FSB_METADATA_ID_MASK);
                unsigned int metadatalength = (tempmetadataheader >> FSB_METADATA_LENGTH_SHIFT) & FSB_METADATA_LENGTH_MASK;
                unsigned int nextchunk      = (tempmetadataheader >> FSB_METADATA_METADATA_SHIFT) & FSB_METADATA_METADATA_MASK;

                if (found)
                {
                    char *metadata = shdrblock + soffset + sizeof(FSB_METADATA_HEADER);

                    switch (metadatatype)
                    {
                        case FSB_METADATA_LENGTH:
                        case FSB_METADATA_FREQUENCY:
                        {
                            if (metadatalength != 4)
                            {
                                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "incorrect metadata length, possible corrupt fsb.\n"));
                                return FMOD_ERR_INTERNAL;
                            }

                            break;
                        }
                        case FSB_METADATA_CHANNELS:
                        case FSB_METADATA_SPEAKERMAP:
                        {
                            if (metadatalength != 1)
                            {
                                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "incorrect metadata length, possible corrupt fsb.\n"));
                                return FMOD_ERR_INTERNAL;
                            }

                            break;
                        }
                        case FSB_METADATA_LOOPPOINTS:
                        {
                            if (metadatalength != 8)
                            {
                                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "incorrect metadata length, possible corrupt fsb.\n"));
                                return FMOD_ERR_INTERNAL;
                            }

                            break;
                        }
                        case FSB_METADATA_SYNCPOINTS:
                        case FSB_METADATA_SYNCPOINTSNONAMES:
                        {
                            if (!mSyncPointData)
                            {
                                mSyncPointData = (char **)FMOD_Memory_Calloc(numsamples * sizeof(char *));
                                if (!mSyncPointData)
                                {
                                    return FMOD_ERR_MEMORY;
                                }
                            }

                            mSyncPointData[subsoundindex] = metadata;
                        
                            break;
                        }
                        #ifdef FMOD_SUPPORT_XMA
                        case FSB_METADATA_XMASEEKTABLE:
                        {
                            mXMASeekable = true;

                            if (metadatalength > (100*1024*1024))
                            {
                                FLOG((FMOD_DEBUG_LEVEL_WARNING, __FILE__, __LINE__, "CodecFSB5::openInternal", "ERROR!  This file is corrupted.  Please rebuild with a newer version of FMOD Designer.\n"));
                                return FMOD_ERR_FORMAT;
                            }
                        
                            break;
                        }
                        #endif
                        #ifdef FMOD_SUPPORT_ACPXMA
                        case FSB_METADATA_XMASEEKTABLE:
                        {
                            int *seekTable = (int *)metadata;

                            if ((metadatalength < (3 * sizeof(int))) || (metadatalength > (100 * 1024 * 1024)))
                            {
                                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "ERROR! XMA seektable size %d is invald, possibly corrupt.\n", metadatalength));
                                return FMOD_ERR_FORMAT;
                            }

                            if (swapHeaderEndian)
                            {
                                for (int i = 0; i < (metadatalength / sizeof(int)); i++)
                                {
                                    seekTable[i] = FMOD_SWAPENDIAN_DWORD(seekTable[i]);
                                }
                            }
                        
                            break;
                        }
                        #endif
                        #ifdef FMOD_SUPPORT_GCADPCM
                        case FSB_METADATA_GCADPCMCONTEXT:
                        {
                            /*
                                Sanity check, something is wrong if this fails.
                            */
                            if (metadatalength != sizeof(FMOD_GCADPCMINFO) * numchannels)
                            {
                                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "GCADPCM metadata length mismatch! (%d != %d!!)\n"));

                                return FMOD_ERR_INTERNAL;
                            }

                            FMOD_GCADPCMINFO *info = (FMOD_GCADPCMINFO *)metadata;

                            #ifdef PLATFORM_3DS
                            /*
                                3DS is little endian, we need to swap the context data back
                            */
                            if (swapHeaderEndian)	/* Don't swap more than once! */
                            {
                                for (unsigned int chan = 0; chan < numchannels; chan++)
                                {
                                    for (unsigned int i = 0; i < 16; i++)
                                    {
                                        info[chan].coef[i]       = FMOD_SWAPENDIAN_WORD(info[chan].coef[i]);
                                    }

                                    info[chan].gain              = FMOD_SWAPENDIAN_WORD(info[chan].gain);
                                    info[chan].pred_scale        = FMOD_SWAPENDIAN_WORD(info[chan].pred_scale);
                                    info[chan].yn1               = FMOD_SWAPENDIAN_WORD(info[chan].yn1);
                                    info[chan].yn2               = FMOD_SWAPENDIAN_WORD(info[chan].yn2);
                                    info[chan].loop_pred_scale   = FMOD_SWAPENDIAN_WORD(info[chan].loop_pred_scale);
                                    info[chan].loop_yn1          = FMOD_SWAPENDIAN_WORD(info[chan].loop_yn1);
                                    info[chan].loop_yn2          = FMOD_SWAPENDIAN_WORD(info[chan].loop_yn2);
                                }
                            }
                            #endif

                            break;
                        }
                        #endif
                        #if defined(FMOD_SUPPORT_AT9) 
                        case FSB_METADATA_AT9CONFIGDATA:
                        {                            
                            if (mHeader.dataFormatVersion == 0)
                            {
                                // Original Vita only implementation
                                unsigned int numstreams = (numchannels + 1) / 2;
                                if (metadatalength != (4 * numstreams))
                                {
                                    FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "incorrect metadata length, possible corrupt fsb.\n"));
                                    return FMOD_ERR_INTERNAL;
                                }
                            }
                            else
                            {
                                // Vita and PS4 shared banks
                                unsigned int numstreams = (numchannels + 1) / 2;
                                if (metadatalength != ((4 * numstreams)) + sizeof(FSB_AT9_CODEC_SETUP))
                                {
                                    FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "incorrect metadata length, possible corrupt fsb.\n"));
                                    return FMOD_ERR_INTERNAL;
                                }
                            }

                             break;
                        }
                        #endif
                        #if defined(FMOD_SUPPORT_ACPAT9)
                        case FSB_METADATA_AT9CONFIGDATA:
                        {
                            if (mHeader.dataFormatVersion == 0)
                            {                                
                                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "fsb is an unsupported version, please rebuild.\n"));
                                return FMOD_ERR_FORMAT;
                            }

                            unsigned int numstreams = (numchannels + 1) / 2;
                            if (metadatalength != ((SCE_AJM_DEC_AT9_CONFIG_DATA_SIZE * numstreams)) + sizeof(FSB_AT9_CODEC_SETUP))
                            {
                                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "incorrect metadata length, possible corrupt fsb.\n"));
                                return FMOD_ERR_INTERNAL;
                            }

                            break;
                        }
                        #endif
                        #ifdef FMOD_SUPPORT_XWMA
                        case FSB_METADATA_XWMAFORMATDATA:
                        {
                            /*
                                Determine the maximum PCM and File buffer size required by these subsounds
                            */
                            FSB_XWMA_FORMAT *formatData = NULL;
                            result = getContextInternal(subsoundindex, (void **)&formatData);
                            CHECK_RESULT(result);

                            WAVEFORMATEX format;
                            format.cbSize = sizeof(format);
                            format.nAvgBytesPerSec = formatData->avgBytesPerSecond;
                            format.nBlockAlign = formatData->blockAlign;
                            format.nChannels = numchannels;
                            format.nSamplesPerSec = frequency;
                            format.wBitsPerSample = 16;
                            format.wFormatTag = formatData->formatTag;
                        
                            maxPCMSize = FMOD_MAX(maxPCMSize, XAUDIO2::XWMADecodeGetRequiredBufferSize(&format));
                            maxReadSize = FMOD_MAX(maxReadSize, formatData->blockAlign);
                        
                            break;
                        }
                        #endif
                        #ifdef FMOD_SUPPORT_FSB_VORBIS
                        case FSB_METADATA_VORBISCODECSETUPDATA:
                        {
                            int seekLength;
                            FMOD_VORBIS_SEEKENTRY* seekTable;
                            if (mHeader.dataFormatVersion == 0)
                            {
                                FSB_VORBIS_CODEC_SETUP *codecSetupData = NULL;
                                result = getContextInternal(subsoundindex, (void **)&codecSetupData);
                                CHECK_RESULT(result);

                                int dataLength = codecSetupData->dataLength;
                                int hash = codecSetupData->hash;
                                seekLength = codecSetupData->seekLength;
                                #ifdef PLATFORM_ENDIAN_BIG
                                dataLength = FMOD_SWAPENDIAN_DWORD(dataLength);
                                seekLength = FMOD_SWAPENDIAN_DWORD(seekLength);
                                hash = FMOD_SWAPENDIAN_DWORD(hash);
                                #endif                

                                if (dataLength > 0)
                                {                           
                                    FMOD_RESULT result = CodecVorbis::addCodecSetup(numchannels, frequency, hash, (unsigned char*) codecSetupData + sizeof(FSB_VORBIS_CODEC_SETUP) + seekLength, dataLength);
                                    CHECK_RESULT(result);
                                }

                                seekTable = (FMOD_VORBIS_SEEKENTRY*)(codecSetupData + 1);
                            }
                            else
                            {                                
                                FSB_VORBIS_CODEC_SETUP2 *codecSetupData = NULL;
                                result = getContextInternal(subsoundindex, (void **)&codecSetupData);
                                CHECK_RESULT(result);
                                
                                int hash = codecSetupData->hash;
                                seekLength = codecSetupData->seekLength;
                                #ifdef PLATFORM_ENDIAN_BIG
                                seekLength = FMOD_SWAPENDIAN_DWORD(seekLength);
                                hash = FMOD_SWAPENDIAN_DWORD(hash);
                                #endif                
                                
                                FMOD_RESULT result = CodecVorbis::addCodecSetup(numchannels, frequency, hash, NULL, 0);
                                CHECK_RESULT(result);

                                seekTable = (FMOD_VORBIS_SEEKENTRY*)(codecSetupData + 1);
                            }
                            
                            #ifdef PLATFORM_ENDIAN_BIG                            
                            if (swapHeaderEndian)	/* Don't swap more than once! */
                            {
                                for (int i = 0; i < seekLength / sizeof(FMOD_VORBIS_SEEKENTRY); i++)
                                {
                                    seekTable[i].pcmPos = FMOD_SWAPENDIAN_DWORD(seekTable[i].pcmPos);
                                    seekTable[i].filePos = FMOD_SWAPENDIAN_DWORD(seekTable[i].filePos);
                                }
                            }
                            #endif

                            break;
                        }
                        #endif

                        default:
                        {
                            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "FSB contains FMOD_SOUND_FORMAT %d, which is not supported on this platform!\n", mHeader.dataFormat));
                            return FMOD_ERR_FORMAT;
                        }
                    }
                }

                /*
                    Add on metadata size to soffset
                */
                soffset += (sizeof(FSB_METADATA_HEADER) + metadatalength);

                if (!nextchunk)
                {
                    /*
                        No more metadata chunks for this subsound
                    */
                    break;
                }
            }
        }

        if (found)
        {
            subsoundindex++;

            if (numchannels != numchannelsfirst)
            {
                mixedchannels = true;
            }

            if (numchannels > mChannels)
            {
                mChannels = numchannels;
            }
        }
    }

    if (mMode & FMOD_SOFTWARE && mChannels > mSystem->mMaxInputChannels)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Error - A sound with %d channels is in this FSB but the software engine has only been set up to support %d.  See System::setSoftwareFormat and inputchannels parameter.\n", mChannels, mSystem->mMaxInputChannels));
        return FMOD_ERR_TOOMANYCHANNELS;
    }

    /*
        Now that we know the format, we can check if its compatible with non-interleaved mode.
    */
    if (mNonInterleaved && mSystem->mOutput->mDescription.getsamplemaxchannels)
    {
        FMOD_CODEC_WAVEFORMAT waveformat;
        getWaveFormatInternal(0, &waveformat);
        if (mSystem->mOutput->mDescription.getsamplemaxchannels(mSystem->mOutput, usermode, waveformat.format) > 1)
        {
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Error - Cannot open a non interleaved FSB with current output mode.\n"));
            return FMOD_ERR_FORMAT;
        }
    }

    /*
        Set up format specific stuff.
    */
    switch (mHeader.dataFormat)
    {
        case FMOD_SOUND_FORMAT_PCM8:
        case FMOD_SOUND_FORMAT_PCM16:
        case FMOD_SOUND_FORMAT_PCMFLOAT:
        #ifdef FMOD_SUPPORT_GCADPCM
        case FMOD_SOUND_FORMAT_GCADPCM:
        #endif
        #ifdef FMOD_SUPPORT_HEVAG
        case FMOD_SOUND_FORMAT_HEVAG:
        #endif
        {
            break;  // These formats are supported, but require no specific setup
        }
        #ifdef FMOD_SUPPORT_IMAADPCM
        case FMOD_SOUND_FORMAT_IMAADPCM:
        {
            mReadBufferLength     = 36 * (mChannels < 2 ? 2 : mChannels);
            mPCMBufferLength      = 64;
	        mPCMBufferLengthBytes = mPCMBufferLength * sizeof(signed short) * (mChannels < 2 ? 2 : mChannels);

            if (usermode & FMOD_CREATECOMPRESSEDSAMPLE)
            {
                mDecodeADPCM = true;
            }

            if (mDecodeADPCM)
            {
                mADPCM = FMOD_Object_Calloc(CodecWav);
                if (!mADPCM)
                {
                    return FMOD_ERR_MEMORY;
                }
                
                FMOD_memcpy(&mADPCM->mDescription, CodecWav::getDescriptionEx(), sizeof(FMOD_CODEC_DESCRIPTION_EX));
                mADPCM->mDescription.getwaveformat = &Codec::defaultGetWaveFormat;

                mADPCM->mFile = mFile;
                mADPCM->mWaveFormatMemory = (FMOD_CODEC_WAVEFORMAT *)FMOD_Memory_Calloc(sizeof(FMOD_CODEC_WAVEFORMAT));
                if (!mADPCM->mWaveFormatMemory)
                {
                    return FMOD_ERR_MEMORY;
                }
                mADPCM->waveformat = mADPCM->mWaveFormatMemory;
                mADPCM->mPCMBufferLengthBytes = mPCMBufferLengthBytes;
            }

            break;
        }
        #endif
        #ifdef FMOD_SUPPORT_VAG
        case FMOD_SOUND_FORMAT_VAG:   
        {
            bool decodevag = true;
     
            #if defined (PLATFORM_PSP) || defined(PLATFORM_NGP)
            if (!(usermode & FMOD_SOFTWARE))   
            {
                mMode |= FMOD_HARDWARE;

                decodevag = false;
            }
            #endif        
            
            if (decodevag)
            {
                mVAG = FMOD_Object_Calloc(CodecVAG);
                if (!mVAG)
                {
                    return FMOD_ERR_MEMORY;
                }            
                
                mPCMBufferLength = 28 * mChannels;
                mPCMBufferLengthBytes = 56 * mChannels;

                FMOD_memcpy(&mVAG->mDescription, CodecVAG::getDescriptionEx(), sizeof(FMOD_CODEC_DESCRIPTION_EX));
                mVAG->mDescription.getwaveformat = &Codec::defaultGetWaveFormat;

                mVAG->mFile = mFile;
                mVAG->mWaveFormatMemory = (FMOD_CODEC_WAVEFORMAT *)FMOD_Memory_Calloc(sizeof(FMOD_CODEC_WAVEFORMAT));
                if (!mVAG->mWaveFormatMemory)
                {
                    return FMOD_ERR_MEMORY;
                }
                mVAG->waveformat = mVAG->mWaveFormatMemory;
                mVAG->mPCMBufferLengthBytes = mPCMBufferLengthBytes;           
            }

            break;
        }
        #endif
        #ifdef FMOD_SUPPORT_XMA
        case FMOD_SOUND_FORMAT_XMA:
        {
            int dataoffset = 0;

            mXMA = FMOD_Object_Calloc(CodecXMA);
            if (!mXMA)
            {
                return FMOD_ERR_MEMORY;
            }            
            
            FMOD_memcpy(&mXMA->mDescription, CodecXMA::getDescriptionEx(), sizeof(FMOD_CODEC_DESCRIPTION_EX));
            mXMA->mDescription.getwaveformat = &Codec::defaultGetWaveFormat;          
            
            mXMA->mXMASeekable = mXMASeekable;

            mXMA->mFile = mFile;
            mXMA->mWaveFormatMemory = (FMOD_CODEC_WAVEFORMAT *)FMOD_Memory_Calloc(sizeof(FMOD_CODEC_WAVEFORMAT));
            if (!mXMA->mWaveFormatMemory)
            {
                return FMOD_ERR_MEMORY;
            }
            mXMA->waveformat            = mXMA->mWaveFormatMemory;
            mXMA->waveformat->frequency = frequencyfirst;

            mXMA->mBlockSize = 32*1024;
            
            if (mixedchannels)
            {
                mXMA->mFlags |= FMOD_CODEC_FSBXMAMIXEDCHANNELS;
            }

            if (!(usermode & FMOD_CREATECOMPRESSEDSAMPLE))
            {               
                result = mXMA->XMAInit((mChannels + 1) / 2);    /* stream for every stereo pair. (and if odd, 1 for last mono channel as well) */
                if (result != FMOD_OK)
                {
                    return result;
                }
            }

            break;
        }
        #endif
        #ifdef FMOD_SUPPORT_MPEG
        case FMOD_SOUND_FORMAT_MPEG:
        {
            #ifdef FMOD_SUPPORT_MPEG_SONYDECODER
            if (mHeader.dataFormatVersion == FSB_MPEG_MP2_VERSION)
            {
                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Error!  Only MP3 format is supported when using the Sony MP3 decoder.\n"));
                return FMOD_ERR_FORMAT;
            }
            #endif

            mMPEG = FMOD_Object_Calloc(CodecMPEG);
            if (!mMPEG)
            {
                return FMOD_ERR_MEMORY;
            }            
            
            if (!CodecMPEG::gInitialized)
            {
                CodecMPEG::initAll();
                CodecMPEG::gInitialized = true;
            }
            
            FMOD_memcpy(&mMPEG->mDescription, CodecMPEG::getDescriptionEx(), sizeof(FMOD_CODEC_DESCRIPTION_EX));
            mMPEG->mDescription.getwaveformat = &Codec::defaultGetWaveFormat;          

            mMPEG->mFile = mFile;
            mMPEG->mWaveFormatMemory = (FMOD_CODEC_WAVEFORMAT *)FMOD_Memory_Calloc(sizeof(FMOD_CODEC_WAVEFORMAT));
            if (!mMPEG->mWaveFormatMemory)
            {
                return FMOD_ERR_MEMORY;
            }
            mMPEG->waveformat        = mMPEG->mWaveFormatMemory;
            mMPEG->mSystem           = mSystem;
            
            mPCMBufferLength             = 1152;
            mMPEG->mPCMBufferLength      = 1152;
            mMPEG->mPCMBufferLengthBytes = 1152 * sizeof(signed short) * (mChannels < 2 ? 2 : mChannels);
            mMPEG->mPCMFrameLengthBytes  = 1152 * sizeof(signed short) * (mChannels < 2 ? 2 : mChannels);
            mMPEG->mChannels             = 0;
            mMPEG->mFlags               |= (FMOD_CODEC_FROMFSB | FMOD_CODEC_PADDED4);

            if (!(usermode & FMOD_CREATECOMPRESSEDSAMPLE))
            {
                mMPEG->mMemoryBlockMemory = (CodecMPEG_MemoryBlock *)FMOD_Memory_Calloc(sizeof(CodecMPEG_MemoryBlock) * (mChannels > 2 ? mChannels : 1) + 16);
                if (!mMPEG->mMemoryBlockMemory)
                {
                    return FMOD_ERR_MEMORY;
                }
                mMPEG->mMemoryBlock = (CodecMPEG_MemoryBlock *)FMOD_ALIGNPOINTER(mMPEG->mMemoryBlockMemory, 16);

                mMPEG->mPCMBufferMemory = (unsigned char *)FMOD_Memory_Calloc(mMPEG->mPCMBufferLengthBytes + 16);
                if (!mMPEG->mPCMBufferMemory)
                {
                    return FMOD_ERR_MEMORY;
                }
                mMPEG->mPCMBuffer = (unsigned char *)FMOD_ALIGNPOINTER(mMPEG->mPCMBufferMemory, 16);

                if (mChannels > 2)
                {
                    mMPEG->mChannels = mChannels;
                }

                mMPEG->resetFrame();
                
                for (count = 0; count < (mChannels > 2 ? mChannels : 1); count++)
                {
                    mMPEG->mMemoryBlock[count].mHasXingNumFrames  = false;
                    mMPEG->mMemoryBlock[count].mHasXingToc        = false;
                    mMPEG->mMemoryBlock[count].mFrameSizeOld      = -1;

                    #ifndef FMOD_SUPPORT_MPEG_SONYDECODER

                    mMPEG->mMemoryBlock[count].mSynthBo           = 1;
                    mMPEG->mMemoryBlock[count].mLayer             = 0;
                    mMPEG->mMemoryBlock[count].mSynthBuffs        = (float *)FMOD_ALIGNPOINTER(mMPEG->mMemoryBlock[count].mSynthBuffsMem, 16);

                    #endif
                }
            }

            break;
        }
        #endif
        #ifdef FMOD_SUPPORT_CELT
        case FMOD_SOUND_FORMAT_CELT:
        {
            int bitstreamversion, error = 0;

            mCELT = FMOD_Object_Calloc(CodecCELT);
            if (!mCELT)
            {
                return FMOD_ERR_MEMORY;
            }

            /*
                Check bitstream version.
            */
            bitstreamversion = mHeader.dataFormatVersion;
            if (bitstreamversion != CELT_BITSTREAM_VERSION)
            {
                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "CELT bitstream version not supported (found %08x, needs to be %08x).\n", bitstreamversion, CELT_BITSTREAM_VERSION));
                return FMOD_ERR_FORMAT;
            }

            mCELT->mMode = celt_mode_create(FMOD_CELT_RATE, FMOD_CELT_FRAMESIZESAMPLES, &error);
            if (error != CELT_OK)
            {
                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Error (%d) creating CELT mode\n", error));
                return FMOD_ERR_INTERNAL;
            }
            
            if (celt_decoder_get_size_custom(mCELT->mMode, 2) != FMOD_CELT_DECODERSIZE)
            {
                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Error! - FMOD has not updated its static decoder size from %d to %d bytes.  Contact support@fmod.org!!\n", FMOD_CELT_DECODERSIZE, celt_decoder_get_size_custom(mCELT->mMode, 2)));
                return FMOD_ERR_INTERNAL;
            }            
            
            FMOD_memcpy(&mCELT->mDescription, CodecCELT::getDescriptionEx(), sizeof(FMOD_CODEC_DESCRIPTION_EX));
            mCELT->mDescription.getwaveformat = &Codec::defaultGetWaveFormat;

            mCELT->mSystem = mSystem;
            mCELT->mFile   = mFile;
            mCELT->mWaveFormatMemory = (FMOD_CODEC_WAVEFORMAT *)FMOD_Memory_Calloc(sizeof(FMOD_CODEC_WAVEFORMAT));
            if (!mCELT->mWaveFormatMemory)
            {
                return FMOD_ERR_MEMORY;
            }
            mCELT->waveformat = mCELT->mWaveFormatMemory;

            mPCMBufferLength             = FMOD_CELT_FRAMESIZESAMPLES;
            mCELT->mPCMBufferLength      = FMOD_CELT_FRAMESIZESAMPLES;
            #ifdef FMOD_CELT_USEINT16
            mCELT->mPCMBufferLengthBytes = FMOD_CELT_FRAMESIZESAMPLES * sizeof(signed short) * (mChannels < 2 ? 2 : mChannels);
            #else
            mCELT->mPCMBufferLengthBytes = FMOD_CELT_FRAMESIZESAMPLES * sizeof(float) * (mChannels < 2 ? 2 : mChannels) * 2;
            #endif

            if (!(usermode & FMOD_CREATECOMPRESSEDSAMPLE))
            {
                int numstreams = (mChannels + 1) / 2;     /* stream for every stereo pair. */
            
                mCELT->mPCMBufferMemory = (unsigned char *)FMOD_Memory_Calloc(mCELT->mPCMBufferLengthBytes + 16);
                if (!mCELT->mPCMBufferMemory)
                {
                    return FMOD_ERR_MEMORY;
                }
                mCELT->mPCMBuffer = (unsigned char *)FMOD_ALIGNPOINTER(mCELT->mPCMBufferMemory, 16);

                mCELT->mDecoderMem = (char *)FMOD_Memory_Calloc((FMOD_CELT_DECODERSIZE * numstreams) + 16);
                if (!mCELT->mDecoderMem)
                {
                    return FMOD_ERR_MEMORY;
                }

				unsigned char* decoderBase = (unsigned char*)FMOD_ALIGNPOINTER(mCELT->mDecoderMem, 16);

                for (count = 0; count < numstreams; count++)
                {
                    mCELT->mDecoder[count] = (CELTDecoder *)(decoderBase + (FMOD_CELT_DECODERSIZE * count));
                    celt_decoder_init_custom(mCELT->mDecoder[count], mCELT->mMode, mChannels < 2 ? 1 : 2, &error);
                    if (error != CELT_OK)
                    {
                        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "Error (%d) initializing CELT decoder\n", error));
                        return FMOD_ERR_INTERNAL;
                    }
                }
            }

            break;
        }
        #endif
        #ifdef FMOD_SUPPORT_AT9
        case FMOD_SOUND_FORMAT_AT9:
        {
            mAT9 = FMOD_Object_Calloc(CodecAT9);
            if (!mAT9)
            {
                return FMOD_ERR_MEMORY;
            }            
            
            FMOD_memcpy(&mAT9->mDescription, CodecAT9::getDescriptionEx(), sizeof(FMOD_CODEC_DESCRIPTION_EX));
            mAT9->mFile = mFile;

            result = mAT9->allocateMemory(mChannels);
            CHECK_RESULT(result);

            break;
        }
        #endif
        #ifdef FMOD_SUPPORT_ACPXMA
        case FMOD_SOUND_FORMAT_XMA:
        {
            mPCMBufferLength = CodecXMA::PCM_BUFFER_SIZE;

            if (!(usermode & FMOD_CREATECOMPRESSEDSAMPLE))
            {
                mXMA = FMOD_Object_Calloc(CodecXMA);
                if (!mXMA)
                {
                    return FMOD_ERR_MEMORY;
                } 
            
                mXMA->mFile = mFile;

                result = mXMA->allocateMemory(mChannels);
                CHECK_RESULT(result);

                result = mXMA->initDecoder(mChannels);
                CHECK_RESULT(result);
            }

            break;
        }
        #endif
        #if defined(FMOD_SUPPORT_ACPAT9)
        case FMOD_SOUND_FORMAT_AT9:
        {
            if (!(usermode & FMOD_CREATECOMPRESSEDSAMPLE))
            {
                mAT9 = FMOD_Object_Calloc(CodecAT9);
                if (!mAT9)
                {
                    return FMOD_ERR_MEMORY;
                }

                mAT9->mFile = mFile;

                result = mAT9->initDecoder(mChannels, false);
                CHECK_RESULT(result);
            }

            break;
        }
        #endif
        #ifdef FMOD_SUPPORT_XWMA
        case FMOD_SOUND_FORMAT_XWMA:
        {
            mXWMA = FMOD_Object_Calloc(CodecXWMA);
            if (!mXWMA)
            {
                return FMOD_ERR_MEMORY;
            }            
            
            FMOD_memcpy(&mXWMA->mDescription, CodecXWMA::getDescriptionEx(), sizeof(FMOD_CODEC_DESCRIPTION_EX));
            mXWMA->mFile = mFile;

            result = mXWMA->allocateMemory(maxPCMSize, maxReadSize);
            CHECK_RESULT(result);

            break;
        }
        #endif
		
		#ifdef FMOD_SUPPORT_FSB_VORBIS
		case FMOD_SOUND_FORMAT_VORBIS:
		{
            mVorbis = FMOD_Object_Calloc(CodecVorbis);
            if (!mVorbis)
            {
                return FMOD_ERR_MEMORY;
            }            
            
            FMOD_memcpy(&mVorbis->mDescription, CodecVorbis::getDescriptionEx(), sizeof(FMOD_CODEC_DESCRIPTION_EX));
            mVorbis->mFile = mFile;
            mVorbis->mSystem = mSystem;

            // Configure for bitstream version
            if (mHeader.dataFormatVersion == 0)
            {
                // Version 0 contains packet length in first four bytes,
                // followed by 16 bytes of info no longer needed
                mVorbis->mHeaderPacketLengthBytes = sizeof(unsigned int);
                mVorbis->mHeaderBytes = sizeof(FMOD_VORBIS_PACKETHEADER);
            }
            else
            {
                // Version 1 header contains just packet length in two bytes
                mVorbis->mHeaderPacketLengthBytes = sizeof(unsigned short);
                mVorbis->mHeaderBytes = sizeof(unsigned short);
            }

			
            mVorbis->mWaveFormatMemory = (FMOD_CODEC_WAVEFORMAT *)FMOD_Memory_Calloc(sizeof(FMOD_CODEC_WAVEFORMAT));
            if (!mVorbis->mWaveFormatMemory)
            {
                return FMOD_ERR_MEMORY;
            }
            mVorbis->waveformat            = mVorbis->mWaveFormatMemory;
            			
            if (!(usermode & FMOD_CREATECOMPRESSEDSAMPLE))
            {
				// allocate DSP state
                mVorbis->mStateMem = FMOD_Memory_Calloc(mVorbis->getStateMemoryRequired(mChannels) + 16);
                if (!mVorbis->mStateMem)
                {
                    return FMOD_ERR_MEMORY;
                }
				
				void* stateBase = (void*)FMOD_ALIGNPOINTER(mVorbis->mStateMem, 16);
                mVorbis->setStateMemory(stateBase, mChannels);

			}

            break;
		}
		#endif

        default:
        {
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::openInternal", "FSB contains FMOD_SOUND_FORMAT %d, which is not supported on this platform!\n", mHeader.dataFormat));
            return FMOD_ERR_FORMAT;
        }
    }

#ifdef FMOD_FSB5_USEHEADERCACHE
    if (mCacheEntry)
    {
        mCacheEntry->mStillLoading = false;
    }
#endif

    /*
        ======================================================

        ALLOCATE BUFFERS

        ======================================================
    */
    if (!(usermode & FMOD_CREATECOMPRESSEDSAMPLE))  /* There's going to be a global readbuff and unique pcm buffs for every dspcodec, dont alloc them here. */
    {
        if (mReadBufferLength)
        {
            mReadBuffer = (unsigned char *)FMOD_Memory_Calloc(mReadBufferLength);
            if (!mReadBuffer)
            {
                return FMOD_ERR_MEMORY;
            }
        }

        if (mPCMBufferLengthBytes)
        {
            mPCMBufferMemory = (unsigned char *)FMOD_Memory_Calloc(mPCMBufferLengthBytes + 16);
            if (!mPCMBufferMemory)
            {
                return FMOD_ERR_MEMORY;
            }
            mPCMBuffer = (unsigned char *)FMOD_ALIGNPOINTER(mPCMBufferMemory, 16);
        }
    }
    
    numsubsounds = numsamples;
    
    if (userexinfo && userexinfo->inclusionlist && userexinfo->inclusionlistnum && userexinfo->numsubsounds == userexinfo->inclusionlistnum)
    {
        mHeader.numSubSounds = numsamples;
        userexinfo->inclusionlist = 0;
        userexinfo->inclusionlistnum = 0;   /* Get rid of the inclusionlist. */
    }

    /*
        ======================================================
        
        SET UP CODEC POOLS

        ======================================================
    */
    if (usermode & FMOD_CREATECOMPRESSEDSAMPLE)
    {
        if (0)
        {
        }
        #ifdef FMOD_SUPPORT_XMA
        /*
            Create a pool of XMA codecs if using realtime software mixed xma playback.
        */
        else if (mXMA)
        {
            int count;

            if (mChannels > 2)                           
            {
                return FMOD_ERR_TOOMANYCHANNELS;    /* Sorry we're only allocating memory for a pool of maximum stereo voices. */
            }
        
            getWaveFormatInternal(0, &mXMA->waveformat[0]);

            #ifdef FMOD_SUPPORT_DSPCODEC
            if (!mSystem->mDSPCodecPool_XMA.mNumDSPCodecs)
            {
                result = mSystem->mDSPCodecPool_XMA.init(FMOD_DSP_CATEGORY_DSPCODECXMA, 512, mSystem->mAdvancedSettings.maxXMAcodecs ? mSystem->mAdvancedSettings.maxXMAcodecs : FMOD_ADVANCEDSETTINGS_MAXXMACODECS);
                if (result != FMOD_OK)
                {
                    return result;
                }
        
                for (count = 0; count < mSystem->mDSPCodecPool_XMA.mNumDSPCodecs; count++)
                {
                    DSPCodec *dspcodec   = SAFE_CAST(DSPCodec, mSystem->mDSPCodecPool_XMA.mPool[count]);
                    CodecXMA *xma        = (CodecXMA *)dspcodec->mCodec;

                    xma->mSrcDataOffset = 0;    /* Raw data will start at 0. */
                    xma->mWaveFormatMemory = 0;    /* This will be set up upon play. */
                    
                    result = xma->XMAInit(1);           
                    if (result != FMOD_OK)
                    {
                        return result;
                    }
                }       
            }
            #endif
        }  
        #endif    

        #ifdef FMOD_SUPPORT_IMAADPCM
        /*
            Create a pool of ADPCM codecs if using realtime software mixed adpcm playback.
        */
        else if (mADPCM)
        {      
            if (mChannels > 2)                           
            {
                return FMOD_ERR_TOOMANYCHANNELS;    /* Sorry we're only allocating memory for a pool of maximum stereo voices. */
            }

            mADPCM->mReadBufferLength     = mReadBufferLength;
            mADPCM->mReadBuffer           = 0;
            mADPCM->mSamplesPerADPCMBlock = 64; 

            getWaveFormatInternal(0, &mADPCM->waveformat[0]);

            #ifdef FMOD_SUPPORT_DSPCODEC            
            if (!mSystem->mDSPCodecPool_ADPCM.mNumDSPCodecs)
            {
                int count;

                result = mSystem->mDSPCodecPool_ADPCM.init(FMOD_DSP_CATEGORY_DSPCODECADPCM, 64, mSystem->mAdvancedSettings.maxADPCMcodecs ? mSystem->mAdvancedSettings.maxADPCMcodecs : FMOD_ADVANCEDSETTINGS_MAXADPCMCODECS);
                if (result != FMOD_OK)
                {
                    return result;
                }
   
                for (count = 0; count < mSystem->mDSPCodecPool_ADPCM.mNumDSPCodecs; count++)
                {
                    DSPCodec *dspcodec   = SAFE_CAST(DSPCodec, mSystem->mDSPCodecPool_ADPCM.mPool[count]);
                    CodecWav *wav        = (CodecWav *)dspcodec->mCodec;

                    wav->mSrcDataOffset  = 0;   /* Raw data will start at 0. */
                    wav->mSrcFormat      = &wav->mSrcFormatMemory;
                    wav->mSrcFormat->Format.wFormatTag = WAVE_FORMAT_IMA_ADPCM;
                }       
            }
            #endif
        }  
        #endif
        #ifdef FMOD_SUPPORT_MPEG
        /*
            Create a pool of MPEG codecs if using realtime software mixed MPEG playback.
        */
        else if (mMPEG)
        {      
            if (mChannels > 2)                           
            {
                return FMOD_ERR_TOOMANYCHANNELS;    /* Sorry we're only allocating memory for a pool of maximum stereo voices. */
            }

            mMPEG->mReadBufferLength     = mReadBufferLength;
            mMPEG->mReadBuffer           = mReadBuffer;

            getWaveFormatInternal(0, &mMPEG->waveformat[0]);
           
            #ifdef FMOD_SUPPORT_DSPCODEC
            if (!mSystem->mDSPCodecPool_MPEG.mNumDSPCodecs)
            {
                int count;

                result = mSystem->mDSPCodecPool_MPEG.init(FMOD_DSP_CATEGORY_DSPCODECMPEG, 1152, mSystem->mAdvancedSettings.maxMPEGcodecs ? mSystem->mAdvancedSettings.maxMPEGcodecs : FMOD_ADVANCEDSETTINGS_MAXMPEGCODECS );
                if (result != FMOD_OK)
                {
                    return result;
                }
    
                for (count = 0; count < mSystem->mDSPCodecPool_MPEG.mNumDSPCodecs; count++)
                {
                    DSPCodec *dspcodec   = SAFE_CAST(DSPCodec, mSystem->mDSPCodecPool_MPEG.mPool[count]);
                    CodecMPEG *mpeg       = (CodecMPEG *)dspcodec->mCodec;

                    mpeg->mSrcDataOffset    = 0;    /* Raw data will start at 0. */
                    mpeg->mWaveFormatMemory = 0;    /* This will be set up upon play. */                       
                    mpeg->resetFrame();            
                }       
            }
            #endif
        }  
        #endif
        #ifdef FMOD_SUPPORT_CELT
        else if (mCELT)
        {
            #ifdef FMOD_SUPPORT_DSPCODEC
            if (!mSystem->mDSPCodecPool_CELT.mNumDSPCodecs)
            {
                int count;

                result = mSystem->mDSPCodecPool_CELT.init(FMOD_DSP_CATEGORY_DSPCODECCELT, FMOD_CELT_FRAMESIZESAMPLES, mSystem->mAdvancedSettings.maxCELTcodecs ? mSystem->mAdvancedSettings.maxCELTcodecs : FMOD_ADVANCEDSETTINGS_MAXCELTCODECS);
                if (result != FMOD_OK)
                {
                    return result;
                }
                
                for (count = 0; count < mSystem->mDSPCodecPool_CELT.mNumDSPCodecs; count++)
                {
                    DSPCodec  *dspcodec = SAFE_CAST(DSPCodec, mSystem->mDSPCodecPool_CELT.mPool[count]);
                    CodecCELT *celt     = (CodecCELT *)dspcodec->mCodec;

                    celt->mSrcDataOffset = 0;       /* Raw data will start at 0. */
                    celt->mWaveFormatMemory = 0;    /* This will be set up upon play. */
                }
            }
            #endif
        }
        #endif
        #ifdef FMOD_SUPPORT_FSB_VORBIS
        else if (mVorbis)
        {
            if (mChannels > 2)                           
            {
                return FMOD_ERR_TOOMANYCHANNELS;    /* Sorry we're only allocating memory for a pool of maximum stereo voices. */
            }

            #ifdef FMOD_SUPPORT_DSPCODEC
            if (!mSystem->mDSPCodecPool_Vorbis.mNumDSPCodecs)
            {
                int count;

                result = mSystem->mDSPCodecPool_Vorbis.init(FMOD_DSP_CATEGORY_DSPCODECVORBIS, FMOD_VORBIS_RESAMPLER_SIZE, mSystem->mAdvancedSettings.maxVORBIScodecs ? mSystem->mAdvancedSettings.maxVORBIScodecs : FMOD_ADVANCEDSETTINGS_MAXCELTCODECS);
                if (result != FMOD_OK)
                {
                    return result;
                }
                
                for (count = 0; count < mSystem->mDSPCodecPool_Vorbis.mNumDSPCodecs; count++)
                {
                    DSPCodec  *dspcodec = SAFE_CAST(DSPCodec, mSystem->mDSPCodecPool_Vorbis.mPool[count]);
                    CodecVorbis *vorbis   = (CodecVorbis *)dspcodec->mCodec;

                    vorbis->mSrcDataOffset = 0;       /* Raw data will start at 0. */
                    vorbis->mWaveFormatMemory = 0;    /* This will be set up upon play. */
                }
            }
            #endif
        }
        #endif        
        #if defined(FMOD_SUPPORT_ACPAT9)
        else if (mHeader.dataFormat == FMOD_SOUND_FORMAT_AT9)
        {                
            if (mChannels > 2)                           
            {
                return FMOD_ERR_TOOMANYCHANNELS;    /* Sorry we're only allocating memory for a pool of maximum stereo voices. */
            }
            #ifdef FMOD_SUPPORT_DSPCODEC
            if (!mSystem->mDSPCodecPool_AT9.mNumDSPCodecs)
            {
                result = mSystem->mDSPCodecPool_AT9.init(FMOD_DSP_CATEGORY_DSPCODECAT9, DSPCodecAT9::RESAMPLE_BUFFER_SIZE_SAMPLES, mSystem->mAdvancedSettings.maxAT9Codecs ? mSystem->mAdvancedSettings.maxAT9Codecs : FMOD_ADVANCEDSETTINGS_MAXAT9CODECS);
                CHECK_RESULT(result);
            }
            #endif
		}
		#endif
        #if defined(FMOD_SUPPORT_ACPXMA) && defined(FMOD_SUPPORT_DSPCODEC)
        else if (mHeader.dataFormat == FMOD_SOUND_FORMAT_XMA)
        {
            if (!mSystem->mDSPCodecPool_XMA.mNumDSPCodecs)
            {
                result = mSystem->mDSPCodecPool_XMA.init(FMOD_DSP_CATEGORY_DSPCODECACPXMA, 0, mSystem->mAdvancedSettings.maxXMAcodecs ? mSystem->mAdvancedSettings.maxXMAcodecs : FMOD_ADVANCEDSETTINGS_MAXXMACODECS);
                CHECK_RESULT(result);
            }
        }
        #endif
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::openInternal", "done.\n"));

    return result;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::closeInternal()
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::closeInternal", "\n"));
        
    #ifdef FMOD_SUPPORT_FSB_VORBIS
    if (mHeader.dataFormat == FMOD_SOUND_FORMAT_VORBIS)
    {
        for (int subsound = 0; subsound < numsubsounds; subsound++)
        {
            FMOD_RESULT result;
            unsigned int hash = 0;
            if (mHeader.dataFormatVersion == 0)
            {
                FSB_VORBIS_CODEC_SETUP *setupData = NULL;
			    result = getContextInternal(subsound, (void **)&setupData);
			    CHECK_RESULT(result);
                hash = setupData->hash;
                if (setupData->dataLength == 0)
                {
                    continue;
                }
            }
            else
            {
                FSB_VORBIS_CODEC_SETUP2 *setupData = NULL;
			    result = getContextInternal(subsound, (void **)&setupData);
			    CHECK_RESULT(result);
                hash = setupData->hash;
            }
            
            #ifdef PLATFORM_ENDIAN_BIG
            hash = FMOD_SWAPENDIAN_DWORD(hash);
            #endif        

            result = CodecVorbis::releaseCodecSetup(hash);
            CHECK_RESULT(result);         
        }
    }
    #endif

    #ifdef FMOD_FSB5_USEHEADERCACHE
    if (mCacheEntry)
    {
        if (mCacheEntry->mShdr)
        {
            mShdr = 0;
        }
    
        FMOD_OS_CriticalSection_Enter(FMOD::gGlobal->gAsyncCrit);

        if (!mCacheEntry->mShareCount)
        {
            if (mCacheEntry->mShdrData)
            {
                FMOD_Memory_Free(mCacheEntry->mShdrData);
            }
            if (mCacheEntry->mShdr)
            {
                FMOD_Memory_Free(mCacheEntry->mShdr);
            }

            mCacheEntry->removeNode();

            FMOD_Memory_Free(mCacheEntry);
            mCacheEntry = 0;
        }
        else
        {
            mCacheEntry->mShareCount--;
        }

        FMOD_OS_CriticalSection_Leave(FMOD::gGlobal->gAsyncCrit);
    }
    #endif

    if (mShdr)
    {
        FMOD_Memory_Free(mShdr);
        mShdr = 0;
    }
    if (mShdrBlock)
    {
        FMOD_Memory_Free(mShdrBlock);
        mShdrBlock = 0;
    }
    if (mInclusionList)
    {
        FMOD_Memory_Free(mInclusionList);
        mInclusionList = 0;
    }
    if (mSyncPointData)
    {
        FMOD_Memory_Free(mSyncPointData);
        mSyncPointData = 0;
    }
    if (mPCMBufferMemory)
    {
        FMOD_Memory_Free(mPCMBufferMemory);
        mPCMBuffer = mPCMBufferMemory = 0;
    }
    mPCMBufferLengthBytes = 0;

    if (mReadBuffer)
    {
        FMOD_Memory_Free(mReadBuffer);
        mReadBuffer = 0;
    }
    mReadBufferLength = 0;

#ifdef FMOD_SUPPORT_XMA
    if (mXMA)
    {
        mXMA->mReadBuffer = 0;
        mXMA->mFile = 0;
        mXMA->mSeekTable = 0;   /* This is part of FSB memory, not the XMA codec. */
        mXMA->release();
    }
#endif

#ifdef FMOD_SUPPORT_IMAADPCM
    if (mADPCM)
    {
        mADPCM->mReadBuffer = 0;
        mADPCM->mFile = 0;
        mADPCM->release();
    }
#endif

#ifdef FMOD_SUPPORT_MPEG
    if (mMPEG)
    {
        mMPEG->mReadBuffer = 0;
        mMPEG->mFile = 0;
        mMPEG->release();
    }
#endif

#ifdef FMOD_SUPPORT_VAG
    if (mVAG)
    {
        mVAG->mReadBuffer = 0;
        mVAG->mFile = 0;
        mVAG->release();
    }
#endif

#ifdef FMOD_SUPPORT_CELT
    if (mCELT)
    {
        mCELT->mReadBuffer = 0;
        mCELT->mFile = 0;
        mCELT->release();
    }
#endif

#if defined(FMOD_SUPPORT_AT9) || defined(FMOD_SUPPORT_ACPAT9)
    if (mAT9)
    {
        mAT9->mFile = NULL;
        mAT9->release();
    }
#endif

#if defined(FMOD_SUPPORT_ACPXMA)
    if (mXMA)
    {
        mXMA->mFile = NULL;
        mXMA->release();
    }
#endif

#ifdef FMOD_SUPPORT_XWMA
    if (mXWMA)
    {
        mXWMA->mFile = NULL;
        mXWMA->release();
    }
#endif

#ifdef FMOD_SUPPORT_FSB_VORBIS
    if (mVorbis)
    {
        mVorbis->mFile = NULL;
        mVorbis->release();
    }
#endif

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::closeInternal", "done\n"));

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::readInternal(void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    FMOD_RESULT result = FMOD_OK;
    unsigned int bytesreadinternal;
    FMOD_CODEC_WAVEFORMAT waveformat;

    getWaveFormatInternal(mCurrentIndex, &waveformat);

    if (0)
    {
    }
#if defined(FMOD_SUPPORT_XMA) || defined(FMOD_SUPPORT_ACPXMA)
    else if (mXMA)  /* This means it is a codec wanting to be decompressed to PCM */
    {
        result = mXMA->read(buffer, sizebytes * waveformat.channels / mChannels, &bytesreadinternal);
        if (result != FMOD_OK && result != FMOD_ERR_FILE_EOF)
        {
            return result;
        }
    }
#endif
#ifdef FMOD_SUPPORT_MPEG
    else if (mMPEG)  /* This means it is a codec wanting to be decompressed to PCM */
    {
        result = mMPEG->read(buffer, sizebytes * waveformat.channels / mChannels, &bytesreadinternal);
        if (result != FMOD_OK && result != FMOD_ERR_FILE_EOF)
        {
            return result;
        }
    }
#endif
#ifdef FMOD_SUPPORT_IMAADPCM
    else if (mHeader.dataFormat == FMOD_SOUND_FORMAT_IMAADPCM && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
    {
        unsigned char readbuff[36 * 16];
        int readbufflength = 36 * waveformat.channels;
        int blockalign = 36 * waveformat.channels;

        result = mFile->read(readbuff, 1, blockalign, 0);
        if (result != FMOD_OK)
        {
            return result;
        }

        if (waveformat.channels == 1)
        {
            result = IMAAdpcm_DecodeM16(readbuff, (signed short *)mPCMBuffer, 1, blockalign, 64, 1);
        }
        else if (waveformat.channels == 2)
        {
            result = IMAAdpcm_DecodeS16(readbuff, (signed short *)mPCMBuffer, 1, blockalign, 64);
        }
        else
        {
            int count = 0;
    
            blockalign /= waveformat.channels;

            for (count = 0; count < waveformat.channels; count++)
            {                   
                signed short tempin[4096];
                int count2;

                for (count2 = 0; count2 < (int)readbufflength / waveformat.channels; count2++)
                {
                    tempin[count2] = ((signed short *)readbuff)[(count2 * waveformat.channels) + count];
                }

                result = IMAAdpcm_DecodeM16((unsigned char *)tempin, (signed short *)mPCMBuffer + count, 1, blockalign, 64, waveformat.channels);
            }
        }

        bytesreadinternal = 64 * sizeof(signed short) * waveformat.channels;
    }
#endif
#ifdef FMOD_SUPPORT_VAG
    else if (mVAG)  /* This means it is a codec wanting to be decompressed to PCM */
    {
        result = mVAG->read(buffer, sizebytes * waveformat.channels / mChannels, &bytesreadinternal);
        if (result != FMOD_OK && result != FMOD_ERR_FILE_EOF)
        {
            return result;
        }
    }
#endif
#ifdef FMOD_SUPPORT_CELT
    else if (mCELT)
    {
        result = mCELT->read(buffer, sizebytes * waveformat.channels / mChannels, &bytesreadinternal);
    }
#endif
#ifdef FMOD_SUPPORT_FSB_VORBIS
    else if (mVorbis)
    {
        result = mVorbis->read(buffer, sizebytes * waveformat.channels / mChannels, &bytesreadinternal);
    }
#endif
#if defined(FMOD_SUPPORT_AT9) || defined(FMOD_SUPPORT_ACPAT9)
    else if (mAT9)
    {
        result = mAT9->read(buffer, sizebytes * waveformat.channels / mChannels, &bytesreadinternal);
        if (result != FMOD_OK && result != FMOD_ERR_FILE_EOF)
        {
            return result;
        }
    }
#endif
#ifdef FMOD_SUPPORT_XWMA
    else if (mXWMA)
    {
        result = mXWMA->read(buffer, sizebytes * waveformat.channels / mChannels, &bytesreadinternal);
        if (result != FMOD_OK && result != FMOD_ERR_FILE_EOF)
        {
            return result;
        }
    }
#endif
    else
    {
        result = mFile->read(buffer, 1, sizebytes / mChannels * waveformat.channels, &bytesreadinternal);
	    if (result != FMOD_OK && result != FMOD_ERR_FILE_EOF)
        {
            return result;
        }

        /*
            Convert data from unsigned to signed that fmod requires.
        */
        if (waveformat.format == FMOD_SOUND_FORMAT_PCM8)
        {
            unsigned int len;
            unsigned char *src = (unsigned char *)buffer;

            len = bytesreadinternal >> 3;
            while (len)
            {
                src[0] ^= 128;
                src[1] ^= 128;
                src[2] ^= 128;
                src[3] ^= 128;
                src[4] ^= 128;
                src[5] ^= 128;
                src[6] ^= 128;
                src[7] ^= 128;
                src+=8;
                len--;
            }
            len = bytesreadinternal & 7;
            while (len)
            {
                src[0] ^= 128;
                src++;
                len--;
            }
        }

        if (!(mHeader.mode & FSB_BIGENDIANPCM))
        {
            #ifdef PLATFORM_ENDIAN_BIG
            if (waveformat.format == FMOD_SOUND_FORMAT_PCM16)
            {
                unsigned int count;
                signed short *wptr = (signed short *)buffer;
            
                for (count=0; count < bytesreadinternal >> 1; count++)
                {
                    wptr[count] = FMOD_SWAPENDIAN_WORD(wptr[count]);
                }
        
            }
            else if (waveformat.format == FMOD_SOUND_FORMAT_PCMFLOAT)
            {
                unsigned int count;
                unsigned int *wptr = (unsigned int *)buffer;
            
                for (count=0; count < bytesreadinternal >> 1; count++)
                {
                    wptr[count] = FMOD_SWAPENDIAN_DWORD(wptr[count]);
                }
            }
            #endif
        }
        else
        {
            #ifdef PLATFORM_ENDIAN_LITTLE
            if (waveformat.format == FMOD_SOUND_FORMAT_PCM16)
            {
                unsigned int count;
                signed short *wptr = (signed short *)buffer;
            
                for (count=0; count < bytesreadinternal >> 1; count++)
                {
                    wptr[count] = FMOD_SWAPENDIAN_WORD(wptr[count]);
                }
        
            }
            else if (waveformat.format == FMOD_SOUND_FORMAT_PCMFLOAT)
            {
                unsigned int count;
                unsigned int *wptr = (unsigned int *)buffer;
            
                for (count=0; count < bytesreadinternal >> 1; count++)
                {
                    wptr[count] = FMOD_SWAPENDIAN_DWORD(wptr[count]);
                }
            }
            #endif
        }
    }

    /*
        Upscale to the stream channel format if the incoming data is lower. (just duplicate channel data)
    */
    if (waveformat.channels < mChannels)
    {
        int count, block;
        int blocksize, numblocks;
        char *srcptr, *destptr;
       
        /* 
            Stereo XADPCM is a special case where it is interleaved every 4 bytes. 
        */
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_IMAADPCM && waveformat.format == FMOD_SOUND_FORMAT_IMAADPCM && mChannels == 2)
        {
            blocksize = 4;
        }
        /*
            GCADPCM is interleaved like PCM16
        */
        else if (waveformat.format == FMOD_SOUND_FORMAT_GCADPCM)
        {
            blocksize = 2;
        }
        /*
            VAG is being decoded to software, so we want to deinterleave it from a block of 28 16bit words into the pcm16 dest.
        */
        else if (mHeader.dataFormat == FMOD_SOUND_FORMAT_VAG && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
        {
            blocksize = 2;
        }
        /*
            VAG or HE-VAG decoded in hardware, interleaved every 16 bytes
        */
        else if (waveformat.format == FMOD_SOUND_FORMAT_VAG || waveformat.format == FMOD_SOUND_FORMAT_HEVAG)
        {
            blocksize = 16;
        }
        else
        {
            blocksize = waveformat.blockalign / waveformat.channels;
        }
        
        srcptr  = (char *)buffer + (bytesreadinternal                                  ) - (blocksize * waveformat.channels);
        destptr = (char *)buffer + (bytesreadinternal / waveformat.channels * mChannels) - (blocksize * mChannels);
        numblocks = bytesreadinternal / (blocksize * waveformat.channels);

        /*
            8bit data
        */
        if (blocksize == 1)
        {
            if (waveformat.channels == 1)
            {
                for (block = 0; block < numblocks; block++)
                {
                    for (count = mChannels - 1; count >= 0; count--)
                    {
                        destptr[count] = srcptr[0];
                    }

                    srcptr  --;
                    destptr -= mChannels;
                }
            }
            else
            {
                for (block = 0; block < numblocks; block++)
                {
                    int srcchannel = waveformat.channels - 1;

                    for (count = mChannels - 1; count >= 0; count--)
                    {
                        if (count > srcchannel)
                        {
                            destptr[count] = 0;
                        }
                        else
                        {
                            destptr[count] = srcptr[srcchannel];
                            srcchannel--;
                        }              
                    }

                    srcptr  -= waveformat.channels;
                    destptr -= mChannels;
                }
            }
        }
        /*
            16bit data
        */
        else if (blocksize == 2)
        {
            signed short *srcptrw  = (signed short *)srcptr;
            signed short *destptrw = (signed short *)destptr;

            if (waveformat.channels == 1)
            {
                for (block = 0; block < numblocks; block++)
                {
                    for (count = mChannels - 1; count >= 0; count--)
                    {
                        destptrw[count] = srcptrw[0];               
                    }

                    srcptrw  --;
                    destptrw -= mChannels;
                }
            }
            else
            {
                for (block = 0; block < numblocks; block++)
                {
                    int srcchannel = waveformat.channels - 1;

                    for (count = mChannels - 1; count >= 0; count--)
                    {
                        if (count > srcchannel)
                        {
                            destptrw[count] = 0;
                        }
                        else
                        {
                            destptrw[count] = srcptrw[srcchannel];
                            srcchannel--;
                        }
                    }

                    srcptrw  -= waveformat.channels;
                    destptrw -= mChannels;
                }
            }
        }
        /*
            32bit data
        */
        else if (blocksize == 4)
        {
            int *srcptrd  = (int *)srcptr;
            int *destptrd = (int *)destptr;

            if (waveformat.channels == 1)
            {
                for (block = 0; block < numblocks; block++)
                {
                    for (count = mChannels - 1; count >= 0; count--)
                    {
                        destptrd[count] = srcptrd[0];               
                    }

                    srcptrd  --;
                    destptrd -= mChannels;
                }
            }
            else
            {
                for (block = 0; block < numblocks; block++)
                {
                    int srcchannel = waveformat.channels - 1;

                    for (count = mChannels - 1; count >= 0; count--)
                    {
                        if (count > srcchannel)
                        {
                            destptrd[count] = 0;
                        }
                        else
                        {
                            destptrd[count] = srcptrd[srcchannel];
                            srcchannel--;
                        }               
                    }

                    srcptrd  -= waveformat.channels;
                    destptrd -= mChannels;
                }
            }
        }
        /*
            Other types of sample data (native compressed data?)
        */
        else
        {
            if (waveformat.channels == 1)
            {
                for (block = 0; block < numblocks; block++)
                {
                    for (count = mChannels - 1; count >= 0; count--)
                    {
                        FMOD_memcpy(destptr + (count * blocksize), srcptr, blocksize);               
                    }

                    srcptr  -= blocksize;
                    destptr -= (blocksize * mChannels);
                }
            }
            else
            {
                for (block = 0; block < numblocks; block++)
                {
                    int srcchannel = waveformat.channels - 1;

                    for (count = mChannels - 1; count >= 0; count--)
                    {
                        if (count > srcchannel)
                        {
                            FMOD_memset(destptr + (count * blocksize), 0, blocksize);
                        }
                        else
                        {
                            FMOD_memcpy(destptr + (count * blocksize), srcptr + (srcchannel * blocksize), blocksize);
                            srcchannel--;
                        }                
                    }

                    srcptr  -= (blocksize * waveformat.channels);
                    destptr -= (blocksize * mChannels);
                }
            }
        }

        *bytesread = bytesreadinternal * mChannels / waveformat.channels;
    }
    else
    {
        *bytesread = bytesreadinternal;
    }

    return result;	
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    FMOD_RESULT result = FMOD_OK;

    if (subsound < 0 || (numsubsounds && subsound >= numsubsounds))
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::setPositionInternal", "ERROR - Invalid subsound.  subsound %d position %d postype %d\n", subsound, position, postype));
        return FMOD_ERR_INVALID_POSITION;
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::setPositionInternal", "subsound %d position %d postype %d\n", subsound, position, postype));

    if (mFile->mFlags & FMOD_FILE_SEEKABLE)
    {
        unsigned int pos = 0;
        FMOD_CODEC_WAVEFORMAT waveformat;
        FSB_SUBSOUND_HEADER tempheader;
        unsigned int dataoffset;

        if (subsound != mCurrentIndex)
        {
            mCurrentIndex = subsound;
        }

        subsoundHeaderCopy(&tempheader, mShdr[mCurrentIndex]); /* Copy onto the stack instead of point for alignment reasons, 3DS cannot load a 64bit int from a non 8 byte aligned address. */
        dataoffset = (unsigned int)((tempheader >> FSB_SUBSOUND_OFFSET_SHIFT   ) & FSB_SUBSOUND_OFFSET_MASK) * 32 + mSrcDataOffset; 

        getWaveFormatInternal(mCurrentIndex, &waveformat);

        if (postype == FMOD_TIMEUNIT_RAWBYTES)
        {
            pos = dataoffset + position;

            result = mFile->seek(pos, SEEK_SET);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
        else
#ifdef FMOD_SUPPORT_XMA
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_XMA && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
        {
            mXMA->mSrcDataOffset = dataoffset;
            if (mXMA->mXMASeekable)
            {
                int *seektable;
                getContextInternal(mCurrentIndex, (void **)&seektable);
                mXMA->mSeekTable = seektable;
            }

            mXMA->mFile          = mFile;
            mXMA->mNumStreams    = (waveformat.channels + 1) / 2;

            FMOD_memcpy(mXMA->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));

            result = mXMA->setPositionInternal(subsound, position, postype);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
        else
#endif
#ifdef FMOD_SUPPORT_ACPXMA
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_XMA && waveformat.format == FMOD_SOUND_FORMAT_PCMFLOAT)
        {
            FMOD_memcpy(mXMA->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));
            mXMA->mSrcDataOffset = dataoffset;

            int *seekTable = NULL;
            result = getContextInternal(mCurrentIndex, (void **)&seekTable);
            CHECK_RESULT(result);

            result = mXMA->resetDecoder(seekTable);
            CHECK_RESULT(result);

            result = mXMA->setPosition(subsound, position, postype);
            CHECK_RESULT(result);
        }
        else
#endif
#ifdef FMOD_SUPPORT_MPEG
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_MPEG && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
        {
            mMPEG->mSrcDataOffset       = dataoffset;
            mMPEG->mFile                = mFile;
            mMPEG->mPCMFrameLengthBytes = 1152 * sizeof(signed short) * waveformat.channels;

            FMOD_memcpy(mMPEG->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));

            result = mMPEG->setPositionInternal(subsound, position, postype);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
        else
#endif
#ifdef FMOD_SUPPORT_IMAADPCM
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_IMAADPCM && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
        {
            unsigned int pcm = position;
            unsigned int pcmaligned = pcm;
            unsigned int excessbytes = 0;

            pcmaligned /= 64;
            pcmaligned *= 64;

            SoundI::getBytesFromSamples(pcmaligned, &pos, waveformat.channels, FMOD_SOUND_FORMAT_IMAADPCM);
           
            pos += dataoffset;

            result = mFile->seek(pos, SEEK_SET);
            if (result != FMOD_OK)
            {
                return result;
            }

            SoundI::getBytesFromSamples(pcm - pcmaligned, &excessbytes, waveformat.channels, waveformat.format);

            while (excessbytes)
            {
                static char buff[1000];
                unsigned int read = 0, toread = 1000;

                if (toread > excessbytes)
                {
                    toread = excessbytes;
                }

                result = Codec::read(buff, toread, &read);
                if (result != FMOD_OK)
                {
                    break;
                }

                excessbytes -= read;
            }
        }
        else
#endif
#ifdef FMOD_SUPPORT_VAG
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_VAG && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
        {
            mVAG->mSrcDataOffset = dataoffset;
            mVAG->mFile          = mFile;

            FMOD_memcpy(mVAG->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));

            result = mVAG->setPositionInternal(subsound, position, postype);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
        else
#endif
#ifdef FMOD_SUPPORT_CELT
#ifdef FMOD_CELT_USEINT16
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_CELT && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
#else        
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_CELT && waveformat.format == FMOD_SOUND_FORMAT_PCMFLOAT)
#endif
        {
            int count, numstreams;

            mCELT->mSrcDataOffset = dataoffset;
            mCELT->mFile          = mFile;

            FMOD_memcpy(mCELT->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));
            
            numstreams = (waveformat.channels + 1)/ 2;
            
            for (count = 0; count < numstreams; count++)
            {
                celt_decoder_init_custom(mCELT->mDecoder[count], mCELT->mMode, mChannels <= 2 ? waveformat.channels : 2, 0);
            }

            result = mCELT->setPositionInternal(subsound, position, postype);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
        else
#endif
#ifdef FMOD_SUPPORT_AT9
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_AT9 && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
        {
            FMOD_memcpy(mAT9->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));
            mAT9->mSrcDataOffset = dataoffset;

            
            unsigned char *at9ConfigData = NULL;
            if (mHeader.dataFormatVersion == 0)
            {
			    result = getContextInternal(mCurrentIndex, (void **)&at9ConfigData);
			    CHECK_RESULT(result);
            }
            else
            {
                FSB_AT9_CODEC_SETUP *setupData = NULL;
			    result = getContextInternal(mCurrentIndex, (void **)&setupData);
			    CHECK_RESULT(result);
                at9ConfigData = setupData->configData;
            }
            
            result = mAT9->resetDecoder(waveformat.channels, at9ConfigData);
            CHECK_RESULT(result);

            result = mAT9->setPosition(subsound, position, postype);
            CHECK_RESULT(result);
        }
        else
#endif
#ifdef FMOD_SUPPORT_ACPAT9
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_AT9 && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
        {
            FMOD_memcpy(mAT9->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));
            mAT9->mSrcDataOffset = dataoffset;

            FSB_AT9_CODEC_SETUP* codecSetup = NULL;
            result = getContextInternal(mCurrentIndex, (void **)&codecSetup);
            CHECK_RESULT(result);

            result = mAT9->resetDecoder(codecSetup->superFrameSize, codecSetup->configData);
            CHECK_RESULT(result);

            result = mAT9->setPosition(subsound, position, postype);
            CHECK_RESULT(result);
        }
        else
#endif
#ifdef FMOD_SUPPORT_XWMA
        if (mHeader.dataFormat == FMOD_SOUND_FORMAT_XWMA && waveformat.format == FMOD_SOUND_FORMAT_PCM16)
        {
            FMOD_memcpy(mXWMA->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));
            mXWMA->mSrcDataOffset = dataoffset;

            FSB_XWMA_FORMAT *formatData = NULL;
            result = getContextInternal(mCurrentIndex, (void **)&formatData);
            CHECK_RESULT(result);

            WAVEFORMATEX format;
            format.cbSize = sizeof(format);
            format.nAvgBytesPerSec = formatData->avgBytesPerSecond;
            format.nBlockAlign = formatData->blockAlign;
            format.nChannels = waveformat.channels;
            format.nSamplesPerSec = waveformat.frequency;
            format.wBitsPerSample = 16;
            format.wFormatTag = formatData->formatTag;

            result = mXWMA->resetDecoder(&format, formatData->decodedBytesTable, formatData->decodedBytesTableLength);
            CHECK_RESULT(result);

            result = mXWMA->setPosition(subsound, position, postype);
            CHECK_RESULT(result);
        }
        else
#endif			
#ifdef FMOD_SUPPORT_FSB_VORBIS
		if (mHeader.dataFormat == FMOD_SOUND_FORMAT_VORBIS)
		{			
            FMOD_memcpy(mVorbis->mWaveFormatMemory, &waveformat, sizeof(FMOD_CODEC_WAVEFORMAT));
            mVorbis->mSrcDataOffset = dataoffset;

            unsigned int hash = 0;
            FMOD_VORBIS_SEEKENTRY* seektable = 0;
            if (mHeader.dataFormatVersion == 0)
            {
                FSB_VORBIS_CODEC_SETUP *setupData = NULL;
			    result = getContextInternal(mCurrentIndex, (void **)&setupData);
			    CHECK_RESULT(result);
                hash = setupData->hash;
                seektable = (FMOD_VORBIS_SEEKENTRY*)(setupData + 1);
            }
            else
            {
                FSB_VORBIS_CODEC_SETUP2 *setupData = NULL;
			    result = getContextInternal(mCurrentIndex, (void **)&setupData);
			    CHECK_RESULT(result);
                hash = setupData->hash;
                seektable = (FMOD_VORBIS_SEEKENTRY*)(setupData + 1);
            }
            
            #ifdef PLATFORM_ENDIAN_BIG
            hash = FMOD_SWAPENDIAN_DWORD(hash);
            #endif                
            
            result = mVorbis->resetDecoder(waveformat.channels, waveformat.frequency, hash, seektable);
			
            result = mVorbis->setPositionInternal(subsound, position, postype);
			CHECK_RESULT(result);            
            
		}
		else
#endif
        {
            result = SoundI::getBytesFromSamples(position, &pos, waveformat.channels, waveformat.format);
            if (result != FMOD_OK)
            {
                return result;
            }

            pos += dataoffset;

            result = mFile->seek(pos, SEEK_SET);
            if (result != FMOD_OK)
            {
                return result;
            }
        }
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecFSB5::setPositionInternal", "done\n"));

    return result;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::getPositionInternal(unsigned int *position, FMOD_TIMEUNIT postype)
{
    FMOD_RESULT result;
    unsigned int pos;
    FMOD_CODEC_WAVEFORMAT waveformat;
    FSB_SUBSOUND_HEADER tempheader;
    unsigned int dataoffset;

    getWaveFormatInternal(mCurrentIndex, &waveformat);

    result = mFile->tell(&pos);
    if (result != FMOD_OK)
    {
        return result;
    }

    subsoundHeaderCopy(&tempheader, mShdr[mCurrentIndex]); /* Copy onto the stack instead of point for alignment reasons, 3DS cannot load a 64bit int from a non 8 byte aligned address. */
    dataoffset = (unsigned int)((tempheader >> FSB_SUBSOUND_OFFSET_SHIFT   ) & FSB_SUBSOUND_OFFSET_MASK) * 32 + mSrcDataOffset; 

    pos -= dataoffset;

    if (postype == FMOD_TIMEUNIT_PCM && waveformat.format == FMOD_SOUND_FORMAT_GCADPCM)
    {
        SoundI::getSamplesFromBytes(pos, position, waveformat.channels, waveformat.format);
    }
    else
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::getNumSyncPoints(int subsound, int *numsyncpoints)
{
    char *syncpointdata = mSyncPointData[subsound];

    *numsyncpoints = 0;
    if (!syncpointdata)
    {
        return FMOD_OK;
    }

    /*
        Scan to syncpoint metadata.
    */
    FSB_SUBSOUND_HEADER *s = mShdr[subsound];
    int offset = sizeof(FSB_SUBSOUND_HEADER);
    while (true)
    {
        FSB_METADATA_HEADER chunkheader = *(FSB_METADATA_HEADER *)((char *)s + offset);

        FSB_METADATA metadatatype   = (FSB_METADATA)((chunkheader >> FSB_METADATA_ID_SHIFT) & FSB_METADATA_ID_MASK);
        unsigned int metadatalength = (chunkheader >> FSB_METADATA_LENGTH_SHIFT) & FSB_METADATA_LENGTH_MASK;
        unsigned int nextchunk      = (chunkheader >> FSB_METADATA_METADATA_SHIFT) & FSB_METADATA_METADATA_MASK;

        if (metadatatype == FSB_METADATA_SYNCPOINTS)
        {
            *numsyncpoints = metadatalength / sizeof(SYNCDATA);
            break;
        }
        else if (metadatatype == FSB_METADATA_SYNCPOINTSNONAMES)
        {
            *numsyncpoints = metadatalength / sizeof(SYNCDATA_NONAME);
            break;
        }

        offset += (metadatalength + sizeof(FSB_METADATA_HEADER));

        if (!nextchunk)
        {
            break;
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::getSyncPointData(int subsound, int index, char **name, int *syncpointoffset)
{
    /*
        Scan to syncpoint metadata.
    */
    FSB_SUBSOUND_HEADER *s = mShdr[subsound];
    int offset = sizeof(FSB_SUBSOUND_HEADER);
    while (true)
    {
        FSB_METADATA_HEADER chunkheader = *(FSB_METADATA_HEADER *)((char *)s + offset);

        FSB_METADATA metadatatype   = (FSB_METADATA)((chunkheader >> FSB_METADATA_ID_SHIFT) & FSB_METADATA_ID_MASK);
        unsigned int metadatalength = (chunkheader >> FSB_METADATA_LENGTH_SHIFT) & FSB_METADATA_LENGTH_MASK;
        unsigned int nextchunk      = (chunkheader >> FSB_METADATA_METADATA_SHIFT) & FSB_METADATA_METADATA_MASK;

        char *metadata = (char *)s + offset + sizeof(FSB_METADATA_HEADER);

        if (metadatatype == FSB_METADATA_SYNCPOINTS)
        {
            SYNCDATA *syncdata = (SYNCDATA *)metadata;

		    *name = syncdata[index].name;
		    *syncpointoffset = syncdata[index].offset;

            #ifdef PLATFORM_ENDIAN_BIG
            *syncpointoffset = FMOD_SWAPENDIAN_DWORD(*syncpointoffset);
            #endif
        }
        else if (metadatatype == FSB_METADATA_SYNCPOINTSNONAMES)
        {
            SYNCDATA_NONAME *syncdata = (SYNCDATA_NONAME *)metadata;
       
            *name = 0;
            *syncpointoffset = syncdata[index].offset;

            #ifdef PLATFORM_ENDIAN_BIG
            *syncpointoffset = FMOD_SWAPENDIAN_DWORD(*syncpointoffset);
            #endif
        }

        offset += (metadatalength + sizeof(FSB_METADATA_HEADER));

        if (!nextchunk)
        {
            break;
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::soundcreateInternal(int subsound, FMOD_SOUND *sound)
{
    SoundI                *s = (SoundI *)sound;
    FMOD_CODEC_WAVEFORMAT  waveformat;

    getWaveFormatInternal(subsound, &waveformat);

    if (!(mMode & FMOD_CREATESTREAM))
    {
        mChannels = waveformat.channels;
    }

    if (mSyncPointData)
    {
        int count, numsyncpoints;

        if (getNumSyncPoints(subsound, &numsyncpoints) == FMOD_OK)
        {
            char *name;
            int offset;

			for (count = 0; count < numsyncpoints; count++)
			{
                getSyncPointData(subsound, count, &name, &offset);

				s->addSyncPointInternal(offset, FMOD_TIMEUNIT_PCM, name, 0, subsound, false);
			}

            s->syncPointFixIndicies();
        }
    }

    return FMOD_OK;
}

#endif //!PLATFORM_PS3_SPU


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
#ifdef PLATFORM_PS3_SPU
/*
    PS3 SPU uses getWaveFormat for stitching, so not all info is needed.
    Stripped down version to save stack space
*/
FMOD_RESULT CodecFSB5::getWaveFormatInternal(int index, FMOD_CODEC_WAVEFORMAT *waveformat_out, bool called_from_openinternal)
{
    char  FMOD_PPCALIGN16(shdr[sizeof(FSB_SUBSOUND_HEADER) + 32]);
    FSB_SUBSOUND_HEADER tempheader = cellDmaGetUint64((uint64_t)&mShdr[index], TAG1, TID, RID);

    int lengthpcm   = (int)((tempheader >> FSB_SUBSOUND_LENGTH_SHIFT   ) & FSB_SUBSOUND_LENGTH_MASK);
    int offset      = (int)((tempheader >> FSB_SUBSOUND_OFFSET_SHIFT   ) & FSB_SUBSOUND_OFFSET_MASK) * 32 + mSrcDataOffset; 
    int numchannels = (int)((tempheader >> FSB_SUBSOUND_CHANNELS_SHIFT ) & FSB_SUBSOUND_CHANNELS_MASK);
    int frequency   = (int)((tempheader >> FSB_SUBSOUND_FREQUENCY_SHIFT) & FSB_SUBSOUND_FREQUENCY_MASK);

    switch (numchannels)
    {
        case 0:
            waveformat_out->channels = 1;
            break;
        case 1:
            waveformat_out->channels = 2;
            break;
        case 2:
            waveformat_out->channels = 6;
            break;
        case 3:
            waveformat_out->channels = 8;
            break;
        default:
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::getWaveFormatInternal", "Invalid channel count. Possible corrupt fsb!\n"));
            return FMOD_ERR_INTERNAL;
    }

    switch (frequency)
    {
        case 0:
            waveformat_out->frequency = 4000;
            break;
        case 1:
            waveformat_out->frequency = 8000;
            break;
        case 2:
            waveformat_out->frequency = 11000;
            break;
        case 3:
            waveformat_out->frequency = 12000;
            break;
        case 4:
            waveformat_out->frequency = 16000;
            break;
        case 5:
            waveformat_out->frequency = 22050;
            break;
        case 6:
            waveformat_out->frequency = 24000;
            break;
        case 7:
            waveformat_out->frequency = 32000;
            break;
        case 8:
            waveformat_out->frequency = 44100;
            break;
        case 9:
            waveformat_out->frequency = 48000;
            break;
        case 10:
            waveformat_out->frequency = 96000;
            break;
        default:
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::getWaveFormatInternal", "Invalide frequency. Possible corrupt fsb!\n"));
            return FMOD_ERR_INTERNAL;
    }

    waveformat_out->lengthpcm = lengthpcm;

    switch (mHeader.dataFormat)
    {
        case FMOD_SOUND_FORMAT_IMAADPCM:
        {
            #ifdef FMOD_SUPPORT_IMAADPCM
            if (mDecodeADPCM)
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_IMAADPCM;
            }
            else
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
            }
            #else
            return FMOD_ERR_FORMAT;
            #endif

            break;
        }
        case FMOD_SOUND_FORMAT_MPEG:
        {               
            #ifdef FMOD_SUPPORT_STREAMING
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE && !(mUserMode & FMOD_CREATESTREAM))
            #else
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE)
            #endif
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_MPEG;
                waveformat_out->mode |= FMOD_CREATECOMPRESSEDSAMPLE;
            }
            else
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
            }

            break;
        }
        case FMOD_SOUND_FORMAT_CELT:
        {               
            #ifdef FMOD_SUPPORT_STREAMING
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE && !(mUserMode & FMOD_CREATESTREAM))
            #else
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE)
            #endif
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_CELT;
                waveformat_out->mode |= FMOD_CREATECOMPRESSEDSAMPLE;
            }
            else
            {
                #ifdef FMOD_CELT_USEINT16
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
                #else
                waveformat_out->format = FMOD_SOUND_FORMAT_PCMFLOAT;
                #endif
            }

            break;
        }
        default:
        {
            waveformat_out->format = mHeader.dataFormat;
            break;
        }
    }
    
    /*
        Block size override based on machine specific block sizes.
    */
    if (!waveformat_out->blockalign)
    {
        if (0) {}
#if defined(FMOD_SUPPORT_VAG) || defined(FMOD_SUPPORT_HEVAG)
        else if (waveformat_out->format == FMOD_SOUND_FORMAT_VAG || waveformat_out->format == FMOD_SOUND_FORMAT_HEVAG)
        {
            waveformat_out->blockalign = 0;
            while (waveformat_out->blockalign <= SOUND_READCHUNKSIZE)
            {
                waveformat_out->blockalign += 16 * waveformat_out->channels;   /* Make the block size bigger to do bigger dma chunks. */
            }
            waveformat_out->blockalign -= 16 * waveformat_out->channels;       /* Rewind one to get it under. */
        }
#endif
#ifdef FMOD_SUPPORT_GCADPCM
        else if (waveformat_out->format == FMOD_SOUND_FORMAT_GCADPCM)
        {
            waveformat_out->blockalign = 32 * waveformat_out->channels;
        }
#endif
#ifdef FMOD_SUPPORT_XMA
        else if (waveformat_out->format == FMOD_SOUND_FORMAT_XMA)
        {
            waveformat_out->blockalign = 2048;               
        }
#endif
#ifdef FMOD_SUPPORT_MPEG
        else if (waveformat_out->format == FMOD_SOUND_FORMAT_MPEG)
        {
            waveformat_out->blockalign = 1152 * sizeof(signed short) * waveformat_out->channels;
        }
#endif
        else
        {
            SoundI::getBytesFromSamples(1, (unsigned int *)&waveformat_out->blockalign, waveformat_out->channels, waveformat_out->format);               
        }
    }

    if (waveformat_out->loopstart >= waveformat_out->loopend)
    {
        waveformat_out->loopstart = 0;
        waveformat_out->loopend = waveformat_out->lengthpcm - 1;
    }

    return FMOD_OK;
}

#else

FMOD_RESULT CodecFSB5::getWaveFormatInternal(int index, FMOD_CODEC_WAVEFORMAT *waveformat_out, bool called_from_openinternal)
{
    FSB_SUBSOUND_HEADER *s = mShdr[index];
    FSB_SUBSOUND_HEADER tempheader;
    unsigned int metadataoffset = 0;

    subsoundHeaderCopy(&tempheader, s); /* Copy onto the stack instead of point for alignment reasons, 3DS cannot load a 64bit int from a non 8 byte aligned address. */

    int lengthpcm   = (int)((tempheader >> FSB_SUBSOUND_LENGTH_SHIFT   ) & FSB_SUBSOUND_LENGTH_MASK);
    int offset      = (int)((tempheader >> FSB_SUBSOUND_OFFSET_SHIFT   ) & FSB_SUBSOUND_OFFSET_MASK) * 32 + mSrcDataOffset; 
    int numchannels = (int)((tempheader >> FSB_SUBSOUND_CHANNELS_SHIFT ) & FSB_SUBSOUND_CHANNELS_MASK);
    int frequency   = (int)((tempheader >> FSB_SUBSOUND_FREQUENCY_SHIFT) & FSB_SUBSOUND_FREQUENCY_MASK);
    int hasmetadata = (int)((tempheader >> FSB_SUBSOUND_METADATA_SHIFT ) & FSB_SUBSOUND_METADATA_MASK);

    FMOD_memset(waveformat_out, 0, sizeof(FMOD_CODEC_WAVEFORMAT));

#if defined(PLATFORM_3DS) || defined(PLATFORM_NGP) || defined(PLATFORM_PSP) || defined(PLATFORM_WII) || defined(PLATFORM_WIIU)
    if (mHeader.dataFormat == FMOD_SOUND_FORMAT_GCADPCM || mHeader.dataFormat == FMOD_SOUND_FORMAT_VAG|| mHeader.dataFormat == FMOD_SOUND_FORMAT_HEVAG ||
        mHeader.dataFormat == FMOD_SOUND_FORMAT_PCM8 || mHeader.dataFormat == FMOD_SOUND_FORMAT_PCM16 || mHeader.dataFormat == FMOD_SOUND_FORMAT_AT9)
    {
        waveformat_out->mode = FMOD_HARDWARE;
    }
    else
#endif
    {
        waveformat_out->mode = FMOD_SOFTWARE;
    }

    if (!(mMode & FMOD_LOWMEM) && mNamesChunk && mHeader.namesChunkSizeBytes)
    {
        int i = (mInclusionList ? mInclusionList[index] : index);
        unsigned int nameoffsetbytes = *(unsigned int *)(mNamesChunk + i * sizeof(unsigned int));

        #ifdef PLATFORM_ENDIAN_BIG
        nameoffsetbytes = (unsigned int)FMOD_SWAPENDIAN_DWORD(nameoffsetbytes);
        #endif

        FMOD_strncpy(waveformat_out->name, mNamesChunk + nameoffsetbytes, FMOD_STRING_MAXNAMELEN);
    }

    switch (numchannels)
    {
        case 0:
            waveformat_out->channels = 1;
            break;
        case 1:
            waveformat_out->channels = 2;
            break;
        case 2:
            waveformat_out->channels = 6;
            break;
        case 3:
            waveformat_out->channels = 8;
            break;
        default:
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::getWaveFormatInternal", "Invalid channel count. Possible corrupt fsb!\n"));
            return FMOD_ERR_INTERNAL;
    }

    switch (frequency)
    {
        case 0:
            waveformat_out->frequency = 4000;
            break;
        case 1:
            waveformat_out->frequency = 8000;
            break;
        case 2:
            waveformat_out->frequency = 11000;
            break;
        case 3:
            waveformat_out->frequency = 12000;
            break;
        case 4:
            waveformat_out->frequency = 16000;
            break;
        case 5:
            waveformat_out->frequency = 22050;
            break;
        case 6:
            waveformat_out->frequency = 24000;
            break;
        case 7:
            waveformat_out->frequency = 32000;
            break;
        case 8:
            waveformat_out->frequency = 44100;
            break;
        case 9:
            waveformat_out->frequency = 48000;
            break;
        case 10:
            waveformat_out->frequency = 96000;
            break;
        default:
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::getWaveFormatInternal", "Invalide frequency. Possible corrupt fsb!\n"));
            return FMOD_ERR_INTERNAL;
    }

    /*
        Now scan the sample metadata to get looppoints, channelmask and length/channel/frequency overrides
    */
    if (hasmetadata)
    {
        int offset = sizeof(FSB_SUBSOUND_HEADER);

        while (true)
        {
            FSB_METADATA_HEADER *chunkheader = (FSB_METADATA_HEADER *)((char *)s + offset);
            FSB_METADATA_HEADER tempmetadataheader;

            FMOD_memcpy(&tempmetadataheader, chunkheader, sizeof(FSB_METADATA_HEADER));

            FSB_METADATA metadatatype   = (FSB_METADATA)((tempmetadataheader >> FSB_METADATA_ID_SHIFT) & FSB_METADATA_ID_MASK);
            unsigned int metadatalength = (tempmetadataheader >> FSB_METADATA_LENGTH_SHIFT) & FSB_METADATA_LENGTH_MASK;
            unsigned int nextchunk      = (tempmetadataheader >> FSB_METADATA_METADATA_SHIFT) & FSB_METADATA_METADATA_MASK;

            char *metadata = (char *)s + offset + sizeof(FSB_METADATA_HEADER);

            switch (metadatatype)
            {
                case FSB_METADATA_LENGTH:
                {
                    waveformat_out->lengthpcm = *(unsigned int *)metadata;

                    #ifdef PLATFORM_ENDIAN_BIG
                    waveformat_out->lengthpcm = FMOD_SWAPENDIAN_DWORD(waveformat_out->lengthpcm);
                    #endif

                    break;
                }
                case FSB_METADATA_CHANNELS:
                {
                    waveformat_out->channels = *(unsigned char *)metadata;

                    break;
                }
                case FSB_METADATA_FREQUENCY:
                {
                    waveformat_out->frequency = *(unsigned int *)metadata;

                    #ifdef PLATFORM_ENDIAN_BIG
                    waveformat_out->frequency = FMOD_SWAPENDIAN_DWORD(waveformat_out->frequency);
                    #endif

                    break;
                }
                case FSB_METADATA_LOOPPOINTS:
                {
                    int *looppoints = (int *)metadata;

                    waveformat_out->loopstart = looppoints[0];
                    waveformat_out->loopend   = looppoints[1];

                    #ifdef PLATFORM_ENDIAN_BIG
                    waveformat_out->loopstart = FMOD_SWAPENDIAN_DWORD(waveformat_out->loopstart);
                    waveformat_out->loopend   = FMOD_SWAPENDIAN_DWORD(waveformat_out->loopend);
                    #endif

                    if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE && mHeader.dataFormat == FMOD_SOUND_FORMAT_MPEG)
                    {
                        waveformat_out->loopstart /= 576;
                        waveformat_out->loopstart *= 576;
                    }

                    break;
                }
                case FSB_METADATA_SPEAKERMAP:
                {
                    switch (*(char *)metadata)
                    {
                        case FSB_SPEAKERMAP_ALLMONO:
                        {
                            waveformat_out->channelmask = SPEAKER_ALLMONO;
                            break;
                        }
                        case FSB_SPEAKERMAP_ALLSTEREO:
                        {
                            waveformat_out->channelmask = SPEAKER_ALLSTEREO;
                            break;
                        }
                        case FSB_SPEAKERMAP_PROTOOLS:
                        {
                            waveformat_out->channelmask = SPEAKER_PROTOOLS;
                            break;
                        }
                        default:
                        {
                            waveformat_out->channelmask = 0;
                        }
                    }

                    break;
                }
                default:
                    break;  // Nothing to do for this metadata type
            }

            offset += (metadatalength + sizeof(FSB_METADATA_HEADER));

            if (!nextchunk)
            {
                break;
            }
        }

        metadataoffset = offset;
    }

    waveformat_out->lengthpcm = lengthpcm;

    /*
        Calculate length in bytes of sample from fsb length and offsets

        We don't care about lengthbytes if we called getWaveFormatInternal from openInternal.
        mShdr would not have been fully set up yet, so don't do this stuff if called from
        openInternal.
    */
    if (!called_from_openinternal)
    {
        if (mShdr[index] == mLastHeader)
        {
            /*
                Last subsound, calculate from mSrcDataOffset + datachunksize - offset
            */
            waveformat_out->lengthbytes = mSrcDataOffset + mHeader.dataChunkSizeBytes - offset;
        }
        else
        {
            FSB_SUBSOUND_HEADER *nextheader = (FSB_SUBSOUND_HEADER *)((char *)mShdr[index] + (metadataoffset ? metadataoffset : sizeof(FSB_SUBSOUND_HEADER)));

            subsoundHeaderCopy(&tempheader, nextheader); /* Copy onto the stack instead of point for alignment reasons, 3DS cannot load a 64bit int from a non 8 byte aligned address. */

            int nextoffset = (int)((tempheader >> FSB_SUBSOUND_OFFSET_SHIFT   ) & FSB_SUBSOUND_OFFSET_MASK) * 32 + mSrcDataOffset; 

            waveformat_out->lengthbytes = nextoffset - offset;
        }
    }

    switch (mHeader.dataFormat)
    {
        case FMOD_SOUND_FORMAT_IMAADPCM:
        {
            #ifdef FMOD_SUPPORT_IMAADPCM
            if (mDecodeADPCM)
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_IMAADPCM;
            }
            else
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
            }
            #else
            return FMOD_ERR_FORMAT;
            #endif

            break;
        }
        case FMOD_SOUND_FORMAT_VAG:
        {
            #ifdef FMOD_SUPPORT_VAG
            if (mVAG)
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
                waveformat_out->blockalign = 28 * sizeof(short) * waveformat_out->channels;
            }
            else
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_VAG;
            }
            #else
            return FMOD_ERR_FORMAT;
            #endif

            break;
        }
        case FMOD_SOUND_FORMAT_XMA:
        {               
            if (mUserMode & FMOD_CREATESTREAM || ((waveformat_out->mode & FMOD_SOFTWARE || mUserMode & FMOD_SOFTWARE) && !(mUserMode & FMOD_CREATECOMPRESSEDSAMPLE)))
            {
#if defined(FMOD_SUPPORT_ACPXMA)
                waveformat_out->format = FMOD_SOUND_FORMAT_PCMFLOAT;
                waveformat_out->blockalign = 128 * sizeof(float) * waveformat_out->channels;
#else
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
#endif
            }
            else
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_XMA;
                waveformat_out->mode |= FMOD_CREATECOMPRESSEDSAMPLE;
            }
            break;
        } 
        case FMOD_SOUND_FORMAT_MPEG:
        {               
            #ifdef FMOD_SUPPORT_STREAMING
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE && !(mUserMode & FMOD_CREATESTREAM))
            #else
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE)
            #endif
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_MPEG;
                waveformat_out->mode |= FMOD_CREATECOMPRESSEDSAMPLE;
            }
            else
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
            }

            break;
        }
        case FMOD_SOUND_FORMAT_CELT:
        {               
            #ifdef FMOD_SUPPORT_STREAMING
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE && !(mUserMode & FMOD_CREATESTREAM))
            #else
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE)
            #endif
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_CELT;
                waveformat_out->mode |= FMOD_CREATECOMPRESSEDSAMPLE;
            }
            else
            {
                #ifdef FMOD_CELT_USEINT16
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
                #else
                waveformat_out->format = FMOD_SOUND_FORMAT_PCMFLOAT;
                #endif
            }

            break;
        }
        case FMOD_SOUND_FORMAT_AT9:
        {
            #if defined(FMOD_SUPPORT_ACPAT9)
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE && !(mUserMode & FMOD_CREATESTREAM))
            {                
                waveformat_out->format = FMOD_SOUND_FORMAT_AT9;
                waveformat_out->mode |= FMOD_CREATECOMPRESSEDSAMPLE;
            }
            else
            #endif
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
            }
            break;
        }
        case FMOD_SOUND_FORMAT_XWMA:
        {
            waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
            break;
        }
        case FMOD_SOUND_FORMAT_VORBIS:
        {
			
            #ifdef FMOD_SUPPORT_STREAMING
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE && !(mUserMode & FMOD_CREATESTREAM))
            #else
            if (mUserMode & FMOD_CREATECOMPRESSEDSAMPLE)
            #endif
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_VORBIS;
                waveformat_out->mode |= FMOD_CREATECOMPRESSEDSAMPLE;
            }
            else
            {
                waveformat_out->format = FMOD_SOUND_FORMAT_PCM16;
                //waveformat_out->format = FMOD_SOUND_FORMAT_PCMFLOAT;
            }
            break;
        }
        default:
        {
            waveformat_out->format = mHeader.dataFormat;
            break;
        }
    }
    
    /*
        Block size override based on machine specific block sizes.
    */
    if (!waveformat_out->blockalign)
    {
        if (0) {}
#if defined(FMOD_SUPPORT_VAG) || defined(FMOD_SUPPORT_HEVAG)
        else if (waveformat_out->format == FMOD_SOUND_FORMAT_VAG || waveformat_out->format == FMOD_SOUND_FORMAT_HEVAG)
        {
            waveformat_out->blockalign = 0;
            while (waveformat_out->blockalign <= SOUND_READCHUNKSIZE)
            {
                waveformat_out->blockalign += 16 * waveformat_out->channels;   /* Make the block size bigger to do bigger dma chunks. */
            }
            waveformat_out->blockalign -= 16 * waveformat_out->channels;       /* Rewind one to get it under. */
        }
#endif
#ifdef FMOD_SUPPORT_GCADPCM
        else if (waveformat_out->format == FMOD_SOUND_FORMAT_GCADPCM)
        {
            waveformat_out->blockalign = 32 * waveformat_out->channels;
        }
#endif
#ifdef FMOD_SUPPORT_XMA
        else if (waveformat_out->format == FMOD_SOUND_FORMAT_XMA)
        {
            waveformat_out->blockalign = 2048;               
        }
#endif
#ifdef FMOD_SUPPORT_MPEG
        else if (waveformat_out->format == FMOD_SOUND_FORMAT_MPEG)
        {
            waveformat_out->blockalign = 1152 * sizeof(signed short) * waveformat_out->channels;
        }
#endif
        else
        {
            SoundI::getBytesFromSamples(1, (unsigned int *)&waveformat_out->blockalign, waveformat_out->channels, waveformat_out->format);               
        }
    }

    if (waveformat_out->loopstart >= waveformat_out->loopend)
    {
        waveformat_out->loopstart = 0;
        waveformat_out->loopend = waveformat_out->lengthpcm - 1;
    }

    if (!waveformat_out->channelmask)
    {
        if (waveformat_out->channels == 4)
        {
            waveformat_out->channelmask = SPEAKER_QUAD;
        }
        else if (waveformat_out->channels == 6)
        {
            waveformat_out->channelmask = SPEAKER_5POINT1;
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::getContextInternal(int subsound, void **context, unsigned int *contextLength)
{
    FSB_SUBSOUND_HEADER *s = mShdr[subsound];
    FSB_SUBSOUND_HEADER tempheader;

    subsoundHeaderCopy(&tempheader, s); /* Copy onto the stack instead of point for alignment reasons, 3DS cannot load a 64bit int from a non 8 byte aligned address. */

    int hasmetadata = (int)((tempheader >> FSB_SUBSOUND_METADATA_SHIFT ) & FSB_SUBSOUND_METADATA_MASK);

    if (hasmetadata)
    {
        int offset = sizeof(FSB_SUBSOUND_HEADER);
        while (true)
        {
            FSB_METADATA_HEADER chunkheader = *(FSB_METADATA_HEADER *)((char *)s + offset);

            FSB_METADATA metadatatype   = (FSB_METADATA)((chunkheader >> FSB_METADATA_ID_SHIFT) & FSB_METADATA_ID_MASK);
            unsigned int metadatalength = (chunkheader >> FSB_METADATA_LENGTH_SHIFT) & FSB_METADATA_LENGTH_MASK;
            unsigned int nextchunk      = (chunkheader >> FSB_METADATA_METADATA_SHIFT) & FSB_METADATA_METADATA_MASK;

            char *metadata = (char *)s + offset + sizeof(FSB_METADATA_HEADER);

            if (metadatatype == FSB_METADATA_GCADPCMCONTEXT ||
                metadatatype == FSB_METADATA_XMASEEKTABLE ||
                metadatatype == FSB_METADATA_AT9CONFIGDATA ||
                metadatatype == FSB_METADATA_XWMAFORMATDATA || 
				metadatatype == FSB_METADATA_VORBISCODECSETUPDATA)
            {
                *context = (void *)metadata;
                
                if (contextLength)
                {
                    *contextLength = metadatalength;
                }

                return FMOD_OK;
            }

            offset += (metadatalength + sizeof(FSB_METADATA_HEADER));

            if (!nextchunk)
            {
                break;
            }
        }
    }

    FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecFSB5::getContextInternal", "Format has no context!\n"));

    return FMOD_ERR_FORMAT;
}
#endif


#ifdef FMOD_SUPPORT_MEMORYTRACKER

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::getMemoryUsedImpl(MemoryTracker *tracker)
{
    if (mShdr)
    {
        tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(void *) * mHeader.numSubSounds);
    }

    tracker->add(false, FMOD_MEMBITS_CODEC, mHeader.headerChunkSizeBytes + mHeader.namesChunkSizeBytes);

    #ifdef FMOD_SUPPORT_IMAADPCM
    if (mADPCM)
    {
        tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(CodecWav));
        
        if (mADPCM->mWaveFormatMemory)
        {
            tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(FMOD_CODEC_WAVEFORMAT));
        }

        if (mADPCM->mPCMBufferMemory)
        {
            tracker->add(false, FMOD_MEMBITS_CODEC, mADPCM->mPCMBufferLengthBytes + 16);
        }
    }
    #endif
    #ifdef FMOD_SUPPORT_MPEG
    if (mMPEG)
    {    
        tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(CodecMPEG));

        if (mMPEG->mWaveFormatMemory)
        {
             tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(FMOD_CODEC_WAVEFORMAT));
        }

        if (mMPEG->mMemoryBlockMemory)
        {
             tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(CodecMPEG_MemoryBlock) * (mChannels > 2 ? mChannels : 1) + 16);
        }

        if (mMPEG->mPCMBufferMemory)
        {
            tracker->add(false, FMOD_MEMBITS_CODEC, mMPEG->mPCMBufferLengthBytes + 16);
        }
    }
    #endif
    #ifdef FMOD_SUPPORT_VAG
    if (mVAG)
    {
        tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(CodecVAG));

        if (mVAG->mWaveFormatMemory)
        {
             tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(FMOD_CODEC_WAVEFORMAT));
        }
    }
    #endif

    if (mReadBuffer)
    {
        tracker->add(false, FMOD_MEMBITS_CODEC, mReadBufferLength);
    }

    if (mPCMBufferMemory)
    {
        tracker->add(false, FMOD_MEMBITS_CODEC, mPCMBufferLengthBytes + 16);
    }

    if (mSyncPointData)
    {
        tracker->add(false, FMOD_MEMBITS_CODEC, mHeader.numSubSounds * sizeof(char *));
    }

    /*
        NEED TO WORK OUT HOW TO MAKE THIS ONLY HAPPEN ONCE.  WE CANT PUT IT IN SYSTEMI::GETMEMORYUSED - THEN THE PLUGIN VERSION COMPLAINS.
    */
    #ifdef FMOD_FSB5_USEHEADERCACHE
    {
        CodecFSB5Cache *current = 0;

        FMOD_OS_CriticalSection_Enter(FMOD::gGlobal->gAsyncCrit);

        for (current = (CodecFSB5Cache *)CodecFSB5::gCacheHead.getNext(); current != &CodecFSB5::gCacheHead; current = (CodecFSB5Cache *)current->getNext())
        {
            tracker->add(false, FMOD_MEMBITS_CODEC, sizeof(CodecFSB5Cache));
        }

        FMOD_OS_CriticalSection_Leave(FMOD::gGlobal->gAsyncCrit);
    }
    #endif

    return FMOD_OK;
}

#endif


#ifndef PLATFORM_PS3_SPU

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::resetInternal() 
{
    #ifdef FMOD_SUPPORT_XMA
    if (mXMA)
    {
        mXMA->reset();
    }
    #endif
    #ifdef FMOD_SUPPORT_IMAADPCM
    if (mADPCM)
    {
        mADPCM->reset();
    }
    #endif
    #ifdef FMOD_SUPPORT_MPEG
    if (mMPEG)
    {
        mMPEG->reset();
    }
    #endif
    #ifdef FMOD_SUPPORT_FSB_VORBIS
    if (mVorbis)
    {
        mVorbis->reset();
    }
    #endif

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecFSB5::canPointInternal() 
{
    #ifdef FMOD_SUPPORT_XMA
    if (mXMA)
    {
        return FMOD_ERR_MEMORY_CANTPOINT;
    }
    #endif
    #ifdef FMOD_SUPPORT_IMAADPCM
    if (mADPCM)
    {
        return FMOD_ERR_MEMORY_CANTPOINT;
    }
    #endif
    #ifdef FMOD_SUPPORT_MPEG
    if (mMPEG)
    {
        return FMOD_ERR_MEMORY_CANTPOINT;
    }
    #endif

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::openCallback(FMOD_CODEC_STATE *codec, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->openInternal(usermode, userexinfo);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::closeCallback(FMOD_CODEC_STATE *codec)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->closeInternal();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::readCallback(FMOD_CODEC_STATE *codec, void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->readInternal(buffer, sizebytes, bytesread);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::setPositionCallback(FMOD_CODEC_STATE *codec, int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->setPositionInternal(subsound, position, postype);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::getPositionCallback(FMOD_CODEC_STATE *codec, unsigned int *position, FMOD_TIMEUNIT postype)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->getPositionInternal(position, postype);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::soundcreateCallback(FMOD_CODEC_STATE *codec, int subsound, FMOD_SOUND *sound)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->soundcreateInternal(subsound, sound);
}

#endif //!PLATFORM_PS3_SPU


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::getWaveFormatCallback(FMOD_CODEC_STATE *codec, int subsound, FMOD_CODEC_WAVEFORMAT *waveformat)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->getWaveFormatInternal(subsound, waveformat);
}

#ifndef PLATFORM_PS3_SPU

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::resetCallback(FMOD_CODEC_STATE *codec)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->resetInternal();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::canPointCallback(FMOD_CODEC_STATE *codec)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->canPointInternal();
}


#ifdef FMOD_SUPPORT_MEMORYTRACKER
/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::getMemoryUsedCallback(FMOD_CODEC_STATE *codec, MemoryTracker *tracker)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->getMemoryUsed(tracker);
}
#endif


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_UINT64 F_CALLBACK CodecFSB5::getHashCallback(FMOD_CODEC_STATE *codec)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->getHashInternal();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecFSB5::getContextCallback(FMOD_CODEC_STATE *codec, int subsound, void **context, unsigned int *contextLength)
{
    CodecFSB5 *fsb = (CodecFSB5 *)codec;    

    return fsb->getContextInternal(subsound, context, contextLength);
}

#endif //!PLATFORM_PS3_SPU

}

#endif

