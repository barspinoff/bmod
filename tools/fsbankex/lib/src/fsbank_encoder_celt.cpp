#include "fsbank_encoder_celt.h"
#include "fsbank_misc.h"
#include "fsbank_system.h"
#include "fsbank_logmanager.h"
#include "fmod_autocleanup.h"

namespace FSBANK
{

FSBANK_RESULT Encoder_CELT::init()
{
    FMOD_RESULT fmResult = FMOD_OK;

    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "celt_mode_create", (void **)&mCELTModeCreate);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "celt_mode_destroy", (void **)&mCELTModeDestroy);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "celt_mode_info", (void **)&mCELTModeInfo);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "celt_encoder_create_custom", (void **)&mCELTEncoderCreate);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "celt_encoder_destroy", (void **)&mCELTEncoderDestroy);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "celt_encode", (void **)&mCELTEncode);
    FMOD_ERRCHECK(fmResult);
    fmResult = FMOD_OS_Library_GetProcAddress(mLibHandle, "celt_encoder_ctl", (void **)&mCELTEncoderCtl);
    FMOD_ERRCHECK(fmResult);

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_CELT::encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile)
{
    FSBANK_RESULT   fbResult            = FSBANK_OK;
    int             error               = 0;
    int             bytesperpacket      = 0;
    int             bitrate             = 0;
    CELTEncoder    *celtencoder         = NULL;
    CELTMode       *celtmode            = NULL;
    int             quality             = subSoundSource->quality;
    unsigned int    bitstreamversion    = 0;
    unsigned int    numStreams          = (rawSound->getNumChannels() + 1) / 2; /* A stream can be mono or stereo */
    bool            seamlessLooping     = !(subSoundSource->buildFlags & FSBANK_BUILD_DONTLOOP);

    /*
        Calculate bitrate
    */
    if (quality)
    {
        if (quality < 10)
        {
            quality = 10;
        }

        bitrate = (int)((float)quality * 3.2f);
    }
    else
    {
        bitrate = 128;
    }
    bytesperpacket = (int)(bitrate * 1000 * FMOD_CELT_FRAMESIZESAMPLES / 44100.0f + 4) / 8;

    for (unsigned int streamNum = 0; streamNum < numStreams; streamNum++)
    {
        unsigned int    totalsamplesconsumed = 0;
        unsigned int    frame                = 0;
        unsigned int    chanNum                  = streamNum * 2;
        unsigned int    chansRemaining           = rawSound->getNumChannels() - chanNum;
        unsigned int    chansInStream            = (chansRemaining >= 2) ? 2 : 1;
        char           *deInterleaveStreamBuffer = (char *)FMOD_alloca(FMOD_CELT_FRAMESIZESAMPLES * sizeof(short) * chansInStream);

        struct CELTPACKET
        {
            FMOD::FMOD_CELT_FRAMEHEADER header                  FMOD_PACKED_INTERNAL;      
            unsigned char               compresseddata[1024]    FMOD_PACKED_INTERNAL;  
        } FMOD_PACKED packet;

        FMOD::AutoCleanupFuncArgs<CELTMode *,    CELT_MODE_DESTROY   > autoceltmode   (mCELTModeDestroy);
        FMOD::AutoCleanupFuncArgs<CELTEncoder *, CELT_ENCODER_DESTROY> autoceltencoder(mCELTEncoderDestroy);
        
        /*
            Create appropriate celt mode.
        */
        autoceltmode = celtmode = mCELTModeCreate(FMOD_CELT_RATE, FMOD_CELT_FRAMESIZESAMPLES, &error);
        FSBANK_ERRCHECK(error != CELT_OK ? FSBANK_ERR_ENCODER_INIT : FSBANK_OK);

        mCELTModeInfo(celtmode, CELT_GET_BITSTREAM_VERSION, (celt_int32 *)&bitstreamversion);

        /*
            Initialise CELT encoder
        */
        autoceltencoder = celtencoder = mCELTEncoderCreate(celtmode, chansInStream, &error);
        FSBANK_ERRCHECK(error != CELT_OK ? FSBANK_ERR_ENCODER_INIT : FSBANK_OK);

        error = mCELTEncoderCtl(celtencoder, CELT_SET_VBR(0));    
        FSBANK_ERRCHECK(error != CELT_OK ? FSBANK_ERR_ENCODER : FSBANK_OK);

        /*
            Controls the use of interframe prediction.
            0=Independent frames
            1=Short term interframe prediction allowed
            2=Long term prediction allowed
        */
        error = mCELTEncoderCtl(celtencoder, CELT_SET_PREDICTION(0));
        FSBANK_ERRCHECK(error != CELT_OK ? FSBANK_ERR_ENCODER : FSBANK_OK);

        /*
            0,1,2,3 turns pitch prediction off
        */
        error = mCELTEncoderCtl(celtencoder, CELT_SET_COMPLEXITY(0));
        FSBANK_ERRCHECK(error != CELT_OK ? FSBANK_ERR_ENCODER : FSBANK_OK);

        // Prime the encoder with one frame of data for seamless looping
        if (seamlessLooping && rawSound->getLength() >= getEncodeBlockSize())
        {
            const char *srcDataRewindPoint = (const char *)rawSound->getData() + rawSound->getLengthBytes() - (getEncodeBlockSize() * rawSound->getBytesPerSample());
            int         byteswritten       = 0;
                
            fbResult = deinterleaveToMemory(srcDataRewindPoint, FMOD_CELT_FRAMESIZESAMPLES * sizeof(short) * rawSound->getNumChannels(), rawSound->getFormat(), rawSound->getNumChannels(), deInterleaveStreamBuffer, chanNum, chansInStream);
            FSBANK_ERRCHECK(fbResult);

            byteswritten = mCELTEncode(celtencoder, (celt_int16 *)deInterleaveStreamBuffer, FMOD_CELT_FRAMESIZESAMPLES, packet.compresseddata, bytesperpacket);
            FSBANK_ERRCHECK(byteswritten < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);
        }

        while (totalsamplesconsumed < rawSound->getLength())
        {
            const char *srcDataReadPoint = (const char *)rawSound->getData() + (totalsamplesconsumed * sizeof(short) * rawSound->getNumChannels());
            int         byteswritten     = 0;
            int         bytesconsumed    = 0;

            /*
                De-interleave and encode.
            */
            fbResult = deinterleaveToMemory(srcDataReadPoint, FMOD_CELT_FRAMESIZESAMPLES * sizeof(short) * rawSound->getNumChannels(), rawSound->getFormat(), rawSound->getNumChannels(), deInterleaveStreamBuffer, chanNum, chansInStream);
            FSBANK_ERRCHECK(fbResult);

            byteswritten = mCELTEncode(celtencoder, (celt_int16 *)deInterleaveStreamBuffer, FMOD_CELT_FRAMESIZESAMPLES, packet.compresseddata, bytesperpacket);
            FSBANK_ERRCHECK(byteswritten < 0 ? FSBANK_ERR_ENCODER : FSBANK_OK);

            /*
                Construct header, then write out header and frame.
            */
            packet.header.magic     = FMOD_CELT_MAGIC;
            packet.header.framesize = byteswritten;

            if (rawSound->getNumChannels() > 2)
            {
                fbResult = interleaveToCache((const char *)&packet, packet.header.framesize + sizeof(FMOD::FMOD_CELT_FRAMEHEADER), packet.header.framesize + sizeof(FMOD::FMOD_CELT_FRAMEHEADER), numStreams, cacheFile, streamNum, frame);
                FSBANK_ERRCHECK(fbResult);
            }
            else
            {
                fbResult = cacheFile->writeEncodedData((const char *)&packet, packet.header.framesize + sizeof(FMOD::FMOD_CELT_FRAMEHEADER));
                FSBANK_ERRCHECK(fbResult);
            }

            totalsamplesconsumed    += FMOD_CELT_FRAMESIZESAMPLES;
            frame                   ++;

            FSBANK_ERRCHECK(FSBankSystem::getInstance().getBuildCancel() ? FSBANK_ERR_CANCELLED : FSBANK_OK);
        }
    }

    fbResult = cacheFile->writeChunkData(CacheFile::CHUNK_TYPE_CELTBITSTREAMVERSION, (const char *)&bitstreamversion, sizeof(unsigned int), 1);
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}

};
