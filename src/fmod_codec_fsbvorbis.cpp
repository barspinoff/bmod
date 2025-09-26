#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_FSB_VORBIS

#include "fmod.h"
#include "fmod_codec_fsbvorbis.h"
#include "fmod_codec_wav.h"
#include "fmod_debug.h"
#include "fmod_file.h"
#include "fmod_metadata.h"
#include "fmod_string.h"
#include "fmod_dsp_codec.h"
#include "fmod_localcriticalsection.h"

#ifdef PLATFORM_PS3_SPU
#include "fmod_common_spu.h"
#include "fmod_spu_printf.h"
#include <cell/dma.h>
#endif

#ifdef PLATFORM_PS3_PPU
#include "fmod_output_ps3.h"
#endif

extern "C"
{
#include "../lib/tremor_lowmem/tremor_codec_internal.h"
};

#include <string.h>


#ifndef PLATFORM_PS3_SPU
#include "fmod_codec_fsbvorbis_books.cpp"
#endif

namespace FMOD
{
#if defined(PLATFORM_PS3_SPU)
static const int MaxPacketSize = 1666;  // SPU read and seek only deal with 2 channel sources
#else
static const int MaxPacketSize = 6144;  // Enough for 8 channels at max quality
#endif

#ifndef PLATFORM_PS3_SPU
CodecVorbis::CodecSetupCache CodecVorbis::gSetupCacheHead;
#endif

FMOD_CODEC_DESCRIPTION_EX vorbiscodec;

#ifdef PLUGIN_EXPORTS

#ifdef __cplusplus
extern "C" {
#endif

    /*
        FMODGetCodecDescription is mandantory for every fmod plugin.  This is the symbol the registerplugin function searches for.
        Must be declared with F_API to make it export as stdcall.
    */
    F_DECLSPEC F_DLLEXPORT FMOD_CODEC_DESCRIPTION_EX * F_API FMODGetCodecDescriptionEx()
    {
        return CodecVorbis::getDescriptionEx();
    }

#ifdef __cplusplus
}
#endif

#endif  /* PLUGIN_EXPORTS */

#ifndef PLATFORM_PS3_SPU

extern "C" {
static char* CodecSetupMem = 0;
static int CodecSetupMemLeft = 0;

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
void * FMOD_FSBVorbis_Memalign(int align, int size)
{
    if (CodecSetupMem == 0 || CodecSetupMemLeft <= 0)
    {
        return 0;
    }
    FMOD_UINT64 block = (FMOD_UINT64) CodecSetupMem;
    FMOD_UINT64 blockpadding = ((block + align-1) & ~(align-1)) - block;
    FMOD_UINT64 alignedsize = (size + (align-1)) & ~(align-1);
    CodecSetupMem += (blockpadding + alignedsize);
    CodecSetupMemLeft -= (int)(blockpadding + alignedsize);
    return (void*)(block + blockpadding);
}

void * FMOD_FSBVorbis_Malloc(int size)
{
    return FMOD_FSBVorbis_Memalign(4, size);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
void * FMOD_FSBVorbis_Calloc(int count, int size)
{
    return FMOD_FSBVorbis_Malloc(count*size);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
void * FMOD_FSBVorbis_ReAlloc(void *ptr, int size)
{
    return 0;
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
void FMOD_FSBVorbis_Free(void *ptr)
{
}
};

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_CODEC_DESCRIPTION_EX *CodecVorbis::getDescriptionEx()
{
    memset(&vorbiscodec, 0, sizeof(FMOD_CODEC_DESCRIPTION_EX));

    vorbiscodec.name        = "FMOD Vorbis Codec";
    vorbiscodec.version     = 0x00010100;
    vorbiscodec.timeunits   = FMOD_TIMEUNIT_PCM;
    vorbiscodec.open        = &CodecVorbis::openCallback;
    vorbiscodec.close       = &CodecVorbis::closeCallback;
    vorbiscodec.read        = &CodecVorbis::readCallback;
    vorbiscodec.setposition = &CodecVorbis::setPositionCallback;
	vorbiscodec.reset	    = &CodecVorbis::resetCallback;

	vorbiscodec.mType       = FMOD_SOUND_TYPE_VORBIS;
    vorbiscodec.mSize       = sizeof(CodecVorbis);

    return &vorbiscodec;
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecVorbis::openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    /*
        CodecVorbis for fsb only
    */

    return FMOD_ERR_FORMAT;
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecVorbis::closeInternal()
{    
    if (mWaveFormatMemory)
    {
        FMOD_Memory_Free(mWaveFormatMemory);
        mWaveFormatMemory = 0;
    }

    if (mStateMem)
    {
        FMOD_Memory_Free(mStateMem);
        mStateMem = 0;
    }
    return FMOD_OK;
}

FMOD_RESULT CodecVorbis::addCodecSetup(int numchannels, int frequency, unsigned int codecSetupHash, unsigned char* codecSetupData, int codecSetupLength)
{
    CodecSetupCache *current;
	bool found = false;
    LocalCriticalSection critSec(FMOD::gGlobal->gAsyncCrit, true);

	for (current = (CodecSetupCache *)gSetupCacheHead.getNext(); current != &gSetupCacheHead; current = (CodecSetupCache *)current->getNext())
	{
		if (current->mHash == codecSetupHash)
		{
			found = true;
			break;
		}
	}

	if (found)
	{
		current->mShareCount++;
        return FMOD_OK;
	}

    
	CodecSetupCache* setupCache = FMOD_Object_Calloc(CodecSetupCache);
	if (!setupCache)
	{
		return FMOD_ERR_MEMORY;
	}

	setupCache->mHash = codecSetupHash;
	setupCache->mShareCount = 1;
    
    int foundSetupDataLength;
    const unsigned char* foundSetupData;
    
    unsigned char fmod_tremor_codebookdata[VorbisCodecSetupMaxLength];

    if (codecSetupData)
    {
        // Use the packed codec setup from the V0 header
        foundSetupData = codecSetupData;
        foundSetupDataLength = codecSetupLength;
    }
    else
    {
        // Search our dumped codec setups
        int foundPackedSetup = -1;
        for (int i = 0; i < VorbisCodecSetupCount; i++)
        {
            if (VorbisCodecSetups[i].hash == codecSetupHash)
            {
                foundPackedSetup = i;
                break;
            }
        }

        if (foundPackedSetup == -1)
        {   
            
        	FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::addCodecSetup", "Packed codec setup with hash 0x%08x not found.\n", codecSetupHash));
            FMOD_Memory_Free(setupCache);
            return FMOD_ERR_INTERNAL;
        }
        
        foundSetupDataLength = VorbisCodecSetups[foundPackedSetup].size;    
        if (VorbisCodecSetups[foundPackedSetup].base)
        {
            // Copy over the base data and apply patch
            FMOD_memcpy(fmod_tremor_codebookdata, VorbisCodecSetups[foundPackedSetup].base, VorbisCodecSetups[foundPackedSetup].size);
            FMOD_memcpy(fmod_tremor_codebookdata + VorbisCodecSetups[foundPackedSetup].patchstart, VorbisCodecSetups[foundPackedSetup].data, VorbisCodecSetups[foundPackedSetup].patchlength);
            foundSetupData = fmod_tremor_codebookdata;
        }
        else
        {
            // use the data directly
            foundSetupData = VorbisCodecSetups[foundPackedSetup].data;
        }
    }
    
    // verify the data is a codec setup packet
    static const unsigned char checkString[] = { 0x05, 'v', 'o', 'r', 'b', 'i', 's' };
    for (int k = 0; k < sizeof(checkString) / sizeof(checkString[0]); k++)
    {
        if (checkString[k] != foundSetupData[k])
        {
            FMOD_Memory_Free(setupCache);            
        	FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::addCodecSetup", "Packed codec setup does not have correct prefix.\n"));
            return FMOD_ERR_FORMAT;
        }
    }
	foundSetupData += 7;
	foundSetupDataLength -= 7;
	
	fmod_tremor_info info;
	FMOD_memset(&info, 0, sizeof(fmod_tremor_info));
	info.channels = numchannels;
    info.rate = frequency;

    // Find out how much memory is needed to store the decoded setup data
	fmod_tremor_buffer b;	
    fmod_tremor_buffer_init(&b, foundSetupData, foundSetupDataLength);
    
    int mem_needed = 0;
    mem_needed += sizeof(fmod_tremor_codec_setup_info);
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 16);
    
    int books_mem_needed = fmod_tremor_unpack_books_mem_needed(&info, &b); 
    if (books_mem_needed < 0)
    {
        
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::addCodecSetup", "Error getting memory required for unpacking codec setup.\n"));
        FMOD_Memory_Free(setupCache);
        return FMOD_ERR_FILE_BAD;
    }

    mem_needed += books_mem_needed;
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 16);

    #ifdef PLATFORM_PS3
    // check this codec setup will fit on the SPU
    if (sizeof(FMOD::DSPCodecVorbis) + mem_needed > FMOD_VORBIS_PS3_DSPSIZE)
    {
        
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::addCodecSetup", "Not enough SPU buffer for unpacked codec setup.\n"));
        FMOD_Memory_Free(setupCache);
        return FMOD_ERR_INTERNAL;
    }
    #endif


    setupCache->mSize = mem_needed;
    setupCache->mMemoryBlock = FMOD_Memory_Alloc(mem_needed + 15);
    if (!setupCache->mMemoryBlock)
	{
        FMOD_Memory_Free(setupCache);
		return FMOD_ERR_MEMORY;
	}

    CodecSetupMem = (char*) FMOD_ALIGNPOINTER(setupCache->mMemoryBlock, 16); //start allocating on the 16 byte boundary
    CodecSetupMemLeft = mem_needed;

    info.codec_setup = setupCache->mCodecSetup = (fmod_tremor_codec_setup_info*) FMOD_FSBVorbis_Malloc(sizeof(fmod_tremor_codec_setup_info));
    setupCache->mCodecSetup->blocksizes[0] = FMOD_VORBIS_SHORT_BLOCKSIZE;
	setupCache->mCodecSetup->blocksizes[1] = FMOD_VORBIS_LONG_BLOCKSIZE;
    	
    fmod_tremor_buffer_init(&b, foundSetupData, foundSetupDataLength);
	int ret = fmod_tremor_unpack_books(&info, &b); 

    if (ret < 0)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::addCodecSetup", "Error unpacking codec setup.\n"));
        FMOD_Memory_Free(setupCache->mMemoryBlock);
        FMOD_Memory_Free(setupCache);
        return FMOD_ERR_FILE_BAD;
    }

    CodecSetupMem = 0;
    if (CodecSetupMemLeft > 16) // we may have some memory left over to pad the block out a multiple of 16, anything more means something went wrong
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::addCodecSetup", "Mismatch between memory allocated and memory used when unpacking codec setup.\n"));
        FMOD_Memory_Free(setupCache->mMemoryBlock);
        FMOD_Memory_Free(setupCache);
        return FMOD_ERR_INTERNAL;
    }
    
    setupCache->addBefore(&gSetupCacheHead);    

#if defined(FMOD_DEBUG)
//    patchCodecSetup(setupCache->mCodecSetup, numchannels, setupCache->mSize);
#endif

	return (ret == 0) ? FMOD_OK : FMOD_ERR_FILE_BAD;
}

FMOD_RESULT CodecVorbis::releaseCodecSetup(unsigned int codecSetupHash)
{    
	CodecSetupCache *current;
	bool found = false;
    LocalCriticalSection critSec(FMOD::gGlobal->gAsyncCrit, true);
    
	for (current = (CodecSetupCache *)gSetupCacheHead.getNext(); current != &gSetupCacheHead; current = (CodecSetupCache *)current->getNext())
	{
		if (current->mHash == codecSetupHash)
		{
			found = true;
			break;
		}
	}
    
    if (!found)
    {        
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::releaseCodecSetup", "Attempted to release codec setup with hash 0x%08x that hasn't been allocated.\n", codecSetupHash));
        return FMOD_ERR_INTERNAL;
    }

    current->mShareCount--;

    if (current->mShareCount == 0)
    {
        FMOD_Memory_Free(current->mMemoryBlock);
        current->removeNode();
        FMOD_Memory_Free(current);
    }

    return FMOD_OK;
}

FMOD_RESULT CodecVorbis::resetInternal()
{
    return FMOD_OK;
}

FMOD_RESULT CodecVorbis::resetDecoder(int channels, int frequency, unsigned int codecSetupHash, FMOD_VORBIS_SEEKENTRY* seekTable)
{
    mSetupHash = codecSetupHash;

    mSeekTable = seekTable;

    mEOS = false;

	mInfo.version = 0;
	mInfo.channels = channels;
	mInfo.rate = frequency;
    			
	CodecSetupCache *current;
	bool found = false;
    {
        LocalCriticalSection critSec(FMOD::gGlobal->gAsyncCrit, true);
	    for (current = (CodecSetupCache *)gSetupCacheHead.getNext(); current != &gSetupCacheHead; current = (CodecSetupCache *)current->getNext())
	    {
		    if (current->mHash == codecSetupHash)
		    {
			    found = true;
			    break;
		    }
        }
    }
    
    if (!found)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::resetDecoder", "Codec setup with hash 0x%08x hasn't been allocated.\n", codecSetupHash));
        return FMOD_ERR_INTERNAL;
    }

