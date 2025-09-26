#include "fsbank_decoder.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include "fsbank_logmanager.h"
#include "fmod_memory.h"
#include "fmod_soundi.h"
#include <assert.h>
#include <string.h>

namespace FSBANK
{
    
Decoder Decoder::gDecoder;    

Decoder::Decoder()
{
    mSystem         = NULL;
    mInitialised    = false;
}


FSBANK_RESULT Decoder::init()
{
    FMOD_RESULT fmResult = FMOD_OK;
    FMOD::AutoRelease<FMOD::System> autoSystem;

    if (mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INITIALIZED);
    }
    
    fmResult = FMOD::System_Create(&mSystem);
    autoSystem = mSystem;
    FMOD_ERRCHECK(fmResult);

    fmResult = mSystem->setOutput(FMOD_OUTPUTTYPE_NOSOUND_NRT);
    FMOD_ERRCHECK(fmResult);
        
    {
        int                 outputRate      = 0;
        FMOD_SOUND_FORMAT   outputFormat    = FMOD_SOUND_FORMAT_NONE;
        FMOD_DSP_RESAMPLER  resampleMethod  = FMOD_DSP_RESAMPLER_LINEAR;

        fmResult = mSystem->getSoftwareFormat(&outputRate, &outputFormat, NULL, NULL, &resampleMethod, 0);
        FMOD_ERRCHECK(fmResult);
        fmResult = mSystem->setSoftwareFormat(outputRate, outputFormat, 0, FMOD::FMOD_CHANNEL_MAXINPUTCHANNELS, resampleMethod);
        FMOD_ERRCHECK(fmResult);
    }

    fmResult = mSystem->init(0, FMOD_INIT_NORMAL | FMOD_INIT_STREAM_FROM_UPDATE, NULL);
    FMOD_ERRCHECK(fmResult);

    mInitialised = true;
    autoSystem.releasePtr();

    return FSBANK_OK;
}


FSBANK_RESULT Decoder::release()
{
    if (mInitialised)
    {
        mSystem->release();
        mSystem = NULL;

        mInitialised = false;
    }

    return FSBANK_OK;
}


