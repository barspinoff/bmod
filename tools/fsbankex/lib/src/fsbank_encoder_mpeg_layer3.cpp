#include "fsbank_encoder_mpeg_layer3.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include "fmod_autocleanup.h"
#include <assert.h>
#include <string.h>

namespace FSBANK
{

FSBANK_RESULT Encoder_MPEG_Layer3::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_init", (void **)&mMP3Init);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_set_in_samplerate", (void **)&mMP3SetInSampleRate);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_set_preset", (void **)&mMP3SetPreset);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_set_out_samplerate", (void **)&mMP3SetOutSampleRate);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_set_mode", (void **)&mMP3SetMode);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_set_num_channels", (void **)&mMP3SetNumChannels);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_set_original", (void **)&mMP3SetOriginal);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_set_disable_reservoir", (void **)&mMP3SetDisableReservoir);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_set_VBR", (void **)&mMP3SetVBR);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_init_params", (void **)&mMP3InitParams);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_get_version", (void **)&mMP3GetVersion);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_encode_buffer", (void **)&mMP3EncodeBuffer);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_encode_buffer_interleaved", (void **)&mMP3EncodeBufferInterleaved);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_encode_flush", (void **)&mMP3EncodeFlush);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "lame_close", (void **)&mMP3Close);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_MPEG_Layer3::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    int             enResult        = 0;
    bool            seamlessLooping = !(subSoundSource->buildFlags & FSBANK_BUILD_DONTLOOP);
    unsigned int    bitRate         = 0;
    unsigned int    numStreams      = (rawSound->getNumChannels() & 1) ? rawSound->getNumChannels() : (rawSound->getNumChannels() / 2);
    unsigned int    maxFrameSize    = 0;    // With multichannel frame size is fixed to 16 byte boundaries

    fbResult = calculateBitrate(subSoundSource->quality, rawSound->getSampleRate(), &bitRate);
    FSBANK_ERRCHECK(fbResult);

    for (unsigned int streamNum = 0; streamNum < numStreams; streamNum++)
    {
        lame_global_flags  *config                  = NULL;
        unsigned int        chansInStream           = (rawSound->getNumChannels() & 1) ? 1 : 2;
        unsigned int        chanNum                 = (rawSound->getNumChannels() & 1) ? streamNum : streamNum * 2;
        unsigned int        chunkNum                = 0;
        unsigned int        workBufferLength        = 0;
        unsigned int        workBufferLengthBytes   = 0;
        unsigned int        encodeBufferLengthBytes = 0;
        short              *workBuffer              = NULL;
        unsigned char      *encodeBuffer            = NULL;
        unsigned int        numEncodeChunks         = 0;
        int                 writtenBytes            = 0;
        unsigned int        numFramesToSkip         = 0;
        FMOD::AutoFree      autoWorkBuffer;
        FMOD::AutoFree      autoEncodeBuffer;
        FMOD::AutoCleanupFuncArgs<lame_global_flags *, LAME_CLOSE> autoConfig(mMP3Close);

        autoConfig = config = mMP3Init();
        FSBANK_ERRCHECK(config == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        fbResult = configureEncoder(config, chansInStream, (unsigned int)rawSound->getSampleRate(), bitRate, &workBufferLength, &encodeBufferLengthBytes);
        FSBANK_ERRCHECK(fbResult);

        workBufferLengthBytes   = workBufferLength * chansInStream * sizeof(short); 
        numEncodeChunks         = rawSound->getLength() / workBufferLength;

        // Ensured by block alignment, work buffer length may be a multiple of block alignment (MPEG-2 vs MPEG-1)
        assert(rawSound->getLength() % workBufferLength == 0);

	    autoWorkBuffer = workBuffer = (short *)FMOD_Memory_Alloc(workBufferLengthBytes);
        FSBANK_ERRCHECK(workBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        autoEncodeBuffer = encodeBuffer = (unsigned char *)FMOD_Memory_Alloc(encodeBufferLengthBytes);
        FSBANK_ERRCHECK(encodeBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        // Prime the encoder with two frames of MPEG-1 or four frames of MPEG-2 for seamless looping
        if (seamlessLooping && rawSound->getLength() >= (2 * getEncodeBlockSize()))
        {
            unsigned int rewindNumBuffers = (2 * getEncodeBlockSize()) / workBufferLength;
            
            for (unsigned int i = rewindNumBuffers; i > 0; i--)
            {
                const char *srcDataRewindPoint = (const char *)rawSound->getData() + rawSound->getLengthBytes() - (i * workBufferLength * rawSound->getBytesPerSample());
                
                fbResult = deinterleaveToMemory(srcDataRewindPoint, workBufferLength * rawSound->getBytesPerSample(), rawSound->getFormat(), rawSound->getNumChannels(), (void *)workBuffer, chanNum, chansInStream);
                FSBANK_ERRCHECK(fbResult);

                if (chansInStream == 1)
                {
                    writtenBytes = mMP3EncodeBuffer(config, workBuffer, NULL, workBufferLength, encodeBuffer, 0);
                    FSBANK_ERRCHECK(writtenBytes < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);
                }
                else
                {
                    writtenBytes = mMP3EncodeBufferInterleaved(config, workBuffer, workBufferLength, encodeBuffer, 0);
                    FSBANK_ERRCHECK(writtenBytes < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);
                }
            }
        }

        // Skip first frame unless sound is tiny (encoder output lags behind input, first frame bytes written = 0)
        if (rawSound->getLength() > getEncodeBlockSize())
        {
            numFramesToSkip = 1;
        }

        // Do the bulk of the encoding on the source data
        for (chunkNum = 0; chunkNum < numEncodeChunks; chunkNum++)
        {
            const char *srcDataReadPoint = (const char *)rawSound->getData() + (chunkNum * workBufferLength * rawSound->getBytesPerSample());
            
            fbResult = deinterleaveToMemory(srcDataReadPoint, workBufferLength * rawSound->getBytesPerSample(), rawSound->getFormat(), rawSound->getNumChannels(), (void *)workBuffer, chanNum, chansInStream);
            FSBANK_ERRCHECK(fbResult);

            FMOD_memset(encodeBuffer, 0, encodeBufferLengthBytes);    // Avoid random bytes resembling headers in the padding

            if (chansInStream == 1)
            {
                writtenBytes = mMP3EncodeBuffer(config, workBuffer, NULL, workBufferLength, encodeBuffer, 0);
                FSBANK_ERRCHECK(writtenBytes < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);
            }
            else
            {
                writtenBytes = mMP3EncodeBufferInterleaved(config, workBuffer, workBufferLength, encodeBuffer, 0);
                FSBANK_ERRCHECK(writtenBytes < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);
            }
            
            if (chunkNum >= numFramesToSkip)
            {
                if (rawSound->getNumChannels() > 2)
                {
                    writtenBytes += 15;
                    writtenBytes &= ~15;

                    // Even though we align to 16 byte boundries there is still the possibility that a frame is
                    // a whole 16 bytes larger than the current max, our fixed frame size is largest encountered
                    if ((unsigned int)writtenBytes > maxFrameSize)
                    {
                        // If we get two short frames at the start then a larger frame the interleave step will
                        // have already put the 2nd frame in the wrong place causing a corrupt frame
                        assert(streamNum == 0 && chunkNum - numFramesToSkip < 2);
                        maxFrameSize = writtenBytes;
                    }

                    fbResult = interleaveToCache(encodeBuffer, maxFrameSize, maxFrameSize, numStreams, cacheFile, streamNum, chunkNum - numFramesToSkip);
                    FSBANK_ERRCHECK(fbResult);
                }
                else
                {
                    writtenBytes += 3;
                    writtenBytes &= ~3;

                    fbResult = cacheFile->writeEncodedData(encodeBuffer, writtenBytes);
                    FSBANK_ERRCHECK(fbResult);
                }
            }

            FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
        }

        // Flush the encoder to receive any remaining samples
        writtenBytes = mMP3EncodeFlush(config, encodeBuffer, 0);
        FSBANK_ERRCHECK(writtenBytes < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

        // Only interested in one final frame, anything more is rubbish data
        if (writtenBytes != 0)
        {
            unsigned int frameSize = 0;

            fbResult = decodeFrameSize(encodeBuffer, &frameSize);
            FSBANK_ERRCHECK(fbResult);

            if (rawSound->getNumChannels() > 2)
            {
                frameSize += 15;
                frameSize &= ~15;

                fbResult = interleaveToCache((const char *)encodeBuffer, frameSize, frameSize, numStreams, cacheFile, streamNum, chunkNum - numFramesToSkip);
                FSBANK_ERRCHECK(fbResult);
            }
            else
            {
                frameSize += 3;
                frameSize &= ~3;

                fbResult = cacheFile->writeEncodedData(encodeBuffer, frameSize);
                FSBANK_ERRCHECK(fbResult);
            }
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_MPEG_Layer3::configureEncoder(lame_global_flags *config, unsigned int numChannels, unsigned int sampleRate, unsigned short bitRate, unsigned int *workBufferLength, unsigned int *encodeBufferLengthBytes) const
{
    int         enResult    = 0;
    MPEG_mode   mode        = (numChannels & 1) ? MONO : JOINT_STEREO;    // Output in joint stereo if even count
    
    if (config == NULL || workBufferLength == NULL || encodeBufferLengthBytes == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }

    mMP3SetInSampleRate(config, sampleRate);
    mMP3SetPreset(config, bitRate);
    mMP3SetOutSampleRate(config, sampleRate);
    mMP3SetMode(config, mode);
    mMP3SetNumChannels(config, numChannels);
    mMP3SetOriginal(config, 0);
    mMP3SetDisableReservoir(config, 1);
    mMP3SetVBR(config, vbr_off);

    enResult = mMP3InitParams(config);
    FSBANK_ERRCHECK(enResult < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

    *workBufferLength           = (mMP3GetVersion(config) == 0) ? 576 : 1152;       // Version 0 == MPEG-2
    *encodeBufferLengthBytes    = (unsigned int)(*workBufferLength * 1.25f) + 7200; // Conservative estimate

    return FSBANK_OK;
}

};