    mCodecSetupMem = current->mCodecSetup;
    mCodecSetupLength = current->mSize;

    mInfo.codec_setup = current->mCodecSetup;
    setStateMemory(mState, channels);
    fmod_tremor_dsp_restart(mState);
    for (int c = 0; c < channels; c++)
    {
        FMOD_memset(mState->mdctright[c], 0, (FMOD_VORBIS_LONG_BLOCKSIZE >> 2) * sizeof(float));
        FMOD_memset(mState->pcm[c], 0, (FMOD_VORBIS_LONG_BLOCKSIZE >> 1) * sizeof(float));
    }
    
    #ifdef PLATFORM_ENDIAN_BIG
    mFile->mFlags |= FMOD_FILE_BIGENDIAN;
    #endif

	return FMOD_OK;
}
#endif // #ifndef PLATFORM_PS3_SPU

int CodecVorbis::getStateMemoryRequired(int channels)
{
    int memsize0 = 
        sizeof(fmod_tremor_dsp_state) +        
        sizeof(float*) * channels * 2;
    int memsize = ((memsize0 + 15) & ~15) + 
        (FMOD_VORBIS_LONG_BLOCKSIZE >> 2) * sizeof(float) * channels +
        (FMOD_VORBIS_LONG_BLOCKSIZE >> 1) * sizeof(float) * channels;

#if defined(PLATFORM_PS3)
    memsize = FMOD_ALIGNPOINTER(memsize, 16);
#endif

    return memsize;
}

