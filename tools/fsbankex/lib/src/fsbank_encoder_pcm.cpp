#include "fsbank_encoder_pcm.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include "fmod_autocleanup.h"
#include "fmod_dsp_resampler.h"
#include <string.h>

namespace FSBANK
{

FSBANK_RESULT Encoder_PCM::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *, CacheFile *cacheFile)
{
    FSBANK_RESULT fbResult = FSBANK_OK;

    fbResult = cacheFile->writeEncodedData(rawSound->getData(), rawSound->getLengthBytes());
    FSBANK_ERRCHECK(fbResult);

    {
        // Need to leave enough bytes so open-memory-point can overflow
        unsigned int    paddingLengthBytes  = FMOD::FMOD_DSP_RESAMPLER_OVERFLOWLENGTH * sizeof(float) * rawSound->getNumChannels();
        char            padding[1024]       = {0};

        fbResult = cacheFile->writeEncodedData(padding, paddingLengthBytes);
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_PCM_BigEndian::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *, CacheFile *cacheFile)
{
    const unsigned int  CHUNK_SIZE_SAMPLES      = 16 * 1024;
    FSBANK_RESULT       fbResult                = FSBANK_OK;
    unsigned int        encodeBufferSizeBytes   = 0;
    unsigned int        bytesRemaining          = 0;
    const char         *srcDataOffset           = 0;
    char               *encodeBuffer            = NULL;
    FMOD::AutoFree      autoEncodeBuffer;

    encodeBufferSizeBytes   = CHUNK_SIZE_SAMPLES * rawSound->getBytesPerSample();
    bytesRemaining          = rawSound->getLengthBytes();
    srcDataOffset           = (const char *)rawSound->getData();

    autoEncodeBuffer = encodeBuffer = (char*)FMOD_Memory_Alloc(encodeBufferSizeBytes);
    FSBANK_ERRCHECK(encodeBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    while (bytesRemaining)
    {
        unsigned int numBytes = bytesRemaining;

        if (numBytes > encodeBufferSizeBytes)
        {
            numBytes = encodeBufferSizeBytes;
        }

        FMOD_memcpy(encodeBuffer, srcDataOffset, numBytes);

        fbResult = endianSwapData(encodeBuffer, numBytes, rawSound->getFormat());
        FSBANK_ERRCHECK(fbResult);

        fbResult = cacheFile->writeEncodedData(encodeBuffer, numBytes);
        FSBANK_ERRCHECK(fbResult);

        bytesRemaining -= numBytes;
        srcDataOffset += numBytes;

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    {
        // Need to leave enough bytes so open-memory-point can overflow
        unsigned int    paddingLengthBytes  = FMOD::FMOD_DSP_RESAMPLER_OVERFLOWLENGTH * sizeof(float) * rawSound->getNumChannels();
        char            padding[1024]       = {0};

        fbResult = cacheFile->writeEncodedData(padding, paddingLengthBytes);
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}

};