FSBANK_RESULT Decoder::decodeData(const char* const *fileNames, unsigned int numFileNames, RawSound **rawSound)
{
    FMOD_RESULT         fmResult                        = FMOD_OK;
    FMOD::Sound        *sound[MAX_INTERLEAVE_SOUNDS]    = {0};
    RawSound           *localRawSound                   = NULL;
    unsigned int        length                          = 0;
    unsigned int        lengthBytes                     = 0;
    FMOD_SOUND_FORMAT   format                          = FMOD_SOUND_FORMAT_NONE;
    int                 numChannels                     = 0;
    float               sampleRate                      = 0.0f;
    unsigned int        loopStart                       = 0;
    unsigned int        loopEnd                         = 0;
    int                 numSyncPoints                   = 0;
    bool                syncPointsHaveNames             = false;
    RawSound::SyncData *syncPointData                   = NULL;
    char               *pcmData                         = NULL;
    bool                useFileCallbacks                = false; //MGB FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_USEFILECALLBACKS);
    bool                requiresInterleave              = numFileNames > 1;
    FMOD::AutoFree      autoSyncPointData;
    FMOD::AutoFree      autoPCMData;
    FMOD::AutoRelease<FMOD::Sound> autoSound[MAX_INTERLEAVE_SOUNDS];

    LogManager::getInstance().logState(FSBANK_STATE_DECODING);

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }
    
    if (fileNames == NULL || numFileNames == 0 || rawSound == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    if (numFileNames > MAX_INTERLEAVE_SOUNDS)
    {
        LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot interleave more than %d sounds.", MAX_INTERLEAVE_SOUNDS);
    }

    // Get information about each channel (file) in the sub-sound
    for (unsigned int i = 0; i < numFileNames; i++)
    {
        FSBANK_RESULT       fbResult            = FSBANK_OK;
        unsigned int        srcLength           = 0;
        FMOD_SOUND_FORMAT   srcFormat           = FMOD_SOUND_FORMAT_NONE;
        int                 srcNumChannels      = 0;
        float               srcSampleRate       = 0.0f;
        int                 srcNumSyncPoints    = 0;

        fbResult = openSourceFile(fileNames[i], useFileCallbacks, sound[i], autoSound[i]);
        FSBANK_ERRCHECK(fbResult);

        fmResult = sound[i]->getLength(&srcLength, FMOD_TIMEUNIT_PCM);
        FMOD_ERRCHECK(fmResult);

        fmResult = sound[i]->getFormat(NULL, &srcFormat, &srcNumChannels, NULL);
        FMOD_ERRCHECK(fmResult);

        fmResult = sound[i]->getDefaults(&srcSampleRate, NULL, NULL, NULL);
        FMOD_ERRCHECK(fmResult);

        fmResult = sound[i]->getNumSyncPoints(&srcNumSyncPoints);
        FMOD_ERRCHECK(fmResult);
       
        if (srcLength == 0)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Source file has zero length.");
        }

        if (i != 0 && (srcFormat != format || srcSampleRate != sampleRate))
        {
            LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot interleave file, each file that makes up the interleave must have the same decoded format and sample rate.");
        }

        length          = (srcLength > length) ? srcLength : length;
        format          = srcFormat;
        numChannels     = numChannels + srcNumChannels;
        sampleRate      = srcSampleRate;
        numSyncPoints   = numSyncPoints + srcNumSyncPoints;

        FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
    }

    // Disable loop points for interleaved sounds
    if (requiresInterleave)
    {
        loopStart   = 0;
        loopEnd     = length - 1;
    }
    else
    {
        fmResult = sound[0]->getLoopPoints(&loopStart, FMOD_TIMEUNIT_PCM, &loopEnd, FMOD_TIMEUNIT_PCM);
        FMOD_ERRCHECK(fmResult);
    }

    // Glob sync points for each sub-sound channel together
    if (numSyncPoints > 0)
    {
        int             srcNumSyncPoints    = 0;
        unsigned int    currentSyncPoint    = 0;

        autoSyncPointData = syncPointData = (RawSound::SyncData *)FMOD_Memory_Calloc(sizeof(RawSound::SyncData) * numSyncPoints);
        FSBANK_ERRCHECK(syncPointData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        for (unsigned int i = 0; i < numFileNames; i++)
        {
            fmResult = sound[i]->getNumSyncPoints(&srcNumSyncPoints);
            FMOD_ERRCHECK(fmResult);

            for (int j = 0; j < srcNumSyncPoints; j++)
            {
                FMOD_SYNCPOINT *syncPoint = NULL;
                
                fmResult = sound[i]->getSyncPoint(j, &syncPoint);
                FMOD_ERRCHECK(fmResult);

                fmResult = sound[i]->getSyncPointInfo(syncPoint, syncPointData[j].name, sizeof(syncPointData[currentSyncPoint].name), &syncPointData[currentSyncPoint].offset, FMOD_TIMEUNIT_PCM);
                FMOD_ERRCHECK(fmResult);

                if (syncPointsHaveNames == false && FMOD_strlen(syncPointData[currentSyncPoint].name))
                {
                    syncPointsHaveNames = true;
                }

                currentSyncPoint++;

                FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
            }
        }
    }

    // Interleave all sub-sound channels together
    {
        unsigned int    startOffset = 0;
        unsigned int    blockSize   = 0;
        char           *destPtr     = NULL;

        fmResult = FMOD::SoundI::getBytesFromSamples(length, &lengthBytes, numChannels, format);
        FMOD_ERRCHECK(fmResult);

        autoPCMData = pcmData = (char *)FMOD_Memory_Calloc(lengthBytes);
        FSBANK_ERRCHECK(pcmData == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

        fmResult = FMOD::SoundI::getBytesFromSamples(1, &blockSize, numChannels, format);
        FMOD_ERRCHECK(fmResult);

        for (unsigned int i = 0; i < numFileNames; i++)
        {
            const unsigned int  CHUNK_BUFFER_SIZE   = 4096;
            unsigned int        srcBytes            = 0;
            unsigned int        srcBytesLeft        = 0;
            int                 srcNumChannels      = 0;
            unsigned int        srcBlockSize        = 0;
            unsigned int        chunkSize           = CHUNK_BUFFER_SIZE;
            char                chunkBuffer[CHUNK_BUFFER_SIZE];

            fmResult = sound[i]->getLength(&srcBytes, FMOD_TIMEUNIT_PCMBYTES);
            FMOD_ERRCHECK(fmResult);
            
            srcBytesLeft = srcBytes;

            fmResult = sound[i]->getFormat(NULL, &format, &srcNumChannels, NULL);
            FMOD_ERRCHECK(fmResult);

            fmResult = FMOD::SoundI::getBytesFromSamples(1, &srcBlockSize, srcNumChannels, format);
            FMOD_ERRCHECK(fmResult);

            chunkSize  /= srcBlockSize;
            chunkSize  *= srcBlockSize;
            destPtr     = pcmData + startOffset;
            
            while (srcBytesLeft > 0)
            {
                unsigned int    bytesRead   = 0;
                unsigned int    bytesToRead = srcBytesLeft;
                char           *srcPtr      = chunkBuffer;

                if (srcBytesLeft > chunkSize)
                {
                    bytesToRead = chunkSize;
                }
                
                if (numFileNames > 1)
                {
                    fmResult = sound[i]->readData(chunkBuffer, bytesToRead, &bytesRead);
                    FMOD_ERRCHECK(fmResult);

                    assert(bytesToRead == bytesRead);
                    srcPtr = chunkBuffer;

                    while (bytesToRead > 0)
                    {
                        FMOD_memcpy(destPtr, srcPtr, srcBlockSize);

                        bytesToRead -= srcBlockSize;
                        srcPtr      += srcBlockSize;
                        destPtr     += blockSize;
                    }
                }
                else
                {
                    fmResult = sound[i]->readData(destPtr, bytesToRead, &bytesRead);
                    if (fmResult == FMOD_ERR_FILE_EOF)
                    {
                        LOG_WARN(FSBANK_ERR_INVALID_FORMAT, "This source file was truncated.  Length reported %d bytes, length decoded = %d bytes.\n", srcBytes, srcBytes - (srcBytesLeft + bytesRead));
                        srcBytesLeft = bytesRead;
                        fmResult = FMOD_OK;
                    }
                    else
                    {
                        FMOD_ERRCHECK(fmResult);
                    }
                    
                    assert(bytesToRead == bytesRead);
                    destPtr += bytesRead;
                }
                
                srcBytesLeft -= bytesRead;

                FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
            }

            startOffset += srcBlockSize;
        }
    }

    localRawSound = FMOD_Object_Alloc(RawSound);
    FSBANK_ERRCHECK(localRawSound == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    localRawSound->setData(pcmData);
    localRawSound->setLength(length);
    localRawSound->setFormat(format);
    localRawSound->setNumChannels(numChannels);
    localRawSound->setSampleRate(sampleRate);
    localRawSound->setLoopStart(loopStart);
    localRawSound->setLoopEnd(loopEnd);
    localRawSound->setNumSyncPoints(numSyncPoints);
    localRawSound->setSyncPointsHaveNames(syncPointsHaveNames);
    localRawSound->setSyncPoints(syncPointData);

    autoPCMData.releasePtr();
    autoSyncPointData.releasePtr();

    *rawSound = localRawSound;
    return FSBANK_OK;
}


FSBANK_RESULT Decoder::openSourceFile(const char *srcFileName, bool useFileCallbacks, FMOD::Sound* &sound, FMOD::AutoRelease<FMOD::Sound> &autoSound)
{
    FMOD_RESULT fmResult        = FMOD_OK;
    int         numSubSounds    = 0;

    if (srcFileName == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    if (useFileCallbacks)
    {
        // TODO: Call the callback to get a data pointer for the file name, need a callback to close too
    }
    else
    {
        FMOD_MODE mode = FMOD_SOFTWARE | FMOD_ACCURATETIME | FMOD_MPEGSEARCH | FMOD_IGNORETAGS | FMOD_OPENONLY;
        
        if (FSBankSystem::getInstance().isInitFlagSet(FSBANK_INIT_UNICODE))
        {
            mode |= FMOD_UNICODE;
        }

        fmResult = mSystem->createSound(srcFileName, mode, NULL, &sound);
        if (fmResult == FMOD_ERR_TOOMANYCHANNELS)
        {
            // Multichannel compressed files must be decoded as streams
            fmResult = mSystem->createStream(srcFileName, mode, NULL, &sound);
        }
        
        if (fmResult == FMOD_ERR_TOOMANYCHANNELS)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_INVALID_FORMAT, "Cannot decode file, it has more than %d channels.", FMOD::FMOD_CHANNEL_MAXINPUTCHANNELS);
        }
        else if (fmResult == FMOD_ERR_FORMAT)
        {
            FSBANK_ERRCHECK(FSBANK_ERR_INVALID_FORMAT);
        }
        else if (fmResult == FMOD_ERR_FILE_NOTFOUND)
        {
            FSBANK_ERRCHECK(FSBANK_ERR_FILE_NOTFOUND);
        }
        else
        {
            FMOD_ERRCHECK(fmResult);
        }
        
        autoSound = sound;
    }

    fmResult = sound->getNumSubSounds(&numSubSounds);
    FMOD_ERRCHECK(fmResult);

    if (numSubSounds > 0)
    {
        fmResult = sound->getSubSound(0, &sound);
        FMOD_ERRCHECK(fmResult);
    }

    return FSBANK_OK;
}

};