FMOD_RESULT CodecVorbis::setStateMemory(void* memory, int channels)
{
    patchStateMemory(memory, channels);
	mState = (fmod_tremor_dsp_state*) memory;
    mState->vi = &mInfo;
    return FMOD_OK;
}

FMOD_RESULT CodecVorbis::patchStateMemory(void* memory, int channels)
{
	char* ptr = (char*) memory;
    fmod_tremor_dsp_state* state = (fmod_tremor_dsp_state*) memory;
	ptr += sizeof(fmod_tremor_dsp_state);

    state->mdctright = (float**) ptr;
    ptr += sizeof(float*) * channels;
    state->pcm = (float**) ptr;
    ptr += sizeof(float*) * channels;

    ptr = (char*)(FMOD_UINT64(ptr + 15) & ~15);
        
	for (int c = 0; c < channels; c++)
	{
        state->mdctright[c] = (float*) ptr;
        ptr += (FMOD_VORBIS_LONG_BLOCKSIZE>>2) * sizeof(float);
        
        state->pcm[c] = (float*) ptr;
        ptr += (FMOD_VORBIS_LONG_BLOCKSIZE>>1) * sizeof(float);
	}
	
	return FMOD_OK;
}

FMOD_RESULT CodecVorbis::setCodecSetupMemory(void* memory, int channels, int size)
{
    patchCodecSetup(memory, channels, size);
    
    mInfo.codec_setup = memory;

    return FMOD_OK;
}

