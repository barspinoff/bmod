#include "fsbank_encoder_at9.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include <assert.h>
#include <string.h>

namespace FSBANK
{

FSBANK_RESULT Encoder_AT9::calculateFrameSize(unsigned int quality, unsigned int *frameSize) const
{
    // 36, 48, 60, 72, 84, 96 (kbps mono, x2 for stereo)
    const unsigned int NUM_FRAME_SIZES = 6;
    const unsigned int FRAME_SIZE_TAB[NUM_FRAME_SIZES] = { 24, 32, 40, 48, 56, 64 };

    if (quality == 0)
    {
        *frameSize = 48;
    }
    else if (quality >= 100)
    {
        *frameSize = 64;
    }
    else
    {
        *frameSize = FRAME_SIZE_TAB[quality / 17];
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT Encoder_AT9::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "sceAt9GetHandle", (void **)&mAt9GetHandle);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "sceAt9ReleaseHandle", (void **)&mAt9ReleaseHandle);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "sceAt9EncInit", (void **)&mAt9EncInit);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "sceAt9EncEncode", (void **)&mAt9EncEncode);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "sceAt9EncFlush", (void **)&mAt9EncFlush);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "sceAt9GetCodecInfo", (void **)&mAt9GetCodecInfo);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_AT9::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    unsigned int frameSize = 0;
    FSBANK_RESULT fbResult = calculateFrameSize(subSoundSource->quality, &frameSize);
    FSBANK_ERRCHECK(fbResult);

    unsigned int numStreams = (rawSound->getNumChannels() + 1) / 2; // A stream can be mono or stereo
    unsigned int configDataSize = sizeof(int) + numStreams * SCE_AT9_CONFIG_DATA_SIZE;
    char *configData = (char *)FMOD_alloca(configDataSize);

    for (unsigned int streamNum = 0; streamNum < numStreams; streamNum++)
    {
        unsigned int chanNum = streamNum * 2;
        unsigned int chansRemaining = rawSound->getNumChannels() - chanNum;
        unsigned int chansInStream = (chansRemaining >= 2) ? 2 : 1;
        
        assert((unsigned int)rawSound->getSampleRate() == SCE_AT9_SAMPLING_RATE_48KHZ);
        assert(rawSound->getFormat() == FMOD_SOUND_FORMAT_PCM16);

        HANDLE_ATRAC9 handle = mAt9GetHandle();
        if (handle == NULL)
        {
            return FSBANK_ERR_ENCODER_INIT;
        }

        SceAt9EncInitParam initParams;
        FMOD_memset(&initParams, 0, sizeof(initParams));
        initParams.channels = (chansInStream == 2) ? SCE_AT9_CHANNEL_STEREO : SCE_AT9_CHANNEL_MONO;
        initParams.dualMode = 1; // Always true, even for mono (based on SCE sample code)
        initParams.framesInSuperframe = SCE_AT9_4FRAMES_IN_SUPER_FRAME;
        initParams.samplingRate = SCE_AT9_SAMPLING_RATE_48KHZ;
        initParams.superframeSize = frameSize * initParams.channels * initParams.framesInSuperframe;
        initParams.wlength = SCE_AT9_WORD_LENGTH_16BIT;

        SceAt9EncExtParam extParams;
        FMOD_memset(&extParams, 0, sizeof(extParams));
        extParams.gradMode = SCE_AT9_PARAM_UNSET;
        extParams.isband = SCE_AT9_PARAM_UNSET;
        extParams.nbands = SCE_AT9_PARAM_UNSET;

        int enResult = mAt9EncInit(handle, &initParams, &extParams);
        if (enResult != SCE_AT9_SUCCESS)
        {
            return FSBANK_ERR_ENCODER_INIT;
        }

        *((unsigned int*)configData) = initParams.superframeSize;

        void *pcmBuffer = FMOD_alloca(getEncodeBlockSize() * rawSound->getBytesPerSample());
        void *encBuffer = FMOD_alloca(SCE_AT9_MAX_SUPER_FRAME_SIZE);

        unsigned int chunkNum = 0;
        unsigned int numChunks = rawSound->getLength() / getEncodeBlockSize();
        while (chunkNum < numChunks)
        {
            const char *srcDataReadPoint = (const char *)rawSound->getData() + (chunkNum * getEncodeBlockSize() * rawSound->getBytesPerSample());

            fbResult = deinterleaveToMemory(srcDataReadPoint, getEncodeBlockSize() * rawSound->getBytesPerSample(), rawSound->getFormat(), rawSound->getNumChannels(), pcmBuffer, chanNum, chansInStream);
            FSBANK_ERRCHECK(fbResult);

            int bytesWritten = 0;
            enResult = mAt9EncEncode(handle, pcmBuffer, getEncodeBlockSize(), (unsigned char *)encBuffer, &bytesWritten);
            if (enResult != SCE_AT9_SUCCESS)
            {
                return FSBANK_ERR_ENCODER;
            }

            fbResult = interleaveToCache(encBuffer, bytesWritten, bytesWritten, numStreams, cacheFile, streamNum, chunkNum);
            FSBANK_ERRCHECK(fbResult);
            assert(bytesWritten == initParams.superframeSize);

            chunkNum++;

            FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
        }

        int endFlag = 0;
        while (endFlag == 0)
        {
            int bytesWritten = 0;
            enResult = mAt9EncFlush(handle, (unsigned char *)encBuffer, &bytesWritten, &endFlag);
            if (enResult != SCE_AT9_SUCCESS)
            {
                return FSBANK_ERR_ENCODER;
            }

            // Last flush doesn't write any bytes
            if (bytesWritten)
            {
                fbResult = interleaveToCache(encBuffer, bytesWritten, bytesWritten, numStreams, cacheFile, streamNum, chunkNum);
                FSBANK_ERRCHECK(fbResult);
                assert(bytesWritten == initParams.superframeSize);

                chunkNum++;
            }

            FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
        }

        SceAt9CodecInfo codecInfo;
        enResult = mAt9GetCodecInfo(handle, &codecInfo);
        if (enResult != SCE_AT9_SUCCESS)
        {
            return FSBANK_ERR_ENCODER;
        }

        FMOD_memcpy(&configData[sizeof(int) + streamNum * SCE_AT9_CONFIG_DATA_SIZE], codecInfo.configData, SCE_AT9_CONFIG_DATA_SIZE);

        mAt9ReleaseHandle(handle);
    }

    fbResult = cacheFile->writeChunkData(CacheFile::CHUNK_TYPE_AT9CONFIGDATA, configData, configDataSize, 1);
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}

};
