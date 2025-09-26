#include "fsbank_encoder_xwma.h"
#include "fsbank_misc.h"
#include "fmod_autocleanup.h"
#include "fmod_codec_fsb5.h"

namespace FSBANK
{

FSBANK_RESULT Encoder_XWMA::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "FMOD_XWMAEncoder", (void **)&mXWMAEncoder);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "FMOD_XWMAFree", (void **)&mXWMAFree);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_XWMA::calculateBitrate(unsigned int sampleRate, unsigned int numChannels, unsigned int quality, unsigned int *bitrate)
{
    if (numChannels == 1)
    {
        if (sampleRate == 22050) *bitrate = 20000;
        else if (sampleRate == 32000) *bitrate = 20000;
        else if (sampleRate == 44100)
        {
            if (quality <= 50) *bitrate = 32000;
            else *bitrate = 48000;
        }
    }
    else if (numChannels == 2)
    {
        if (sampleRate == 22050) *bitrate = 32000;
        else if (sampleRate == 32000)
        {
            if (quality <= 50) *bitrate = 32000;
            else *bitrate = 48000;
        }
        else if (sampleRate == 44100)
        {
            if (quality <= 25) *bitrate = 32000;
            else if (quality <= 50) *bitrate = 48000; 
            else if (quality <= 75) *bitrate = 96000;
            else *bitrate = 192000;
        }
        else if (sampleRate == 48000)
        {
            if (quality <= 20) *bitrate = 48000;
            else if (quality <= 40) *bitrate = 64000;
            else if (quality <= 60) *bitrate = 96000;
            else if (quality <= 80) *bitrate = 160000;
            else *bitrate = 192000;
        }
    }
    else if (numChannels == 6)
    {
        if (sampleRate == 44100)
        {
            if (quality <= 50) *bitrate = 96000;
            else *bitrate = 192000;
        }
        else if (sampleRate == 48000)
        {
            if (quality <= 50) *bitrate = 48000;
            else *bitrate = 192000;
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_XWMA::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    unsigned int bitrate = 0;
    FSBANK_RESULT fbResult = calculateBitrate((unsigned int)rawSound->getSampleRate(), rawSound->getNumChannels(), subSoundSource->quality, &bitrate);
    FSBANK_ERRCHECK(fbResult);

    WAVEFORMATEX waveFormat;
    waveFormat.cbSize = sizeof(WAVEFORMATEX);
    waveFormat.wFormatTag = WAVE_FORMAT_PCM;
    waveFormat.nSamplesPerSec = (DWORD)rawSound->getSampleRate();
    waveFormat.nChannels = (WORD)rawSound->getNumChannels();
    waveFormat.wBitsPerSample = (WORD)rawSound->getBitsPerSample();
    waveFormat.nBlockAlign = waveFormat.nChannels * (waveFormat.wBitsPerSample / 8);
    waveFormat.nAvgBytesPerSec = waveFormat.nSamplesPerSec * waveFormat.nBlockAlign;

    char *encodeBuffer = NULL;
    unsigned int encodeBufferSize = 0;
    WAVEFORMATEX *encodeFormat = NULL;
    unsigned int encodeFormatSize = 0;
    unsigned int *decodedBytesTable = NULL;
    unsigned int decodedBytesTableSize = 0;
   
    HRESULT enResult = mXWMAEncoder(rawSound->getData(), rawSound->getLengthBytes(), &waveFormat, bitrate, &encodeBuffer, &encodeBufferSize, &encodeFormat, &encodeFormatSize, &decodedBytesTable, &decodedBytesTableSize);
    FMOD::AutoCleanupFuncArgs<void*, XWMAFree> autoEncodeBuffer(mXWMAFree, encodeBuffer);
    FMOD::AutoCleanupFuncArgs<void*, XWMAFree> autoEncodeFormat(mXWMAFree, encodeFormat);
    FMOD::AutoCleanupFuncArgs<void*, XWMAFree> autoDecodedBytesTable(mXWMAFree, decodedBytesTable);    
    FSBANK_ERRCHECK(FAILED(enResult) ? FSBANK_ERR_ENCODER : FSBANK_OK);

    fbResult = cacheFile->writeEncodedData(encodeBuffer, encodeBufferSize);
    FSBANK_ERRCHECK(fbResult);

    unsigned int decodedBytesTableLength = decodedBytesTableSize / sizeof(unsigned int);

    unsigned formatSize = sizeof(FMOD::FSB_XWMA_FORMAT) - sizeof(unsigned int) + decodedBytesTableSize;
    FMOD::FSB_XWMA_FORMAT *format = (FMOD::FSB_XWMA_FORMAT *)FMOD_Memory_Alloc(formatSize);
    FMOD::AutoFree autoFormat(format);
    FSBANK_ERRCHECK(format == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    format->formatTag = FMOD_SWAPENDIAN_WORD(encodeFormat->wFormatTag);
    format->blockAlign = FMOD_SWAPENDIAN_WORD(encodeFormat->nBlockAlign);
    format->avgBytesPerSecond = FMOD_SWAPENDIAN_DWORD(encodeFormat->nAvgBytesPerSec);
    format->decodedBytesTableLength = FMOD_SWAPENDIAN_DWORD(decodedBytesTableLength);
    for (unsigned int i = 0; i < decodedBytesTableLength; i++)
    {
        format->decodedBytesTable[i] = FMOD_SWAPENDIAN_DWORD(decodedBytesTable[i]);
    }    

    fbResult = cacheFile->writeChunkData(CacheFile::CHUNK_TYPE_XWMAFORMATDATA, format, formatSize, 1);
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}

};
