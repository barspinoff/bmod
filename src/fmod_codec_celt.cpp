#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_CELT

#include "fmod.h"
#include "fmod_codec_celt.h"
#include "fmod_soundi.h"

#ifdef PLATFORM_PS3_SPU
#include "fmod_common_spu.h"
#include "fmod_spu_printf.h"
#endif

#ifdef PLATFORM_PS3_PPU
#include "fmod_output_ps3.h"
#endif

#include <math.h>

namespace FMOD
{

FMOD_CODEC_DESCRIPTION_EX celtcodec;

#if defined(PLUGIN_EXPORTS) && !defined(PLUGIN_FSB)

#ifdef __cplusplus
extern "C" {
#endif

    /*
        FMODGetCodecDescription is mandantory for every fmod plugin.  This is the symbol the registerplugin function searches for.
        Must be declared with F_API to make it export as stdcall.
    */
    F_DECLSPEC F_DLLEXPORT FMOD_CODEC_DESCRIPTION_EX * F_API FMODGetCodecDescriptionEx()
    {
        return CodecCELT::getDescriptionEx();
    }

#ifdef __cplusplus
}
#endif

#endif  /* PLUGIN_EXPORTS */


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_CODEC_DESCRIPTION_EX *CodecCELT::getDescriptionEx()
{
    FMOD_memset(&celtcodec, 0, sizeof(FMOD_CODEC_DESCRIPTION_EX));

    celtcodec.name        = "FMOD CELT Codec";
    celtcodec.version     = 0x00010100;
    celtcodec.timeunits   = FMOD_TIMEUNIT_PCM;
    celtcodec.open        = &CodecCELT::openCallback;
    celtcodec.close       = &CodecCELT::closeCallback;
    celtcodec.read        = &CodecCELT::readCallback;
    celtcodec.setposition = &CodecCELT::setPositionCallback;
    celtcodec.reset       = &CodecCELT::resetCallback;

    #ifdef FMOD_SUPPORT_MEMORYTRACKER
    celtcodec.getmemoryused = &CodecCELT::getMemoryUsedCallback;
    #endif

    celtcodec.mSize       = sizeof(CodecCELT);

    return &celtcodec;
}

#ifndef PLATFORM_PS3_SPU

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecCELT::openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    /*
        CodecCELT for fsb only
    */

