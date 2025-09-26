#include "fsbank_encoder_mpeg_layer2.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include "fmod_autocleanup.h"
#include <assert.h>
#include <string.h>

namespace FSBANK
{

FSBANK_RESULT Encoder_MPEG_Layer2::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_init", (void **)&mMP2Init);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_set_mode", (void **)&mMP2SetMode);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_set_version", (void **)&mMP2SetVersion);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_set_num_channels", (void **)&mMP2SetNumChannels);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_set_in_samplerate", (void **)&mMP2SetInSampleRate);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_set_out_samplerate", (void **)&mMP2SetOutSampleRate);
    FMOD_ERRCHECK(fmResult);    
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_set_bitrate", (void **)&mMP2SetBitrate);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_init_params", (void **)&mMP2InitParams);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_get_framelength", (void **)&mMP2GetFrameLength);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_encode_buffer_interleaved", (void **)&mMP2Encode);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "twolame_close", (void **)&mMP2Close);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_MPEG_Layer2::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult                = FSBANK_OK;
    int             enResult                = 0;
    bool            seamlessLooping         = !(subSoundSource->buildFlags & FSBANK_BUILD_DONTLOOP);
    unsigned int    bitRate                 = 0;
    unsigned int    numStreams              = (rawSound->getNumChannels() & 1) ? rawSound->getNumChannels() : (rawSound->getNumChannels() / 2);
    unsigned int    maxFrameSize            = 0;    // With multichannel frame size is fixed to 16 byte boundaries
    unsigned int    workBufferLength        = getEncodeBlockSize();
    unsigned int    workBufferLengthBytes   = 0;
    short          *workBuffer              = NULL;
    bool            requiresInterleave      = rawSound->getNumChannels() > 2;
    unsigned int    numEncodeChunks         = rawSound->getLength() / workBufferLength;
    FMOD::AutoFree  autoWorkBuffer;

    fbResult = calculateBitrate(subSoundSource->quality, rawSound->getSampleRate(), &bitRate);
    FSBANK_ERRCHECK(fbResult);

    workBufferLengthBytes = workBufferLength * 2 * sizeof(short); // Enough bytes for stereo input
    autoWorkBuffer = workBuffer = (short *)FMOD_Memory_Calloc(workBufferLengthBytes);
    FSBANK_ERRCHECK(workBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    for (unsigned int streamNum = 0; streamNum < numStreams; streamNum++)
    {
        twolame_options    *encodeOptions           = NULL;
        unsigned int        chansInStream           = (rawSound->getNumChannels() & 1) ? 1 : 2;
        unsigned int        chanNum                 = (rawSound->getNumChannels() & 1) ? streamNum : streamNum * 2;
        unsigned int        encodeBufferLengthBytes = 0;
        unsigned char      *encodeBuffer            = NULL;
        FMOD::AutoFree autoEncodeBuffer;
        FMOD::AutoCleanupFuncArgs<twolame_options **, TWOLAME_CLOSE> autoEncodeOptions(mMP2Close); 

        encodeOptions = mMP2Init();
        autoEncodeOptions = &encodeOptions;
        FSBANK_ERRCHECK(encodeOptions == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        enResult = mMP2SetMode(encodeOptions, (chansInStream & 1) ? TWOLAME_MONO : TWOLAME_JOINT_STEREO);
        FSBANK_ERRCHECK(enResult != 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

        enResult = mMP2SetVersion(encodeOptions, (rawSound->getSampleRate() < 32000.0f) ? TWOLAME_MPEG2 : TWOLAME_MPEG1);
        FSBANK_ERRCHECK(enResult != 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

        enResult = mMP2SetNumChannels(encodeOptions, (int)chansInStream);
        FSBANK_ERRCHECK(enResult != 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

        enResult = mMP2SetInSampleRate(encodeOptions, (int)rawSound->getSampleRate());
        FSBANK_ERRCHECK(enResult != 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

        enResult = mMP2SetOutSampleRate(encodeOptions, (int)rawSound->getSampleRate());
        FSBANK_ERRCHECK(enResult != 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);        

        enResult = mMP2SetBitrate(encodeOptions, (int)bitRate);
        FSBANK_ERRCHECK(enResult != 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

        enResult = mMP2InitParams(encodeOptions);
        FSBANK_ERRCHECK(enResult != 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

        encodeBufferLengthBytes = mMP2GetFrameLength(encodeOptions) + 16;   // Add room for padding
        autoEncodeBuffer = encodeBuffer = (unsigned char *)FMOD_Memory_Calloc(encodeBufferLengthBytes);
        FSBANK_ERRCHECK(encodeBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        // Prime the encoder with one frame for seamless looping
        if (seamlessLooping)
        {
            const char *srcDataLastBlock    = (const char *)rawSound->getData() + ((rawSound->getLength() - workBufferLength) * rawSound->getBytesPerSample());
            int         writtenBytes        = 0;
            
            fbResult = deinterleaveToMemory(srcDataLastBlock, workBufferLength * rawSound->getBytesPerSample(), rawSound->getFormat(), rawSound->getNumChannels(), workBuffer, chanNum, chansInStream);
            FSBANK_ERRCHECK(fbResult);

            writtenBytes = mMP2Encode(encodeOptions, workBuffer, workBufferLength, encodeBuffer, encodeBufferLengthBytes);
            FSBANK_ERRCHECK(writtenBytes < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);
        }

        // Do the bulk of the encoding on the source data
        for (unsigned int chunkNum = 0; chunkNum < numEncodeChunks; chunkNum++)
        {
            const char *srcDataReadPoint    = (const char *)rawSound->getData() + (chunkNum * workBufferLength * rawSound->getBytesPerSample());
            int         writtenBytes        = 0;
            
            fbResult = deinterleaveToMemory(srcDataReadPoint, workBufferLength * rawSound->getBytesPerSample(), rawSound->getFormat(), rawSound->getNumChannels(), workBuffer, chanNum, chansInStream);
            FSBANK_ERRCHECK(fbResult);

            FMOD_memset(encodeBuffer, 0, encodeBufferLengthBytes);    // Avoid random bytes resembling headers in the padding

            writtenBytes = mMP2Encode(encodeOptions, workBuffer, workBufferLength, encodeBuffer, encodeBufferLengthBytes);
            FSBANK_ERRCHECK(writtenBytes < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

            if (requiresInterleave)
            {
                writtenBytes += 15;
                writtenBytes &= ~15;

                // Even though we align to 16 byte boundries there is still the possibility that a frame is
                // a whole 16 bytes larger than the current max, our fixed frame size is largest encountered
                if (writtenBytes > (int)maxFrameSize)
                {
                    // If we get two short frames at the start then a larger frame the interleave step will
                    // have already put the 2nd frame in the wrong place causing a corrupt frame
                    assert(streamNum == 0 && chunkNum < 2);
                    maxFrameSize = writtenBytes;
                }

                fbResult = interleaveToCache(encodeBuffer, maxFrameSize, maxFrameSize, numStreams, cacheFile, streamNum, chunkNum);
                FSBANK_ERRCHECK(fbResult);
            }
            else
            {
                fbResult = cacheFile->writeEncodedData(encodeBuffer, writtenBytes);
                FSBANK_ERRCHECK(fbResult);
            }

            FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
        }
    }

    return FSBANK_OK;
}

};