FMOD_RESULT CodecVorbis::patchCodecSetup(void* memory, int channels, int size)
{
    fmod_tremor_codec_setup_info* codecSetup = (fmod_tremor_codec_setup_info*) memory;
    FMOD_UINT_NATIVE ptr = (FMOD_UINT_NATIVE) memory;
    ptr += sizeof(fmod_tremor_codec_setup_info);
    ptr = FMOD_ALIGNPOINTER(ptr, 16);

    codecSetup->book_param = (fmod_tremor_codebook*) ptr;
    ptr += sizeof(fmod_tremor_codebook) * codecSetup->books;

    for (int i = 0; i < codecSetup->books; i++)
    {
        fmod_tremor_codebook* book = codecSetup->book_param + i;
        
        ptr = FMOD_ALIGNPOINTER(ptr, 16);
        book->codes = (void*)ptr;
        ptr += (book->code_numbytes * (book->used_entries+1));
        ptr = FMOD_ALIGNPOINTER(ptr, 16);

        if (book->maptype)
        {
            book->values = (char*)ptr;
            ptr += (book->value_numbytes * book->used_entries);
            ptr = FMOD_ALIGNPOINTER(ptr, 4);
        }
        else
        {
            book->index = (short*)ptr;
            ptr += (sizeof(short) * book->used_entries);
            ptr = FMOD_ALIGNPOINTER(ptr, 4);
        }
        
        book->codelengths = (char*) ptr;
        ptr += (book->used_entries * sizeof(char));
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
        
        book->firsttable = (ogg_uint16_t*) ptr;
        ptr += (1 << book->firsttablen) * sizeof(ogg_uint16_t);
    }
    ptr = FMOD_ALIGNPOINTER(ptr, 4);
    
    codecSetup->floor_param = (fmod_tremor_info_floor**)ptr;
    ptr += sizeof(fmod_tremor_info_floor*) * codecSetup->floors;
    ptr = FMOD_ALIGNPOINTER(ptr, 4);
    codecSetup->floor_type = (char*)ptr;
    ptr += (sizeof(char) * codecSetup->floors);
    ptr = FMOD_ALIGNPOINTER(ptr, 4);
    for (int i = 0; i < codecSetup->floors; i++)
    {
        codecSetup->floor_param[i] = (fmod_tremor_info_floor*)ptr;
        ptr += sizeof(fmod_tremor_info_floor1);
        ptr = FMOD_ALIGNPOINTER(ptr, 4);

        fmod_tremor_info_floor1* floor = (fmod_tremor_info_floor1*)codecSetup->floor_param[i];

        floor->partitionclass= (char *) ptr;
        ptr += (floor->partitions*sizeof(char));
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
        int maxclass = -1;
        
        for(int j=0; j<floor->partitions; j++)
        {
            if(maxclass<floor->partitionclass[j])maxclass=floor->partitionclass[j];
        }

        floor->fclass=(floor1class *)ptr;
        ptr += ((maxclass+1)*sizeof(floor1class));
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
        
        int count=0;
        for(int j=0; j < floor->partitions; j++)
        {
            count += floor->fclass[floor->partitionclass[j]].class_dim; 
        }

        floor->postlist = (ogg_uint16_t *) ptr;
        ptr += ((count+2) * sizeof(ogg_uint16_t));
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
        floor->forward_index = (char *) ptr;
        ptr += ((count+2) * sizeof(char));
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
        floor->loneighbor= (char *) ptr;
        ptr += (count * sizeof(char));
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
        floor->hineighbor= (char *) ptr;
        ptr += (count * sizeof(char));
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
    }
    
    codecSetup->residue_param = (fmod_tremor_info_residue*)ptr;
    ptr += sizeof(fmod_tremor_info_residue) * codecSetup->residues;
    ptr = FMOD_ALIGNPOINTER(ptr, 4);
    for (int i = 0; i < codecSetup->residues; i++)
    {
        fmod_tremor_info_residue* residue = codecSetup->residue_param + i;
        residue->stagemasks = (unsigned char*)ptr;
        ptr += (sizeof(unsigned char) * residue->partitions);
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
        residue->stagebooks = (unsigned char*)ptr;
        ptr += sizeof(unsigned char) * 8 * residue->partitions;
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
    }
    
    codecSetup->map_param = (fmod_tremor_info_mapping*)ptr;
    ptr += sizeof(fmod_tremor_info_mapping) * codecSetup->maps;
    ptr = FMOD_ALIGNPOINTER(ptr, 4);
    for (int i = 0; i < codecSetup->maps; i++)
    {
        fmod_tremor_info_mapping* mapping = codecSetup->map_param + i;
        if (mapping->coupling_steps)
        {
            mapping->coupling = (coupling_step*)ptr;
            ptr += (mapping->coupling_steps * sizeof(coupling_step));
            ptr = FMOD_ALIGNPOINTER(ptr, 4);
        }

        if(mapping->submaps>1)
        {
            mapping->chmuxlist = (unsigned char*)ptr;
            ptr += (channels * sizeof(unsigned char));
            ptr = FMOD_ALIGNPOINTER(ptr, 4);
        }

        mapping->submaplist = (submap*) ptr;
        ptr += (sizeof(submap) * mapping->submaps);
        ptr = FMOD_ALIGNPOINTER(ptr, 4);
    }

    codecSetup->mode_param = (fmod_tremor_info_mode*)ptr;

    return FMOD_OK;
}