    return FMOD_ERR_FORMAT;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecCELT::closeInternal()
{
    if (mPCMBufferMemory)
    {
        FMOD_Memory_Free(mPCMBufferMemory);
        mPCMBufferMemory = mPCMBuffer = 0;
    }
    
    if (mWaveFormatMemory)
    {
        FMOD_Memory_Free(mWaveFormatMemory);
        mWaveFormatMemory = 0;
    }
    
    if (mDecoderMemMem)
    {
        FMOD_Memory_Free(mDecoderMemMem);
        mDecoderMemMem = mDecoderMem = 0;
    }
    
    if (mMode)
    {
        celt_mode_destroy(mMode);
        mMode = 0;
    }
    return FMOD_OK;
}

#endif // PLATFORM_PS3_SPU

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecCELT::decodeHeader(void *buffer, unsigned int *framesize)
{
    FMOD_CELT_FRAMEHEADER *frameheader = (FMOD_CELT_FRAMEHEADER *)buffer;

	#ifdef PLATFORM_ENDIAN_BIG
    frameheader->magic     = FMOD_SWAPENDIAN_DWORD(frameheader->magic);
    frameheader->framesize = FMOD_SWAPENDIAN_DWORD(frameheader->framesize);
	#endif

    if (frameheader->magic != FMOD_CELT_MAGIC)
    {
        return FMOD_ERR_FORMAT;
    }

    if (framesize)
    {
        *framesize = frameheader->framesize;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecCELT::readInternal(void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    FMOD_RESULT result;
    int error = 0;
    unsigned char *readbuffer;
    unsigned int framesize;
    int stream = 0;
    int numstreams = (waveformat[0].channels + 1)/ 2;

    unsigned char readbuffermemory[1024];

    readbuffer = readbuffermemory;

    *bytesread = 0;

    /*
        Multichannel interleaved.
    */
    do
    {
        unsigned int bytesreadinternal = 0;

        result = mFile->read(readbuffer, sizeof(FMOD_CELT_FRAMEHEADER), 1);
        if (result != FMOD_OK)
        {
            return result;
        }

        /*
            Decode header
        */
        result = decodeHeader(readbuffer, &framesize);
        if (result != FMOD_OK)
        {
            return result;
        }

        /*
            Read in a frame and decode it
        */
        result = mFile->read(readbuffer, framesize, 1);
        if (result != FMOD_OK)
        {
            return result;
        }
 
        if (waveformat[0].channels > 2)
        {
            #ifdef PLATFORM_PS3_PPU
            FMOD_CELT_PCMCTYPE *decodebuffer = OutputPS3::mStreamDecodeBuffer;
            #else
            FMOD_CELT_PCMCTYPE decodebuffer[FMOD_CELT_FRAMESIZESAMPLES * 2];
            #endif

            #ifdef PLATFORM_PS3_PPU
            {
                FMOD_OS_CriticalSection_Enter(OutputPS3::mStreamDecodeCrit);
								
				FMOD_memcpy(OutputPS3::mStreamReadBuffer, readbuffer, framesize);

                /*
                    Signal SPU to do decodeFrame
                */
                sys_event_t  event;
                OutputPS3   *output;

                output = (OutputPS3 *)mSystem->mOutput;

                output->mMpegAddresses[0] = (unsigned int)mDecoder[stream];
                output->mMpegAddresses[1] = (unsigned int)OutputPS3::mStreamReadBuffer;
                output->mMpegAddresses[2] = (unsigned int)decodebuffer;
                output->mMpegAddresses[3] = (unsigned int)framesize;
                output->mMpegAddresses[4] = (stream < waveformat[0].channels / 2) ? 2 : 1;

                #ifdef FMOD_SPURS
                {
                    uint16_t waitmask = 0xffff;

                    /*
                        SPURS TASK
                    */

                    if (output->mSPURSMode == FMOD_PS3_SPURSMODE_TWOTASKS)
                    {
                        /*
                            Wake up SPURS MPEG decode Task
                        */
                        cellSpursEventFlagSet(&output->mMpegEventFlagSPU, 0x01);
                    }
                    else
                    {
                        /*
                            Atomic increment to tell SPU to decode
                        */
                        cellAtomicIncr32((unsigned int *)&output->mStreamAtomic);

                        if (output->mSPURSMode == FMOD_PS3_SPURSMODE_CREATECONTEXT)
                        {
                            /*
                                Wake up SPURS Task
                            */
                            cellSpursEventFlagSet(&output->mMixEventFlagSPU, 0x01);
                        }
                    }

                    /*
                        Wait for message back from SPU to say decode is done.
                    */
                    cellSpursEventFlagWait(&output->mMpegEventFlag, &waitmask, CELL_SPURS_EVENT_FLAG_OR);

                    if (waitmask == 0xffff)
                    {
                        waitmask = 0;
                    }

                    bytesreadinternal = waitmask;
                }
                #elif defined(FMOD_EXTERNAL_JOBSYSTEM)
                bytesreadinternal = output->RunMPEGDecoderJob();
                #else
                {
                    /*
                        SPU THREAD
                    */
                    /*
                        Atomic increment to tell SPU to decode
                    */
                    cellAtomicIncr32((unsigned int *)&output->mStreamAtomic);

                    /*
                        Wake up SPU Thread
                    */
                    if (output->mSPURSMode == FMOD_PS3_SPURSMODE_TWOTASKS)
                    {
                        sys_event_port_send(output->mMpegEventPortSPU, 0, 0, 0);
                    }
                    else
                    {
                        sys_event_port_send(output->mEventPortMixSPU, 0, 0, 0);
                    }

                    /*
                        Wait for message back from SPU to say decode is done, this can return the bytes read
                    */
                    sys_event_queue_receive(output->mMpegEventQueue, &event, SYS_NO_TIMEOUT);

                    bytesreadinternal = event.data3;
                }
                #endif

                FMOD_OS_CriticalSection_Leave(OutputPS3::mStreamDecodeCrit);
            }
            #else
            {
                #ifdef FMOD_CELT_USEINT16
                error = celt_decode(mDecoder[stream], readbuffer, framesize, (signed short *)decodebuffer, FMOD_CELT_FRAMESIZESAMPLES);
                #else
                error = celt_decode_float(mDecoder[stream], readbuffer, framesize, (float *)decodebuffer, FMOD_CELT_FRAMESIZESAMPLES);
                #endif
                if (error != CELT_OK)
                {
                    return FMOD_ERR_INTERNAL;
                }
            }
            #endif
    
            /*
                Interleave into pcm decode buffer
            */
            if (stream < waveformat[0].channels / 2)
            {
                FMOD_CELT_PCMCTYPE *outbuffer = (FMOD_CELT_PCMCTYPE *)buffer + stream * 2;

                for (int i = 0; i < FMOD_CELT_FRAMESIZESAMPLES * 2; i+= 2)
                {
                    outbuffer[0] = decodebuffer[i + 0];
                    outbuffer[1] = decodebuffer[i + 1];

                    outbuffer += waveformat[0].channels;
                }
                SoundI::getBytesFromSamples(FMOD_CELT_FRAMESIZESAMPLES, &bytesreadinternal, 2, FMOD_CELT_PCMFORMAT);
            }
            else
            {
                FMOD_CELT_PCMCTYPE *outbuffer = (FMOD_CELT_PCMCTYPE *)buffer + waveformat[0].channels;

                for (int i = 0; i < FMOD_CELT_FRAMESIZESAMPLES; i++)
                {
                    outbuffer[waveformat[0].channels - 1] = decodebuffer[i];

                    outbuffer += waveformat[0].channels;
                }
                SoundI::getBytesFromSamples(FMOD_CELT_FRAMESIZESAMPLES, &bytesreadinternal, 1, FMOD_CELT_PCMFORMAT);
            }
        }
        else
        {
            #ifdef PLATFORM_PS3_PPU
            {   
                FMOD_OS_CriticalSection_Enter(OutputPS3::mStreamDecodeCrit);
				FMOD_memcpy(OutputPS3::mStreamReadBuffer, readbuffer, framesize);

                /*
                    Signal SPU to do decodeFrame
                */
                sys_event_t  event;
                OutputPS3   *output;

                output = (OutputPS3 *)mSystem->mOutput;

                output->mMpegAddresses[0] = (unsigned int)mDecoder[0];
                output->mMpegAddresses[1] = (unsigned int)OutputPS3::mStreamReadBuffer;
                output->mMpegAddresses[2] = (unsigned int)buffer;
                output->mMpegAddresses[3] = (unsigned int)framesize;
                output->mMpegAddresses[4] = (unsigned int)waveformat[0].channels;

                #ifdef FMOD_SPURS
                {
                    uint16_t waitmask = 0xffff;

                    /*
                        SPURS TASK
                    */

                    if (output->mSPURSMode == FMOD_PS3_SPURSMODE_TWOTASKS)
                    {
                        /*
                            Wake up SPURS MPEG decode Task
                        */
                        cellSpursEventFlagSet(&output->mMpegEventFlagSPU, 0x01);
                    }
                    else
                    {
                        /*
                            Atomic increment to tell SPU to decode
                        */
                        cellAtomicIncr32((unsigned int *)&output->mStreamAtomic);

                        if (output->mSPURSMode == FMOD_PS3_SPURSMODE_CREATECONTEXT)
                        {
                            /*
                                Wake up SPURS Task
                            */
                            cellSpursEventFlagSet(&output->mMixEventFlagSPU, 0x01);
                        }
                    }

                    /*
                        Wait for message back from SPU to say decode is done.
                    */
                    cellSpursEventFlagWait(&output->mMpegEventFlag, &waitmask, CELL_SPURS_EVENT_FLAG_OR);

                    if (waitmask == 0xffff)
                    {
                        waitmask = 0;
                    }

                    bytesreadinternal = waitmask;
                }
                #elif defined(FMOD_EXTERNAL_JOBSYSTEM)
                bytesreadinternal = output->RunMPEGDecoderJob();
                #else
                {
                    /*
                        SPU THREAD
                    */
                    /*
                        Atomic increment to tell SPU to decode
                    */
                    cellAtomicIncr32((unsigned int *)&output->mStreamAtomic);

                    /*
                        Wake up SPU Thread
                    */
                    if (output->mSPURSMode == FMOD_PS3_SPURSMODE_TWOTASKS)
                    {
                        sys_event_port_send(output->mMpegEventPortSPU, 0, 0, 0);
                    }
                    else
                    {
                        sys_event_port_send(output->mEventPortMixSPU, 0, 0, 0);
                    }

                    /*
                        Wait for message back from SPU to say decode is done, this can return the bytes read
                    */
                    sys_event_queue_receive(output->mMpegEventQueue, &event, SYS_NO_TIMEOUT);

                    bytesreadinternal = event.data3;
                }
                #endif

                FMOD_OS_CriticalSection_Leave(OutputPS3::mStreamDecodeCrit);
            }
            #else
            {
                #ifdef FMOD_CELT_USEINT16
                error = celt_decode(mDecoder[0], readbuffer, framesize, (signed short *)buffer, FMOD_CELT_FRAMESIZESAMPLES);
                #else
                error = celt_decode_float(mDecoder[0], readbuffer, framesize, (float *)buffer, FMOD_CELT_FRAMESIZESAMPLES);
                #endif
                if (error != CELT_OK)
                {
                    #ifdef PLATFORM_PS3_SPU
                    SPUprintf("error - celt doecode returned : %d\n");
                    #endif

                    return FMOD_ERR_INTERNAL;
                }
            }
            #endif

            SoundI::getBytesFromSamples(FMOD_CELT_FRAMESIZESAMPLES, &bytesreadinternal, waveformat[0].channels, FMOD_CELT_PCMFORMAT);
        }

        *bytesread += bytesreadinternal;

        stream++;
    }
    while (stream < numstreams);

    return FMOD_OK;	
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecCELT::setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    FMOD_RESULT result;
    unsigned int frame;
    unsigned int excess = 0, excessbytes;
    unsigned int raw = 0;

    FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "CodecCELT::setPositionInternal", "%d\n", position));

    frame = position / FMOD_CELT_FRAMESIZESAMPLES;

    if (position)
    {
        unsigned int framerewind = 1;

        excess = position - (frame * FMOD_CELT_FRAMESIZESAMPLES);

        if (frame < framerewind)
        {
            framerewind = frame;
        }

        frame -= framerewind;
        excess += (FMOD_CELT_FRAMESIZESAMPLES * framerewind);
    }
    else
    {
        excess = 0;
        position = 0;
    }

    if (position  > excess)
    {
        int numframes = waveformat[0].lengthpcm / FMOD_CELT_FRAMESIZESAMPLES;
        int compressedframesize = waveformat[0].lengthbytes / numframes;
        raw = frame * compressedframesize;
    }
    else
    {
        raw = 0;
    }

	raw += mSrcDataOffset;

    if (raw > (unsigned int)mSrcDataOffset + (unsigned int)waveformat[0].lengthbytes)
    {
        raw = mSrcDataOffset;
    }

    result = mFile->seek(raw, SEEK_SET);
    if (result != FMOD_OK)
    {
        return result;
    }

    if (!(mFlags & FMOD_CODEC_FROMFSB))
    {
        mFlags |= FMOD_CODEC_SEEKING;
    }

    #ifdef FMOD_CELT_USEINT16
    excessbytes = excess * sizeof(short) * waveformat[0].channels;
    #else
    excessbytes = excess * sizeof(float) * waveformat[0].channels;
    #endif
    while (excessbytes)
    {
        // If it's a compressed sample this buffer needs to be able to hold a full frame of stereo data.
        // Otherwise it's a stream so size doesn't matter just drain the underlying buffer.
        static const unsigned int TempDecodeBufferSize = FMOD_CELT_FRAMESIZESAMPLES * sizeof(FMOD_CELT_PCMCTYPE) * 2;

        char buff[TempDecodeBufferSize];
        unsigned int read = 0, toread = TempDecodeBufferSize;

        if (toread > excessbytes)
        {
            toread = excessbytes;
        }

        result = Codec::read(buff, toread, &read);
        if (result != FMOD_OK)
        {
            break;
        }

        /*
            During the first read after the seek, decode sometimes fails because the decoder
            hasn't built up state yet, just push on, decoded frames are dropped anyway.
        */
        if (read == 0)
        {
            read = toread;
        }

        if (excessbytes >= read)
        {
            excessbytes -= read;
        }
        else
        {
            excessbytes = 0;
        }

        /*
            If unbuffered, and if the amount left is smaller than the celt frame size dont keep reading, especially if it means going past the EOF.
        */
        if ((!mPCMBuffer || !mPCMBufferLengthBytes) && excessbytes < read)
        {
            excessbytes = 0;
        }
    }
    
    mFlags &= ~FMOD_CODEC_SEEKING;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecCELT::resetInternal()
{
    int count, numstreams;

    numstreams = (waveformat[0].channels + 1)/ 2;
            
    for (count = 0; count < numstreams; count++)
    {
        celt_decoder_init_custom(mDecoder[count], mMode, waveformat[0].channels <= 2 ? waveformat[0].channels : 2, 0);
    }

    return FMOD_OK;
}

#ifndef PLATFORM_PS3_SPU

#ifdef FMOD_SUPPORT_MEMORYTRACKER

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT CodecCELT::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecCELT::openCallback(FMOD_CODEC_STATE *codec, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    CodecCELT *celt = (CodecCELT *)codec;

    return celt->openInternal(usermode, userexinfo);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecCELT::closeCallback(FMOD_CODEC_STATE *codec)
{
    CodecCELT *celt = (CodecCELT *)codec;

    return celt->closeInternal();
}

#endif // PLATFORM_PS3_SPU


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecCELT::readCallback(FMOD_CODEC_STATE *codec, void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    CodecCELT *celt = (CodecCELT *)codec;

    return celt->readInternal(buffer, sizebytes, bytesread);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecCELT::setPositionCallback(FMOD_CODEC_STATE *codec, int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    CodecCELT *celt = (CodecCELT *)codec;

    return celt->setPositionInternal(subsound, position, postype);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecCELT::resetCallback(FMOD_CODEC_STATE *codec)
{
    CodecCELT *celt = (CodecCELT *)codec;

    return celt->resetInternal();
}

#ifndef PLATFORM_PS3_SPU

#ifdef FMOD_SUPPORT_MEMORYTRACKER
/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecCELT::getMemoryUsedCallback(FMOD_CODEC_STATE *codec, MemoryTracker *tracker)
{
    CodecCELT *celt = (CodecCELT *)codec;    

    return celt->getMemoryUsed(tracker);
}
#endif

#endif // PLATFORM_PS3_SPU
}

#endif // FMOD_SUPPORT_CELT
