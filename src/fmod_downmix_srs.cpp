#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_SRSCIRCLESURROUND

#include "fmod_downmix_srs.h"
#include "fmod_memory.h"

//#if defined(PLATFORM_WINDOWS64)
//    #pragma comment(lib, "..\\..\\lib\\SRS_CSEncoder\\csencoder_win64.lib")
//#elif defined(PLATFORM_WINDOWS)
//    #pragma comment(lib, "..\\..\\lib\\SRS_CSEncoder\\csencoder_win32.lib")
//#endif

namespace FMOD
{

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
FMOD_RESULT DownMixCircleSurround::init(unsigned int dspbuffersize, unsigned int rate, FMOD_SPEAKERMODE outputspeakermode, void *extradata)
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "DownMixCircleSurround::init", "dspbuffersize: %d  rate: %d.\n", dspbuffersize, rate));

    mNumInputChannels  = 6;
    mNumOutputChannels = 2;
    
    mEncoder = (CSEncoderChannel *)FMOD_Memory_Calloc(CSEncoderChannelSize());
    if (!mEncoder)
    {
        return FMOD_ERR_MEMORY;
    }
    
    mEncoderState = (CSEncoderState *)FMOD_Memory_Calloc(CSEncoderStateSize());
    if (!mEncoderState)
    {
        return FMOD_ERR_MEMORY;
    }
       
    switch (rate)
    {
        case 44100:
        {
            CSEncoderInit44k(mEncoder, mEncoderState);
            break;
        }
        case 48000:
        {
            CSEncoderInit48k(mEncoder, mEncoderState);
            break;
        }
        case 96000:
        {
            CSEncoderInit96k(mEncoder, mEncoderState);
            break;
        }
        default:
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "DownMixCircleSurround::init", "ERROR.  Output rate must be 44100, 48000 or 96000\n"));
            return FMOD_ERR_OUTPUT_INIT;
        }
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "DownMixCircleSurround::init", "done.\n"));

    return FMOD_OK;
}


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
FMOD_RESULT DownMixCircleSurround::shutdown()
{
    if (mEncoder)
    {
        FMOD_Memory_Free(mEncoder);
        mEncoder = 0;
    }
    
    if (mEncoderState)
    {
        FMOD_Memory_Free(mEncoderState);
        mEncoderState = 0;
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

	[SEE_ALSO]
]
*/
FMOD_RESULT DownMixCircleSurround::encode(float *inbuffer, float *outbuffer, unsigned int numsamples)
{
    unsigned int count;
    float *src = inbuffer;
    float *dest = outbuffer;
    
    for (count = 0; count < numsamples; count++)
    {
        SixPointOneChannel sp1;
        
        sp1.mChannel[kLeft]           = src[0];
        sp1.mChannel[kRight]          = src[1];
        sp1.mChannel[kCenter]         = src[2];
        sp1.mChannel[kSub]            = src[3];
        sp1.mChannel[kLeftSurround]   = src[4];
        sp1.mChannel[kRightSurround]  = src[5];
        sp1.mChannel[kCenterSurround] = 0;
        CSEncoder(&sp1, (StereoChannel *)dest, mEncoder);
        src+=6;
        dest+=2;
    }
    

    return FMOD_OK;
}

}

#endif /* FMOD_SUPPORT_SRSCIRCLESURROUND */