#ifdef PLATFORM_PS3_PPU
FMOD_RESULT CodecVorbis::runSpuDecode(unsigned char* inputbuffer, int inputLength, short* outputbuffer, int samplesDesired, int* samplesRead)
{
    FMOD_OS_CriticalSection_Enter(OutputPS3::mStreamDecodeCrit);								

    sys_event_t  event;
    OutputPS3   *output = (OutputPS3 *)mSystem->mOutput;
    
    if (inputLength)
    {
        FMOD_memcpy(OutputPS3::mStreamReadBuffer, inputbuffer, inputLength);
    }

    unsigned int sampleSizeBytes = sizeof(short) * waveformat->channels;
    static const unsigned int MaxOutputBytes = 2048;
    unsigned int maxSamples = MaxOutputBytes / sampleSizeBytes;

    {
        static const int MaxSPUSize = FMOD_VORBIS_PS3_DSPSIZE + 32768; // Same as FMODWORKSPACESIZE
        int spuMemNeeded = getStateMemoryRequired(waveformat->channels) + mCodecSetupLength + MaxOutputBytes + (inputLength+15&~15);
        if (spuMemNeeded > MaxSPUSize)
        {            
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::runSpuDecode", "%d bytes required for decode exceeds SPU workspace size of %d bytes.\n", spuMemNeeded, MaxSPUSize));
            return FMOD_ERR_INTERNAL;
        }
    }

    output->mMpegAddresses[0] = (unsigned int) (waveformat->channels << 16 | (waveformat->frequency & 0xFFFF));
    output->mMpegAddresses[1] = (unsigned int) FMOD_MIN(maxSamples, samplesDesired);
    output->mMpegAddresses[2] = (unsigned int) mState;
    output->mMpegAddresses[3] = (unsigned int) mCodecSetupMem;
    output->mMpegAddresses[4] = (unsigned int) mCodecSetupLength;
    output->mMpegAddresses[5] = (unsigned int) OutputPS3::mStreamReadBuffer;
    output->mMpegAddresses[6] = (unsigned int) inputLength;
    output->mMpegAddresses[7] = (unsigned int) OutputPS3::mStreamDecodeBuffer;

    *samplesRead = 0;

    #ifdef FMOD_SPURS
    {
        uint16_t waitmask = 0xffff;

        if (output->mSPURSMode == FMOD_PS3_SPURSMODE_TWOTASKS)
        {
            cellSpursEventFlagSet(&output->mMpegEventFlagSPU, 0x01);
        }
        else
        {
            cellAtomicIncr32((unsigned int *)&output->mStreamAtomic);

            if (output->mSPURSMode == FMOD_PS3_SPURSMODE_CREATECONTEXT)
            {
                cellSpursEventFlagSet(&output->mMixEventFlagSPU, 0x01);
            }
        }

        cellSpursEventFlagWait(&output->mMpegEventFlag, &waitmask, CELL_SPURS_EVENT_FLAG_OR);

        if (waitmask == 0xffff)
        {
            waitmask = 0;
        }

        *samplesRead = waitmask;
    }
    #elif defined(FMOD_EXTERNAL_JOBSYSTEM)
    *samplesRead = output->RunMPEGDecoderJob();
    #else
    {
        cellAtomicIncr32((unsigned int *)&output->mStreamAtomic);

        if (output->mSPURSMode == FMOD_PS3_SPURSMODE_TWOTASKS)
        {
            sys_event_port_send(output->mMpegEventPortSPU, 0, 0, 0);
        }
        else
        {
            sys_event_port_send(output->mEventPortMixSPU, 0, 0, 0);
        }

        sys_event_queue_receive(output->mMpegEventQueue, &event, SYS_NO_TIMEOUT);

        *samplesRead = event.data3;
    }
    #endif

    FMOD_memcpy(outputbuffer, OutputPS3::mStreamDecodeBuffer, sampleSizeBytes * *samplesRead);

    // patch the state back to PPU addresses
    setStateMemory(mState, waveformat->channels);

    FMOD_OS_CriticalSection_Leave(OutputPS3::mStreamDecodeCrit);

    return FMOD_OK;
}
#endif // #ifdef PLATFORM_PS3_PPU

