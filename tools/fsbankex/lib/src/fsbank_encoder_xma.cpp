#include "fsbank_encoder_xma.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include "fmod_autocleanup.h"

namespace FSBANK
{

static const unsigned int   MAX_CHANNELS        = 16;
static const unsigned int   MAX_STREAMS         = MAX_CHANNELS / 2;
static const unsigned long  BLOCK_SIZE_KBYTES   = 32;

FSBANK_RESULT Encoder_XMA::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "FMOD_XMA2InMemoryEncoder", (void **)&mXMA2InMemoryEncode);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "FMOD_XMA2Free", (void **)&mXMA2Free);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_XMA::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{   
    FSBANK_RESULT       fbResult                        = FSBANK_OK;
    HRESULT             enResult                        = S_OK;
    unsigned long       numStreams                      = (rawSound->getNumChannels() + 1) / 2; // A stream can be mono or stereo
    XMAENCODERSTREAM    encoderStream[MAX_STREAMS]      = {0};
    unsigned int        quality                         = subSoundSource->quality;
    unsigned long       flags                           = (subSoundSource->buildFlags & FSBANK_BUILD_FILTERHIGHFREQ) ? 0 : XMAENCODER_NOFILTER;
    char               *encodeBuffer                    = NULL;
    unsigned long       encodeBufferLengthBytes         = 0;
    unsigned long      *seekTable                       = NULL;
    unsigned long       seekTableSizeBytes              = 0;
    FMOD::AutoFree      autoStreamBuffer[MAX_STREAMS];
    FMOD::AutoCleanupFuncArgs<void*, XMA2Free> autoEncodeBuffer(mXMA2Free);
    FMOD::AutoCleanupFuncArgs<void*, XMA2Free> autoSeekTable(mXMA2Free);

    // Quality range 1 to 100 (although 100 has known issues with the XMA encoder)
    quality = (quality >= 100) ? 99 : quality;
    quality = (quality ==   0) ? 60 : quality;      // XMA commandline encoder default

    for (unsigned int streamNum = 0; streamNum < numStreams; streamNum++)
    {
        unsigned int    chanNum                 = streamNum * 2;
        unsigned int    chansRemaining          = rawSound->getNumChannels() - chanNum;
        unsigned int    chansInStream           = (chansRemaining >= 2) ? 2 : 1;
        WAVEFORMATEX   *waveFormat              = (WAVEFORMATEX *)&encoderStream[streamNum].Format;
        unsigned int    streamBufferLengthBytes = (rawSound->getLengthBytes() / rawSound->getNumChannels()) * chansInStream;

        encoderStream[streamNum].pBuffer    = rawSound->getData();
        encoderStream[streamNum].BufferSize = streamBufferLengthBytes;

        // Only de-interleave if we have to, replace encoder stream with deinterleaved stream buffer
        if (numStreams > 1)
        {
            void *streamBuffer = FMOD_Memory_Alloc(streamBufferLengthBytes);

            autoStreamBuffer[streamNum] = streamBuffer;
            FSBANK_ERRCHECK(streamBuffer == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

            fbResult = deinterleaveToMemory(rawSound->getData(), rawSound->getLengthBytes(), rawSound->getFormat(), rawSound->getNumChannels(), streamBuffer, chanNum, chansInStream);
            FSBANK_ERRCHECK(fbResult);

            encoderStream[streamNum].pBuffer = streamBuffer;
        }

        waveFormat->cbSize          = sizeof(WAVEFORMATEX);
        waveFormat->wFormatTag      = WAVE_FORMAT_PCM;
        waveFormat->nSamplesPerSec  = (DWORD)rawSound->getSampleRate();
        waveFormat->nChannels       = (WORD)chansInStream;
        waveFormat->wBitsPerSample  = (WORD)rawSound->getBitsPerSample();
        waveFormat->nBlockAlign     = waveFormat->nChannels * (waveFormat->wBitsPerSample / 8);
        waveFormat->nAvgBytesPerSec = waveFormat->nSamplesPerSec * waveFormat->nBlockAlign;

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    enResult = mXMA2InMemoryEncode(numStreams, encoderStream, quality, flags, BLOCK_SIZE_KBYTES, (void **)&encodeBuffer, &encodeBufferLengthBytes, NULL, NULL, &seekTable, &seekTableSizeBytes);
    autoEncodeBuffer    = encodeBuffer;
    autoSeekTable       = seekTable;
    FSBANK_ERRCHECK(FAILED(enResult) ? FSBANK_ERR_ENCODER : FSBANK_OK);

    fbResult = cacheFile->writeEncodedData(encodeBuffer, encodeBufferLengthBytes);
    FSBANK_ERRCHECK(fbResult);

    {
        unsigned int   *updatedSeekTable            = NULL;
        unsigned int    updatedSeekTableSizeBytes   = seekTableSizeBytes + (3 * sizeof(int));
        unsigned int    seekTableItems              = seekTableSizeBytes / sizeof(int);
        FMOD::AutoFree  autoUpdatedSeekTable;

        autoUpdatedSeekTable = updatedSeekTable = (unsigned int *)FMOD_Memory_Alloc(updatedSeekTableSizeBytes);
        FSBANK_ERRCHECK(updatedSeekTable == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        // Add some extra info to make our encoded seek table look like an XMA1 seektable
        updatedSeekTable[0] = numStreams;
        updatedSeekTable[1] = seekTableItems + 2;
        updatedSeekTable[2] = 0;

        bool littleEndian = (subSoundSource->buildFlags & FSBANK_BUILD_XMASEEKTABLELITTLEENDIAN) != 0;
        if (littleEndian)
        {
            // Encoded seek table is big endian, so endian swap to little
            for (unsigned int item = 0; item < seekTableItems; item++)
            {
                updatedSeekTable[item + 3] = FMOD_SWAPENDIAN_DWORD(seekTable[item]);
            }
        }
        else
        {
            // Hand created seek table entries are little endian, so endian swap to big
            updatedSeekTable[0] = FMOD_SWAPENDIAN_DWORD(updatedSeekTable[0]);
            updatedSeekTable[1] = FMOD_SWAPENDIAN_DWORD(updatedSeekTable[1]);
            updatedSeekTable[2] = FMOD_SWAPENDIAN_DWORD(updatedSeekTable[2]);
            // Copy the big endian seek table unchanged
            FMOD_memcpy(&updatedSeekTable[3], seekTable, seekTableItems * sizeof(int));
        }
        
        fbResult = cacheFile->writeChunkData(CacheFile::CHUNK_TYPE_XMASEEKTABLE, updatedSeekTable, updatedSeekTableSizeBytes, 1);
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}

};
