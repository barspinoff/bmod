#include "fsbank_encoder.h"
#include "fsbank_encoder_celt.h"
#include "fsbank_encoder_imaadpcm.h"
#include "fsbank_encoder_mpeg_layer2.h"
#include "fsbank_encoder_mpeg_layer3.h"
#include "fsbank_encoder_pcm.h"
#include "fsbank_encoder_vorbis.h"
#ifdef PLATFORM_WINDOWS
  #include "fsbank_encoder_xma.h"
  #include "fsbank_encoder_vag.h"
  #include "fsbank_encoder_hevag.h"
  #include "fsbank_encoder_gcadpcm.h"
  #include "fsbank_encoder_at9.h"
  #include "fsbank_encoder_xwma.h"
#endif
#include "fsbank_misc.h"
#include "fsbank_dsp_convert.h"
#include "fsbank_dsp_lowpass.h"
#include "fsbank_dsp_resampler.h"
#include "fsbank_logmanager.h"
#include "fsbank_system.h"
#include "fmod_types.h"
#include "fmod_soundi.h"
#include "fmod_autocleanup.h"
#include "fmod_localcriticalsection.h"
#include <assert.h>
#include <stdio.h>

namespace FSBANK
{
 
FSBANK_RESULT Encoder::aquireEncoder(FSBANK_FORMAT encodeformat, Encoder **encoder)
{
    Encoder *localEncoder = NULL;
    
    if (encoder == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    switch (encodeformat)
    {
        case FSBANK_FORMAT_PCM:             localEncoder = FMOD_Object_Alloc(Encoder_PCM);
                                            break;
        case FSBANK_FORMAT_PCM_BIGENDIAN:   localEncoder = FMOD_Object_Alloc(Encoder_PCM_BigEndian);
                                            break;
        case FSBANK_FORMAT_IMAADPCM:        localEncoder = FMOD_Object_Alloc(Encoder_IMAADPCM);
                                            break;
        case FSBANK_FORMAT_MP2:             localEncoder = FMOD_Object_Alloc(Encoder_MPEG_Layer2);
                                            break;
        case FSBANK_FORMAT_MP3:             localEncoder = FMOD_Object_Alloc(Encoder_MPEG_Layer3);
                                            break;
        case FSBANK_FORMAT_CELT:            localEncoder = FMOD_Object_Alloc(Encoder_CELT);
                                            break;
        case FSBANK_FORMAT_VORBIS:          localEncoder = FMOD_Object_Alloc(Encoder_Vorbis);
                                            break;
#ifdef PLATFORM_WINDOWS // Below only have Windows libs (no source available)
        case FSBANK_FORMAT_XMA:             localEncoder = FMOD_Object_Alloc(Encoder_XMA);
                                            break;
        case FSBANK_FORMAT_XWMA:            localEncoder = FMOD_Object_Alloc(Encoder_XWMA);
                                            break;
#ifdef PLATFORM_32BIT   // Below only have Windows 32bit libs (no source available)
        case FSBANK_FORMAT_VAG:             localEncoder = FMOD_Object_Alloc(Encoder_VAG);
                                            break;
        case FSBANK_FORMAT_HEVAG:           localEncoder = FMOD_Object_Alloc(Encoder_HEVAG);
                                            break;
        case FSBANK_FORMAT_GCADPCM:         localEncoder = FMOD_Object_Alloc(Encoder_GCADPCM);
                                            break;
        case FSBANK_FORMAT_AT9:             localEncoder = FMOD_Object_Alloc(Encoder_AT9);
                                            break;
#endif
#endif
        default:                            return FSBANK_ERR_ENCODER_NOTSUPPORTED;
    }
    
    FSBANK_ERRCHECK(localEncoder == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);    
    FMOD::AutoFree autoLocalEncoder(localEncoder);

    FSBANK_RESULT fbResult = localEncoder->loadLibrary();
    if (fbResult != FSBANK_OK)
    {
        LOG_ERROR_RETURN(FSBANK_ERR_ENCODER_INIT, "Could not find encoder library '%s', please copy it from the %s to the application directory.", localEncoder->getLibraryName(), localEncoder->getLibraryLocation()); 
    }

    fbResult = localEncoder->init();
    if (fbResult != FSBANK_OK)
    {
        LOG_ERROR_RETURN(FSBANK_ERR_ENCODER_INIT, "Could not load required symbols from encoder library '%s'.", localEncoder->getLibraryName()); 
    }

    *encoder = localEncoder;
    autoLocalEncoder.releasePtr();

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::loadLibrary()
{  
    mLibHandle = NULL;
    
    if (getLibraryName() != NULL)
    {
        FMOD_RESULT fmResult = FMOD_OS_Library_Load(getLibraryName(), &mLibHandle);
        FMOD_ERRCHECK(fmResult);
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT Encoder::release()
{
    FMOD_RESULT fmResult = FMOD_OK; 

    if (mLibHandle)
    {
        fmResult = FMOD_OS_Library_Free(mLibHandle);
        FMOD_ERRCHECK(fmResult);
    }
    
    FMOD_Memory_Free(this);
    return FSBANK_OK;
}


FSBANK_RESULT Encoder::encodeData(RawSound *rawSound, SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    FMOD_RESULT     fmResult    = FMOD_OK;

    LogManager::getInstance().logState(FSBANK_STATE_PREPROCESSING);

    if (rawSound == NULL || subSoundSource == NULL || cacheFile == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    if (!getChannelCountSupported(rawSound->getNumChannels()))
    {
        LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot encode file, encoder does not support source files with %d channels.", rawSound->getNumChannels());
    }

    // Resample tools expect PCM8 as signed, so resample before validating the format
    fbResult = validateRateAndLength(rawSound, subSoundSource, cacheFile);
    FSBANK_ERRCHECK(fbResult);

    fbResult = validateFormat(rawSound);
    FSBANK_ERRCHECK(fbResult);

    fbResult = writeCommonCacheInfo(rawSound, subSoundSource, cacheFile);
    FSBANK_ERRCHECK(fbResult);

    LogManager::getInstance().logState(FSBANK_STATE_ENCODING);

    {
        FMOD::LocalCriticalSection encodeCrit(FSBankSystem::getInstance().getEncoderCrit(), !getThreadSafe());

        fbResult = encodeDataInternal(rawSound, subSoundSource, cacheFile);
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::validateFormat(RawSound *rawSound)
{
    FSBANK_RESULT fbResult         = FSBANK_OK;
    unsigned int  supportedFormats = getSupportedFormats();

    // If PCM8, source data is always signed, so if encoder doesn't support signed, in-place flip to unsigned
    if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM8 && !(supportedFormats & CAPS_PCM8_SIGNED) && (supportedFormats & CAPS_PCM8_UNSIGNED))
    {
        fbResult = flipPCM8Sign((char *)rawSound->getData(), rawSound->getLengthBytes());
        FSBANK_ERRCHECK(fbResult);
    }
    // PCM8 -> PCMFLOAT
    else if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM8 && !(supportedFormats & CAPS_PCM8_SIGNED) && (supportedFormats & CAPS_PCMFLOAT))
    {
        fbResult = reformatPCM8toPCMFLOAT(rawSound);
        FSBANK_ERRCHECK(fbResult);
    }
    // PCM16 -> PCMFLOAT
    else if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM16 && !(supportedFormats & CAPS_PCM16) && (supportedFormats & CAPS_PCMFLOAT))
    {
        fbResult = reformatPCM16toPCMFLOAT(rawSound);
        FSBANK_ERRCHECK(fbResult);
    }
    // PCM24 -> PCMFLOAT
    else if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM24 && !(supportedFormats & CAPS_PCM24) && (supportedFormats & CAPS_PCMFLOAT))
    {
        fbResult = reformatPCM24toPCMFLOAT(rawSound);
        FSBANK_ERRCHECK(fbResult);
    }
    // PCM32 -> PCMFLOAT
    else if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM32 && !(supportedFormats & CAPS_PCM32) && (supportedFormats & CAPS_PCMFLOAT))
    {
        fbResult = reformatPCM32toPCMFLOAT(rawSound);
        FSBANK_ERRCHECK(fbResult);
    }
    // If PCM8 isn't supported and PCM16 is then convert
    else if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM8 && !(supportedFormats & CAPS_PCM8_SIGNED) && (supportedFormats & CAPS_PCM16))
    {
        fbResult = reformatPCM8toPCM16(rawSound);
        FSBANK_ERRCHECK(fbResult);
    }
    // If PCM24 isn't supported and PCM16 is then convert
    else if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM24 && !(supportedFormats & CAPS_PCM24) && (supportedFormats & CAPS_PCM16))
    {
        fbResult = reformatPCM24toPCM16(rawSound);
        FSBANK_ERRCHECK(fbResult);
    }
    // If PCM32 isn't supported and PCM16 is then convert
    else if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM32 && !(supportedFormats & CAPS_PCM32) && (supportedFormats & CAPS_PCM16))
    {
        fbResult = reformatPCM32toPCM16(rawSound);
        FSBANK_ERRCHECK(fbResult);
    }
    // If PCMFloat isn't supported and PCM16 is then convert
    else if (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCMFLOAT && !(supportedFormats & CAPS_PCMFLOAT) && (supportedFormats & CAPS_PCM16))
    {
        fbResult = reformatPCMFLOATtoPCM16(rawSound);
        FSBANK_ERRCHECK(fbResult);
    }
    // If any other format, check the encoder supports it
    else if ((rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM8     && !(supportedFormats & CAPS_PCM8_SIGNED)) ||
             (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM16    && !(supportedFormats & CAPS_PCM16))       ||
             (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM24    && !(supportedFormats & CAPS_PCM24))       ||
             (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM32    && !(supportedFormats & CAPS_PCM32))       ||
             (rawSound->getFormat() == FMOD_SOUND_FORMAT_PCMFLOAT && !(supportedFormats & CAPS_PCMFLOAT)))
    {
        LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot encode file, source format (%s) is unsupported.", soundFormatToString(rawSound->getFormat()));
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::validateRateAndLength(RawSound *rawSound, SubSoundSource *subSoundSource, const CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult            = FSBANK_OK;
    unsigned int    resampledLength     = 0;
    unsigned int    blockAlignedLength  = 0;
    float           finalSampleRate     = getClosestSupportedSampleRate(cacheFile->getSampleRate(), rawSound->getNumChannels());

    resampledLength     = (unsigned int)(((FMOD_UINT64)rawSound->getLength() * (FMOD_UINT64)finalSampleRate) / (FMOD_UINT64)rawSound->getSampleRate());
    blockAlignedLength  = resampledLength + (getEncodeBlockSize() - 1);
    blockAlignedLength /= getEncodeBlockSize();
    blockAlignedLength *= getEncodeBlockSize();

    if (resampledLength < getEncodeBlockSize() && !(subSoundSource->buildFlags & FSBANK_BUILD_DONTLOOP))
    {
        LOG_WARN(FSBANK_WARN_CANNOTLOOP, "Source file must be larger than %d samples for seamless looping. Looping disabled.", getEncodeBlockSize());
        subSoundSource->buildFlags |= FSBANK_BUILD_DONTLOOP;
    }

    if (blockAlignedLength != rawSound->getLength())
    {
        FMOD_RESULT     fmResult                = FMOD_OK;
        unsigned int    resampledLengthBytes    = 0;
        unsigned int    blockAlignedLengthBytes = 0;
        unsigned int    originalLengthBytes     = rawSound->getLengthBytes();
        unsigned int    stretchLengthBytes      = 0;
        char           *dataBuffer              = NULL;
        FMOD::AutoFree  autoDataBuffer;

        fmResult = FMOD::SoundI::getBytesFromSamples(resampledLength, &resampledLengthBytes, rawSound->getNumChannels(), rawSound->getFormat());
        FMOD_ERRCHECK(fmResult);
        fmResult = FMOD::SoundI::getBytesFromSamples(blockAlignedLength, &blockAlignedLengthBytes, rawSound->getNumChannels(), rawSound->getFormat());
        FMOD_ERRCHECK(fmResult);

        // If looping is disabled pad with silence, otherwise stretch so sound is gap free
        stretchLengthBytes = (subSoundSource->buildFlags & FSBANK_BUILD_DONTLOOP) ? resampledLengthBytes : blockAlignedLengthBytes;

        autoDataBuffer = dataBuffer = (char *)FMOD_Memory_Calloc(blockAlignedLengthBytes);
        FSBANK_ERRCHECK(dataBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        fbResult = stretchSound(rawSound->getData(), rawSound->getLengthBytes(), rawSound->getFormat(), rawSound->getNumChannels(), rawSound->getSampleRate(), dataBuffer, stretchLengthBytes, true);
        FSBANK_ERRCHECK(fbResult);

        rawSound->setLength(blockAlignedLength);
        rawSound->setData(dataBuffer);
        
        // Shift loop and sync points based on how much the sound has been stretched
        {
            double              stretchFactor   = (double)stretchLengthBytes / (double)originalLengthBytes;
            unsigned int        numSyncPoints   = rawSound->getNumSyncPoints();
            RawSound::SyncData *syncPoints      = (RawSound::SyncData *)rawSound->getSyncPoints();

            rawSound->setLoopStart(rawSound->getLoopStart() ? ((unsigned int)(((double)rawSound->getLoopStart() + 0.5) * stretchFactor)) : 0);
            rawSound->setLoopEnd((unsigned int)(((double)rawSound->getLoopEnd() + 0.5) * stretchFactor));
            
            for (unsigned int i = 0; i < numSyncPoints; i++)
            {
                syncPoints[i].offset = syncPoints[i].offset ? ((unsigned int)(((double)syncPoints[i].offset + 0.5) * stretchFactor)) : 0;
            }
        }

        autoDataBuffer.releasePtr();
    }

    // Set sample rate outside resampling block incase the file is already the correct length due to block align rounding
    rawSound->setSampleRate(finalSampleRate);

    return FSBANK_OK;
}

FSBANK_RESULT Encoder::writeCommonCacheInfo(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    cacheFile->setBuildFormat(subSoundSource->format);
    cacheFile->setBuildFlags(subSoundSource->buildFlags);
    cacheFile->setBuildQuality(subSoundSource->quality);
    cacheFile->setBuildDesiredSampleRate(subSoundSource->desiredSampleRate);
    cacheFile->setBuildPercentOptimizedRate(subSoundSource->percentOptimizedRate);

    cacheFile->setSourceFormat(rawSound->getFormat());
    cacheFile->setEncodedLength(rawSound->getLength());
    cacheFile->setNumChannels(rawSound->getNumChannels());
    cacheFile->setSampleRate(rawSound->getSampleRate());
    cacheFile->setLoopStart(rawSound->getLoopStart());
    cacheFile->setLoopEnd(rawSound->getLoopEnd());

    if (rawSound->getNumSyncPoints())
    {
        FSBANK_RESULT               fbResult            = FSBANK_OK;
        const RawSound::SyncData   *syncPointSrcData    = rawSound->getSyncPoints();
        char                       *syncPointDestData   = NULL;
        unsigned int                syncPointDestSize   = rawSound->getSyncPointsHaveNames() ? sizeof(RawSound::SyncData) : sizeof(RawSound::SyncData_NoName);
        FMOD::AutoFree              autoSyncPointDestData;

        autoSyncPointDestData = syncPointDestData = (char *)FMOD_Memory_Alloc(syncPointDestSize * rawSound->getNumSyncPoints());
        FSBANK_ERRCHECK(syncPointDestData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        for (unsigned int i = 0; i < rawSound->getNumSyncPoints(); i++)
        {
            memcpy(&syncPointDestData[i * syncPointDestSize], &syncPointSrcData[i], syncPointDestSize);
        }
    
        fbResult = cacheFile->writeChunkData(CacheFile::CHUNK_TYPE_SYNCPOINT, syncPointDestData, syncPointDestSize, rawSound->getNumSyncPoints());
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::endianSwapData(void *srcData, unsigned int lengthBytes, FMOD_SOUND_FORMAT srcFormat)
{
    if (srcData == NULL || lengthBytes == 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    switch (srcFormat)
    {
        case FMOD_SOUND_FORMAT_PCM8:
        {
            // Nothing to do, no endian issue
            break;
        }
        case FMOD_SOUND_FORMAT_PCM16:
        {
            short          *srcData16  = (short *)srcData;
            unsigned int    numSamples = lengthBytes / sizeof(short);

            // Ensure the data is what they say it is
            assert(numSamples * 2 == lengthBytes);

            for (unsigned int sample = 0; sample < numSamples; sample++)
            {
                srcData16[sample] = FMOD_SWAPENDIAN_WORD(srcData16[sample]);
            }
            
            break;
        }
        case FMOD_SOUND_FORMAT_PCM32:
        case FMOD_SOUND_FORMAT_PCMFLOAT:
        {
            int            *srcData32  = (int *)srcData;
            unsigned int    numSamples = lengthBytes / sizeof(int);

            // Ensure the data is what they say it is
            assert(numSamples * 4 == lengthBytes);

            for (unsigned int sample = 0; sample < numSamples; sample++)
            {
                srcData32[sample] = FMOD_SWAPENDIAN_DWORD(srcData32[sample]);
            }
            
            break;
        }
        default:
        {
            FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::flipPCM8Sign(char *srcData, unsigned int lengthBytes)
{
    int      numLoops       = lengthBytes / 8;
    char    *currentData    = srcData;

    if (srcData == NULL || lengthBytes == 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    while (numLoops)
    {
        currentData[0] ^= 128;
        currentData[1] ^= 128;
        currentData[2] ^= 128;
        currentData[3] ^= 128;
        currentData[4] ^= 128;
        currentData[5] ^= 128;
        currentData[6] ^= 128;
        currentData[7] ^= 128;
        
        currentData += 8;
        numLoops--;
    }
    
    numLoops = lengthBytes & 7;
    while (numLoops)
    {
        currentData[0] ^= 128;
        
        currentData++;
        numLoops--;
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::reformatPCM8toPCM16(RawSound *rawSound)
{
	unsigned int    newLengthBytes  = rawSound->getLength() * rawSound->getNumChannels() * sizeof(short);
	const char     *srcData         = (const char *)rawSound->getData();
    short          *destData        = NULL;

    destData = (short *)FMOD_Memory_Alloc(newLengthBytes);
    FSBANK_ERRCHECK(destData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

	for (unsigned int i = 0; i < rawSound->getLength() * rawSound->getNumChannels(); i++)
	{
        destData[i] = ((short)srcData[i] << 8);
	}

	rawSound->setFormat(FMOD_SOUND_FORMAT_PCM16);
	rawSound->setData(destData);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::reformatPCM24toPCM16(RawSound *rawSound)
{
	unsigned int        newLengthBytes  = rawSound->getLength() * rawSound->getNumChannels() * sizeof(short);
	const FMOD_INT24   *srcPtr          = (const FMOD_INT24 *)rawSound->getData();
    void               *destData        = NULL;
    short              *destPtr         = NULL;

    destData = destPtr = (short *)FMOD_Memory_Alloc(newLengthBytes);
    FSBANK_ERRCHECK(destPtr == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

	for (unsigned int i = 0; i < rawSound->getLength() * rawSound->getNumChannels(); i++)
	{
        unsigned short dataValue = 0;

        dataValue  = ((unsigned short)srcPtr->val[2] << 8);
        dataValue |= ((unsigned short)srcPtr->val[1]     );

        *destPtr = (signed short)dataValue;
        srcPtr++;
        destPtr++;
	}

	rawSound->setFormat(FMOD_SOUND_FORMAT_PCM16);
	rawSound->setData(destData);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::reformatPCM32toPCM16(RawSound *rawSound)
{
	unsigned int    newLengthBytes  = rawSound->getLength() * rawSound->getNumChannels() * sizeof(short);
	const int      *srcData         = (const int *)rawSound->getData();
    short          *destData        = NULL;

    destData = (short *)FMOD_Memory_Alloc(newLengthBytes);
    FSBANK_ERRCHECK(destData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

	for (unsigned int i = 0; i < rawSound->getLength() * rawSound->getNumChannels(); i++)
	{
        destData[i] = (short)(srcData[i] >> 16);
	}

	rawSound->setFormat(FMOD_SOUND_FORMAT_PCM16);
	rawSound->setData(destData);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::reformatPCMFLOATtoPCM16(RawSound *rawSound)
{
	unsigned int    newLengthBytes  = rawSound->getLength() * rawSound->getNumChannels() * sizeof(short);
	const float    *srcData         = (const float *)rawSound->getData();
    short          *destData        = NULL;

    destData = (short *)FMOD_Memory_Alloc(newLengthBytes);
    FSBANK_ERRCHECK(destData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

	for (unsigned int i = 0; i < rawSound->getLength() * rawSound->getNumChannels(); i++)
	{
        destData[i] = (short)(srcData[i] * 32767.f);
	}

	rawSound->setFormat(FMOD_SOUND_FORMAT_PCM16);
	rawSound->setData(destData);

    return FSBANK_OK;
}

FSBANK_RESULT Encoder::reformatPCM8toPCMFLOAT(RawSound *rawSound)
{
	unsigned int    newLengthBytes  = rawSound->getLength() * rawSound->getNumChannels() * sizeof(float);
	const char     *srcData         = (const char *)rawSound->getData();
    float          *destData        = NULL;

    destData = (float *)FMOD_Memory_Alloc(newLengthBytes);
    FSBANK_ERRCHECK(destData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

	for (unsigned int i = 0; i < rawSound->getLength() * rawSound->getNumChannels(); i++)
	{
        destData[i] = srcData[i] / 128.f;
	}

	rawSound->setFormat(FMOD_SOUND_FORMAT_PCMFLOAT);
	rawSound->setData(destData);

    return FSBANK_OK;
}

FSBANK_RESULT Encoder::reformatPCM16toPCMFLOAT(RawSound *rawSound)
{
	unsigned int    newLengthBytes  = rawSound->getLength() * rawSound->getNumChannels() * sizeof(float);
	const short    *srcData         = (const short *)rawSound->getData();
    float          *destData        = NULL;

    destData = (float *)FMOD_Memory_Alloc(newLengthBytes);
    FSBANK_ERRCHECK(destData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

	for (unsigned int i = 0; i < rawSound->getLength() * rawSound->getNumChannels(); i++)
	{
        destData[i] = srcData[i] / 32768.f;
	}

	rawSound->setFormat(FMOD_SOUND_FORMAT_PCMFLOAT);
	rawSound->setData(destData);

    return FSBANK_OK;
}

FSBANK_RESULT Encoder::reformatPCM24toPCMFLOAT(RawSound *rawSound)
{
	unsigned int    newLengthBytes  = rawSound->getLength() * rawSound->getNumChannels() * sizeof(float);
	const FMOD_INT24 *srcData    = (const FMOD_INT24 *)rawSound->getData();
    float          *destData        = NULL;

    destData = (float *)FMOD_Memory_Alloc(newLengthBytes);
    FSBANK_ERRCHECK(destData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

	for (unsigned int i = 0; i < rawSound->getLength() * rawSound->getNumChannels(); i++)
	{
        int val = (((int)srcData[i].val[2] << 24) >> 8) | ((int)srcData[i].val[1] << 8) | (int)srcData[i].val[0];
        destData[i] = val / 8388608.f;
	}

	rawSound->setFormat(FMOD_SOUND_FORMAT_PCMFLOAT);
	rawSound->setData(destData);

    return FSBANK_OK;
}

FSBANK_RESULT Encoder::reformatPCM32toPCMFLOAT(RawSound *rawSound)
{
	unsigned int    newLengthBytes  = rawSound->getLength() * rawSound->getNumChannels() * sizeof(float);
	const int      *srcData         = (const int *)rawSound->getData();
    float          *destData        = NULL;

    destData = (float *)FMOD_Memory_Alloc(newLengthBytes);
    FSBANK_ERRCHECK(destData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

	for (unsigned int i = 0; i < rawSound->getLength() * rawSound->getNumChannels(); i++)
	{
        destData[i] = srcData[i] / 2147483648.f;
	}

	rawSound->setFormat(FMOD_SOUND_FORMAT_PCMFLOAT);
	rawSound->setData(destData);

    return FSBANK_OK;
}

FSBANK_RESULT Encoder::deinterleaveToMemory(const void *srcData, unsigned int srcLengthBytes, FMOD_SOUND_FORMAT srcFormat, unsigned int srcNumChannels, void *destData, unsigned int desiredChannel, unsigned int desiredNumChannels)
{
    FMOD_RESULT     fmResult        = FMOD_OK;
    const char     *srcPtr          = (const char *)srcData;
    char           *destPtr         = (char *)destData;
    int             srcFormatBits   = 0;
    int             srcFormatBytes  = 0;
    unsigned int    srcLength       = 0;

    if (srcData == NULL || srcLengthBytes == 0 || srcNumChannels == 0 || destData == NULL || desiredChannel > srcNumChannels || desiredNumChannels == 0 || desiredNumChannels > srcNumChannels)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    if (srcNumChannels == desiredNumChannels)
    {
        FMOD_memcpy(destData, srcData, srcLengthBytes);
        return FSBANK_OK;
    }

    fmResult = FMOD::SoundI::getBitsFromFormat(srcFormat, &srcFormatBits);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD::SoundI::getSamplesFromBytes(srcLengthBytes, &srcLength, srcNumChannels, srcFormat);
    FMOD_ERRCHECK(fmResult);

    srcFormatBytes  = srcFormatBits / 8;
    srcPtr         += desiredChannel * srcFormatBytes;

    for (unsigned int sample = 0; sample < srcLength; sample++)
    {
        FMOD_memcpy(destPtr, srcPtr, srcFormatBytes * desiredNumChannels);

        srcPtr  += srcNumChannels * srcFormatBytes;
        destPtr += srcFormatBytes * desiredNumChannels;
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::interleaveToCache(const void *srcData, unsigned int srcLengthBytes, unsigned int interleaveSizeBytes, unsigned int destNumChannels, CacheFile *destCacheFile, unsigned int desiredChannel, unsigned int desiredChunk)
{
    FSBANK_RESULT   fsResult    = FSBANK_OK;
    const char     *srcPtr      = (const char *)srcData;
    unsigned int    numChunks   = 0;
    int             seekOffset  = ((desiredChunk * destNumChannels) + desiredChannel) * interleaveSizeBytes;

    if (srcData == NULL || srcLengthBytes == 0 || interleaveSizeBytes == 0 || destNumChannels == 0 || destCacheFile == NULL || desiredChannel >= destNumChannels)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    numChunks = srcLengthBytes / interleaveSizeBytes;
    for (unsigned int chunk = 0; chunk < numChunks; chunk++)
    {
        fsResult = destCacheFile->writeEncodedData(srcPtr, interleaveSizeBytes, seekOffset);
        FSBANK_ERRCHECK(fsResult);

        srcPtr      += interleaveSizeBytes;
        seekOffset  += destNumChannels * interleaveSizeBytes;
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder::stretchSound(const void *srcData, unsigned int srcLengthBytes, FMOD_SOUND_FORMAT srcFormat, unsigned int srcNumChannels, float srcSampleRate, void *destData, unsigned int destLengthBytes, bool antialiasing)
{
    const unsigned int  overflowSamples         = 8;        // Resampler reads +ve and -ve of the buffer given
    FMOD_RESULT         fmResult                = FMOD_OK;
    FSBANK_RESULT       fbResult                = FSBANK_OK;
    unsigned int        srcLength               = 0;
    unsigned int        destLength              = 0;
    unsigned int        srcOverflowBytes        = 0;
    double              ratio                   = 0.0;
    float               newSampleRate           = 0.0f; 
    float              *resampleOutBuffer       = NULL;
    FMOD::AutoFree      autoResampleOutBuffer;
    DSPConvert          dspConvert;
    DSPResampler        dspResampler;

    if (srcData == NULL || srcLengthBytes == 0 || srcNumChannels == 0 || srcSampleRate == 0.0f || destData == NULL || destLengthBytes == 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    fmResult = FMOD::SoundI::getSamplesFromBytes(srcLengthBytes, &srcLength, srcNumChannels, srcFormat);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD::SoundI::getSamplesFromBytes(destLengthBytes, &destLength, srcNumChannels, srcFormat);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD::SoundI::getBytesFromSamples(overflowSamples, &srcOverflowBytes, srcNumChannels, srcFormat);
    FMOD_ERRCHECK(fmResult);

    ratio           = (double)srcLengthBytes / (double)destLengthBytes;
    newSampleRate   = srcSampleRate / (float)ratio;

    if (ratio == 1.0)
    {
        memcpy(destData, srcData, srcLengthBytes);
        return FSBANK_OK;
    }

    resampleOutBuffer = (float *)FMOD_Memory_Alloc(destLength * srcNumChannels * sizeof(float));
    autoResampleOutBuffer = resampleOutBuffer;
    FSBANK_ERRCHECK(resampleOutBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    if (ratio < 1.0 || !antialiasing)
    {
        char *resampleInBuffer = NULL;
        FMOD::AutoFree autoResampleInBuffer;
        
        resampleInBuffer = (char *)FMOD_Memory_Alloc(srcLengthBytes + (2 * srcOverflowBytes));
        autoResampleInBuffer = resampleInBuffer;
        FSBANK_ERRCHECK(resampleInBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        /*
            Fill the resample input buffer with the source data, pack the start of the resample buffer with the
            end of the source data, and the end of the resample buffer with the start of the source data
        */
        memcpy(resampleInBuffer, (const char *)srcData + (srcLengthBytes - srcOverflowBytes), srcOverflowBytes);
        memcpy(resampleInBuffer + srcOverflowBytes, srcData, srcLengthBytes);
        memcpy(resampleInBuffer + srcOverflowBytes + srcLengthBytes, srcData, srcOverflowBytes);

        fbResult = dspResampler.init(ratio, srcFormat, srcNumChannels);
        FSBANK_ERRCHECK(fbResult);
        fbResult = dspResampler.execute(resampleInBuffer + srcOverflowBytes, resampleOutBuffer, destLength);
        FSBANK_ERRCHECK(fbResult);
    }
    else
    {
        float          *resampleInBuffer    = NULL;
        float           cutoffFrequency     = newSampleRate * 0.5f;
        FMOD::AutoFree  autoResampleInBuffer;
        DSPLowpass      dspLowpass;

        resampleInBuffer = (float *)FMOD_Memory_Alloc((srcLength + (2 * overflowSamples)) * srcNumChannels * sizeof(float));
        autoResampleInBuffer = resampleInBuffer;
        FSBANK_ERRCHECK(resampleInBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        fbResult = dspLowpass.init(cutoffFrequency, srcSampleRate, srcFormat, srcNumChannels);
        FSBANK_ERRCHECK(fbResult);

        /*
            Fill the resample input buffer with the filtered source data, pack the start of the resample
            buffer with the end of the filtered source data, and the end of the resample buffer with the
            start of the filtered source data
        */
        fbResult = dspLowpass.execute((const char *)srcData + (srcLengthBytes - srcOverflowBytes), resampleInBuffer, overflowSamples);
        FSBANK_ERRCHECK(fbResult);
        fbResult = dspLowpass.execute(srcData, resampleInBuffer + (overflowSamples * srcNumChannels), srcLength);
        FSBANK_ERRCHECK(fbResult);
        fbResult = dspLowpass.execute(srcData, resampleInBuffer + ((overflowSamples + srcLength) * srcNumChannels), overflowSamples);
        FSBANK_ERRCHECK(fbResult);

        // Reverse filter the sound to negate filter delay and minimise discontinuities on loop points
        fbResult = dspLowpass.init(cutoffFrequency, srcSampleRate, FMOD_SOUND_FORMAT_PCMFLOAT, srcNumChannels);
        FSBANK_ERRCHECK(fbResult);
        fbResult = dspLowpass.executeReverse(resampleInBuffer, resampleInBuffer, srcLength + (2 * overflowSamples));
        FSBANK_ERRCHECK(fbResult);

        fbResult = dspResampler.init(ratio, FMOD_SOUND_FORMAT_PCMFLOAT, srcNumChannels);
        FSBANK_ERRCHECK(fbResult);
        fbResult = dspResampler.execute(resampleInBuffer + (overflowSamples * srcNumChannels), resampleOutBuffer, destLength);
        FSBANK_ERRCHECK(fbResult);
    }

    fbResult = dspConvert.init(FMOD_SOUND_FORMAT_PCMFLOAT, srcFormat, srcNumChannels);
    FSBANK_ERRCHECK(fbResult);
    fbResult = dspConvert.execute(resampleOutBuffer, destData, destLength);
    FSBANK_ERRCHECK(fbResult);
    
    return FSBANK_OK;
}

};