FMOD_RESULT CodecVorbis::readPacketHeader(int* packetLength)
{
    FMOD_RESULT result;
    static const int MaxBuffer = 4; // biggest read with a V0 or V1 stream
    unsigned char readbuffer[MaxBuffer];

    if (MaxBuffer < mHeaderPacketLengthBytes)
    {
        
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::readPacketHeader", "Header length %d exceeds buffer size of %d.\n", mHeaderPacketLengthBytes, MaxBuffer));
        return FMOD_ERR_INTERNAL;
    }
    result = mFile->read(readbuffer, 1, mHeaderPacketLengthBytes);
    if (result != FMOD_OK)
    {
        return result;
    }

    // Read packet length for V0 or V1 header
    *packetLength = 0;
    for (int b = 0; b < mHeaderPacketLengthBytes; b++)
    {    
        *packetLength |= readbuffer[b] << (b*8);
    }

    // Seek past unused fields in V0 header
    if (mHeaderBytes - mHeaderPacketLengthBytes)
    {
        result = mFile->seek(mHeaderBytes - mHeaderPacketLengthBytes, SEEK_CUR);
        if (result != FMOD_OK)
        {
            return result;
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
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecVorbis::readInternal(void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
	FMOD_RESULT result;
    int error = 0;
	int ret = 0;
    FMOD_CODEC_WAVEFORMAT* mywaveformat = waveformat;
    fmod_tremor_info* myinfo = &mInfo;
    fmod_tremor_dsp_state* mystate = mState;
    
    unsigned char readbuffer[MaxPacketSize];

    *bytesread = 0;
    unsigned int sampleSize = sizeof(short) * waveformat->channels;
    unsigned int samplesDesired = sizebytes / sampleSize;
	unsigned int samplesRead = 0;

	while (samplesDesired > 0)
    {
        // Are there any samples left in the decoder
		int samplesLeft = fmod_tremor_dsp_pcmout(mState, 0, 0);
        #ifndef PLATFORM_PS3_PPU
		if (samplesLeft)
		{
			int samplesOut = fmod_tremor_dsp_pcmout(mState, (ogg_int16_t*)buffer + samplesRead * waveformat->channels, samplesDesired);
			samplesRead += samplesOut;
			samplesDesired -= samplesOut;				
			fmod_tremor_dsp_read(mState, samplesOut);
			if (samplesDesired == 0)
			{
				break;
			}
		}
        #else
        while (samplesLeft)
        {
            int samplesOut = 0;
            result = runSpuDecode(NULL, 0, (ogg_int16_t*)buffer + samplesRead * waveformat->channels, samplesDesired, &samplesOut);
            if (result != FMOD_OK)
            {
                return result;
            }
            samplesRead += samplesOut;
			samplesDesired -= samplesOut;	
            samplesLeft -= samplesOut; 
			if (samplesDesired == 0)
			{
				break;
			}
        }
		if (samplesDesired == 0)
		{
			break;
		}
        #endif
        
        int packetSize = 0;
        result = readPacketHeader(&packetSize);
        if (result != FMOD_OK)
        {
            return result;
        }
                
        unsigned char* input = readbuffer;
        if (packetSize > MaxPacketSize)
        {
            FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::readInternal", "Packet length %d exceeds buffer size of %d.\n", packetSize, MaxPacketSize));
            return FMOD_ERR_INTERNAL;
        }

		result = mFile->read(input, 1, packetSize);
        if (result != FMOD_OK)
        {
            return result;
        }        
        
        #ifdef PLATFORM_PS3_PPU
                
        int samplesOut = 0;
        result = runSpuDecode(readbuffer, packetSize, (ogg_int16_t*)buffer + samplesRead * waveformat->channels, samplesDesired, &samplesOut);
        if (result != FMOD_OK)
        {
            return result;
        }
        samplesRead += samplesOut;
        samplesDesired -= samplesOut;

        #else
        
        fmod_tremor_buffer pb;
        fmod_tremor_buffer_init(&pb, input, packetSize);        

        ret = fmod_tremor_dsp_synthesis(mState, &pb, 1);
		if (ret != 0)
		{
			return FMOD_ERR_FILE_BAD;
		}

        int samplesOut = fmod_tremor_dsp_pcmout(mState, (ogg_int16_t*)buffer + samplesRead * waveformat->channels, samplesDesired);
		samplesRead += samplesOut;
		samplesDesired -= samplesOut;
		fmod_tremor_dsp_read(mState, samplesOut);
        #endif
    }

    *bytesread = samplesRead * sampleSize;
	
	return FMOD_OK;	
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecVorbis::setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    FMOD_RESULT result;

    fmod_tremor_dsp_restart(mState);
    mEOS = false;
                
    int error = 0;
	int ret = 0;
    unsigned char *readbuffer;
    unsigned lastGranulePos = 0;
    int thisBlock = 0;
    int lastBlock = 0;
    int pcmOffset = 0;
    int packetLength = 0;
    fmod_tremor_buffer pb;
    FMOD_ALIGN16(unsigned char readbuffermemory[MaxPacketSize]);

    readbuffer = readbuffermemory;

    if (position > (unsigned)waveformat->frequency)
    {
        int seektablepos = ((position / waveformat->frequency) - 1);
        #ifdef PLATFORM_PS3_SPU
            pcmOffset = cellDmaGetUint32(mSeekTable + seektablepos, TAG4, TID, RID);
            int filePos = cellDmaGetUint32((int*)(mSeekTable + seektablepos)+1, TAG4, TID, RID);
            mFile->seek(mSrcDataOffset+filePos, SEEK_SET);
        #else
            pcmOffset = mSeekTable[seektablepos].pcmPos;
            mFile->seek(mSrcDataOffset+mSeekTable[seektablepos].filePos, SEEK_SET);
        #endif
    }
    else
    {
        mFile->seek(mSrcDataOffset, SEEK_SET);
    }

    while (1)
    {
        result = readPacketHeader(&packetLength);
        CHECK_RESULT(result);
        
        // Don't need the full packet data, only the first byte
        // to check packet type and window size
        result = mFile->read(readbuffer, 1, 1);
        CHECK_RESULT(result);        
		result = mFile->seek(packetLength-1, SEEK_CUR);
        CHECK_RESULT(result);        

        fmod_tremor_buffer_init(&pb, readbuffer, packetLength);
        thisBlock = fmod_tremor_packet_blocksize(&mInfo, &pb);
        if(thisBlock < 0)
        {
            continue;
        }

        if (lastBlock)
        {            
            pcmOffset += (lastBlock + thisBlock) >> 2;
        }
        
        if(pcmOffset + ((thisBlock + fmod_tremor_info_blocksize(&mInfo, 1))>>2) >= position)
        {
            // wind back this block                     
            pcmOffset -= lastBlock ? (lastBlock + thisBlock) >> 2 : 0;
            mFile->seek(-(packetLength + mHeaderBytes), SEEK_CUR);
            break;
        }
        
        fmod_tremor_buffer_init(&pb, readbuffer, packetLength);
        ret = fmod_tremor_dsp_synthesis(mState, &pb, 0);
        int samples = fmod_tremor_dsp_pcmout(mState, NULL, 0);
        fmod_tremor_dsp_read(mState, samples);
        lastBlock = thisBlock;
    }

    while(pcmOffset < position)
    {
        int target = position - pcmOffset;
        int samples = fmod_tremor_dsp_pcmout(mState, NULL, 0);

        if (samples > target)
        {
            samples = target;
        }
        fmod_tremor_dsp_read(mState, samples);
        pcmOffset += samples;

        if(samples < target)
        {
            result = readPacketHeader(&packetLength);
            CHECK_RESULT(result);        
        
            if (packetLength > MaxPacketSize)
            {
                FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecVorbis::setPositionInternal", "Packet length %d exceeds buffer size of %d.\n", packetLength, MaxPacketSize));
                return FMOD_ERR_INTERNAL;
            }
		    result = mFile->read(readbuffer, 1, packetLength);
            CHECK_RESULT(result);
            
            fmod_tremor_buffer pb;
            fmod_tremor_buffer_init(&pb, readbuffer, packetLength);
            ret = fmod_tremor_dsp_synthesis(mState, &pb, 1);
        }
    }

    return FMOD_OK;
}

#ifndef PLATFORM_PS3_SPU

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecVorbis::openCallback(FMOD_CODEC_STATE *codec, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    CodecVorbis *vorbis = (CodecVorbis *)codec;

    return vorbis->openInternal(usermode, userexinfo);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecVorbis::closeCallback(FMOD_CODEC_STATE *codec)
{
    CodecVorbis *vorbis = (CodecVorbis *)codec;

    return vorbis->closeInternal();
}

#endif // #ifndef PLATFORM_PS3_SPU

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecVorbis::readCallback(FMOD_CODEC_STATE *codec, void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    CodecVorbis *vorbis = (CodecVorbis *)codec;
    
    FMOD_CODEC_WAVEFORMAT* mywaveformat = codec->waveformat;

    return vorbis->readInternal(buffer, sizebytes, bytesread);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecVorbis::setPositionCallback(FMOD_CODEC_STATE *codec, int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    CodecVorbis *vorbis = (CodecVorbis *)codec;

    return vorbis->setPositionInternal(subsound, position, postype);
}

FMOD_RESULT F_CALLBACK CodecVorbis::resetCallback(FMOD_CODEC_STATE *codec)
{
    CodecVorbis *vorbis = (CodecVorbis *)codec;

    return vorbis->resetInternal();
}
}

#endif // #ifdef FMOD_SUPPORT_FSB_VORBIS
