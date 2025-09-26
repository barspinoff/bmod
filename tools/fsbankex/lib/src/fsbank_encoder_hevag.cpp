#include "fsbank_encoder_hevag.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"

namespace FSBANK
{

static const unsigned int ENCODE_CHUNK_SIZE_BYTES = 16;

FSBANK_RESULT Encoder_HEVAG::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "_sceVagConvertInit@4", (void **)&mSceVagConvertInit);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "_sceVagConvert@12", (void **)&mSceVagConvert);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "_sceVagConvertFin@4", (void **)&mSceVagConvertFin);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_HEVAG::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    unsigned int    numChunks       = rawSound->getLength() / getEncodeBlockSize();
    short          *monoBuffer      = (short *)FMOD_alloca(getEncodeBlockSize() * sizeof(short));
    short          *encodeBuffer    = (short *)FMOD_alloca(ENCODE_CHUNK_SIZE_BYTES);
    bool            seamlessLooping = !(subSoundSource->buildFlags & FSBANK_BUILD_DONTLOOP);

    for (unsigned int chanNum = 0; chanNum < rawSound->getNumChannels(); chanNum++)
    {
        mSceVagConvertInit(SCE_VAG_CONVMODE_STD);

        for (unsigned int chunkNum = 0; chunkNum < numChunks; chunkNum++)
        {
            bool        firstChunk          = chunkNum == 0;
            bool        lastChunk           = chunkNum == numChunks - 1;
            short       mode                = (seamlessLooping) ? SCE_VAG_BLKATR_LOOPBODY : SCE_VAG_BLKATR_1SHOT;
            const char *srcDataReadPoint    = (const char *)rawSound->getData() + (chunkNum * getEncodeBlockSize() * rawSound->getBytesPerSample());

            if (firstChunk)
            {
                mode = (seamlessLooping) ? SCE_VAG_BLKATR_LOOPSTART : SCE_VAG_BLKATR_1SHOT;
            }
            else if (lastChunk)
            {
                mode = (seamlessLooping) ? SCE_VAG_BLKATR_LOOPEND : SCE_VAG_BLKATR_1SHOTEND;
            }
            
            fbResult = deinterleaveToMemory(srcDataReadPoint, getEncodeBlockSize() * rawSound->getBytesPerSample(), rawSound->getFormat(), rawSound->getNumChannels(), (char *)monoBuffer, chanNum, 1);
            FSBANK_ERRCHECK(fbResult);

            mSceVagConvert(monoBuffer, encodeBuffer, mode);

            fbResult = interleaveToCache((const char *)encodeBuffer, ENCODE_CHUNK_SIZE_BYTES, ENCODE_CHUNK_SIZE_BYTES, rawSound->getNumChannels(), cacheFile, chanNum, chunkNum);
            FSBANK_ERRCHECK(fbResult);

            if (!seamlessLooping && lastChunk)
            {
                mSceVagConvertFin(encodeBuffer);

                fbResult = interleaveToCache((const char *)encodeBuffer, ENCODE_CHUNK_SIZE_BYTES, ENCODE_CHUNK_SIZE_BYTES, rawSound->getNumChannels(), cacheFile, chanNum, chunkNum + 1);
                FSBANK_ERRCHECK(fbResult);
            }

            FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
        }
    }

    return FSBANK_OK;
}

};
