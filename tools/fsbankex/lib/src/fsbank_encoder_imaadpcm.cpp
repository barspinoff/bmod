#include "fsbank_encoder_imaadpcm.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include "fmod_autocleanup.h"
#include <assert.h>

namespace FSBANK
{

static const unsigned int INTERLEAVE_SIZE_BYTES = 2;

FSBANK_RESULT Encoder_IMAADPCM::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT       fbResult                = FSBANK_OK;
    BOOL                enResult                = TRUE;
    bool                seamlessLooping         = !(subSoundSource->buildFlags & FSBANK_BUILD_DONTLOOP);
    unsigned int        encodeNumChannels       = 0;
    unsigned int        encodeBlockAlign        = 0;
    unsigned int        destNumBlocks           = 0;
    unsigned int        encodeBufferLengthBytes = 0;
    char               *encodeBuffer            = NULL;
    FMOD::AutoFree      autoEncodeBuffer;
    IMAADPCMWAVEFORMAT  destWaveFormat;
    CImaAdpcmCodec      codec;

    encodeNumChannels = (rawSound->getNumChannels() > 2) ? 1 : rawSound->getNumChannels();
    encodeBlockAlign  = encodeNumChannels * (rawSound->getBitsPerSample() / 8);
    destNumBlocks     = rawSound->getLength() / getEncodeBlockSize();

    // Ensure block alignment has already been enforced
    assert(destNumBlocks * getEncodeBlockSize() == rawSound->getLength());
    
    // Create an APDCM format structure based off the source format
    codec.CreateImaAdpcmFormat((WORD)encodeNumChannels, (DWORD)rawSound->getSampleRate(), (WORD)getEncodeBlockSize(), &destWaveFormat);

    enResult = codec.Initialize(&destWaveFormat, CODEC_MODE_ENCODE_NORMAL, rawSound->getBitsPerSample());
    FSBANK_ERRCHECK(enResult == FALSE ? FSBANK_ERR_ENCODER : FSBANK_OK);

    encodeBufferLengthBytes = destNumBlocks * destWaveFormat.wfx.nBlockAlign;
    autoEncodeBuffer = encodeBuffer = (char *)FMOD_Memory_Alloc(encodeBufferLengthBytes);
    FSBANK_ERRCHECK(encodeBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    // Encode mono or stereo data (simple case)
    if (rawSound->getNumChannels() <= 2)
    {
        // Prime the encoder with the end of the sample data for seamless looping
        if (seamlessLooping)
        {
            const char *srcDataLastBlock = (const char *)rawSound->getData() + ((rawSound->getLength() - getEncodeBlockSize()) * encodeBlockAlign);

            enResult = codec.Convert(srcDataLastBlock, encodeBuffer, 1);
            FSBANK_ERRCHECK(enResult == FALSE ? FSBANK_ERR_ENCODER : FSBANK_OK);
        }

        enResult = codec.Convert(rawSound->getData(), encodeBuffer, destNumBlocks);
        FSBANK_ERRCHECK(enResult == FALSE ? FSBANK_ERR_ENCODER : FSBANK_OK);

        fbResult = cacheFile->writeEncodedData(encodeBuffer, encodeBufferLengthBytes);
        FSBANK_ERRCHECK(fbResult);
    }
    // Encoder cannot do greater than stereo, so manually interleave mono samples
    else
    {
        char *monoBuffer = NULL;
        FMOD::AutoFree autoMonoBuffer;

        autoMonoBuffer = monoBuffer = (char *)FMOD_Memory_Alloc(rawSound->getLength() * encodeBlockAlign);
        FSBANK_ERRCHECK(monoBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        for (unsigned int chanNum = 0; chanNum < rawSound->getNumChannels(); chanNum++)
        {
            fbResult = deinterleaveToMemory(rawSound->getData(), rawSound->getLengthBytes(), rawSound->getFormat(), rawSound->getNumChannels(), monoBuffer, chanNum, 1);
            FSBANK_ERRCHECK(fbResult);

            // Prime the encoder with the end of the sample data for seamless looping
            if (seamlessLooping)
            {
                char *monoBufferLastBlock = monoBuffer + ((rawSound->getLength() - getEncodeBlockSize()) * encodeBlockAlign);

                enResult = codec.Convert(monoBufferLastBlock, encodeBuffer, 1);
                FSBANK_ERRCHECK(enResult == FALSE ? FSBANK_ERR_ENCODER : FSBANK_OK);
            }

            enResult = codec.Convert(monoBuffer, encodeBuffer, destNumBlocks);
            FSBANK_ERRCHECK(enResult == FALSE ? FSBANK_ERR_ENCODER : FSBANK_OK);

            fbResult = interleaveToCache(encodeBuffer, encodeBufferLengthBytes, INTERLEAVE_SIZE_BYTES, rawSound->getNumChannels(), cacheFile, chanNum);
            FSBANK_ERRCHECK(fbResult);

            codec.Reset();

            FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
        }
    }

    return FSBANK_OK;
}

};
