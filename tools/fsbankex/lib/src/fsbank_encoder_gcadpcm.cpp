#include "fsbank_encoder_gcadpcm.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include "fmod_autocleanup.h"

namespace FSBANK
{

FSBANK_RESULT Encoder_GCADPCM::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "encode", (void **)&mGCADPCMEncode);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "getLoopContext", (void **)&mGCADPCMGetLoopContext);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "getBytesForAdpcmBuffer", (void **)&mGCADPCMGetBytesForADPCMBuffer);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_GCADPCM::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult                = FSBANK_OK;
    unsigned char  *encodeBuffer            = NULL;
    unsigned int    encodeBufferLengthBytes = mGCADPCMGetBytesForADPCMBuffer(rawSound->getLength());
    short          *monoBuffer              = NULL;
    unsigned int    monoBufferLengthBytes   = rawSound->getLength() * sizeof(short);
    GCADPCMInfo    *context                 = NULL;
    FMOD::AutoFree  autoMonoBuffer;
    FMOD::AutoFree  autoEncodeBuffer;
    FMOD::AutoFree  autoContext;

    autoEncodeBuffer = encodeBuffer = (unsigned char *)FMOD_Memory_Alloc(encodeBufferLengthBytes);
    FSBANK_ERRCHECK(encodeBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    autoMonoBuffer = monoBuffer = (short *)FMOD_Memory_Alloc(monoBufferLengthBytes);
    FSBANK_ERRCHECK(monoBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    autoContext = context = (GCADPCMInfo *)FMOD_Memory_Alloc(rawSound->getNumChannels() * sizeof(GCADPCMInfo));
    FSBANK_ERRCHECK(context == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    for (unsigned int chanNum = 0; chanNum < rawSound->getNumChannels(); chanNum++)
    {
        fbResult = deinterleaveToMemory(rawSound->getData(), rawSound->getLengthBytes(), rawSound->getFormat(), rawSound->getNumChannels(), monoBuffer, chanNum, 1);
        FSBANK_ERRCHECK(fbResult);

        mGCADPCMEncode(monoBuffer, encodeBuffer, &context[chanNum], rawSound->getLength());
        mGCADPCMGetLoopContext(encodeBuffer, &context[chanNum], rawSound->getLoopStart());

        if (subSoundSource->buildFlags & FSBANK_BUILD_DONTINTERLEAVE)
        {
            fbResult = cacheFile->writeEncodedData(encodeBuffer, encodeBufferLengthBytes);
            FSBANK_ERRCHECK(fbResult);
        }
        else
        {
            fbResult = interleaveToCache(encodeBuffer, encodeBufferLengthBytes, sizeof(short), rawSound->getNumChannels(), cacheFile, chanNum);
            FSBANK_ERRCHECK(fbResult);
        }

        // Endian swap the context ready for the hardware
        for (unsigned int i = 0; i < sizeof(context[chanNum].coef) / sizeof(short); i++)
        {
            context[chanNum].coef[i]     = FMOD_SWAPENDIAN_WORD(context[chanNum].coef[i]);
        }
        context[chanNum].gain            = FMOD_SWAPENDIAN_WORD(context[chanNum].gain);
        context[chanNum].pred_scale      = FMOD_SWAPENDIAN_WORD(context[chanNum].pred_scale);
        context[chanNum].yn1             = FMOD_SWAPENDIAN_WORD(context[chanNum].yn1);
        context[chanNum].yn2             = FMOD_SWAPENDIAN_WORD(context[chanNum].yn2);
        context[chanNum].loop_pred_scale = FMOD_SWAPENDIAN_WORD(context[chanNum].loop_pred_scale);
        context[chanNum].loop_yn1        = FMOD_SWAPENDIAN_WORD(context[chanNum].loop_yn1);
        context[chanNum].loop_yn2        = FMOD_SWAPENDIAN_WORD(context[chanNum].loop_yn2);

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    fbResult = cacheFile->writeChunkData(CacheFile::CHUNK_TYPE_GCADPCMCONTEXT, (const char *)context, sizeof(GCADPCMInfo), rawSound->getNumChannels());
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}

};
