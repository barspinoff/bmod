#include "fsbank_encoder_vag.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"

namespace FSBANK
{

static const unsigned int ENCODE_CHUNK_SIZE_BYTES = 16;

FSBANK_RESULT Encoder_VAG::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "EncVagInit", (void **)&mVAGInit);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "EncVag", (void **)&mVAGEncode);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_VAG::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult        = FSBANK_OK;
    unsigned int    numChunks       = rawSound->getLength() / getEncodeBlockSize();
    short          *monoBuffer      = (short *)FMOD_alloca(getEncodeBlockSize() * sizeof(short));
    short          *encodeBuffer    = (short *)FMOD_alloca(ENCODE_CHUNK_SIZE_BYTES);

    for (unsigned int chanNum = 0; chanNum < rawSound->getNumChannels(); chanNum++)
    {
        mVAGInit(ENC_VAG_MODE_NORMAL);

        for (unsigned int chunkNum = 0; chunkNum < numChunks; chunkNum++)
        {
            short       mode                = (chunkNum == numChunks - 1) ? ENC_VAG_LOOP_END : ENC_VAG_LOOP_BODY;
            const char *srcDataReadPoint    = (const char *)rawSound->getData() + (chunkNum * getEncodeBlockSize() * rawSound->getBytesPerSample());
            
            fbResult = deinterleaveToMemory(srcDataReadPoint, getEncodeBlockSize() * rawSound->getBytesPerSample(), rawSound->getFormat(), rawSound->getNumChannels(), (char *)monoBuffer, chanNum, 1);
            FSBANK_ERRCHECK(fbResult);

            mVAGEncode(monoBuffer, encodeBuffer, mode);

            if (subSoundSource->buildFlags & FSBANK_BUILD_DONTINTERLEAVE)
            {
                fbResult = cacheFile->writeEncodedData((const char *)encodeBuffer, ENCODE_CHUNK_SIZE_BYTES);
                FSBANK_ERRCHECK(fbResult);
            }
            else
            {
                fbResult = interleaveToCache((const char *)encodeBuffer, ENCODE_CHUNK_SIZE_BYTES, ENCODE_CHUNK_SIZE_BYTES, rawSound->getNumChannels(), cacheFile, chanNum, chunkNum);
                FSBANK_ERRCHECK(fbResult);
            }

            FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
        }
    }

    return FSBANK_OK;
}

};
