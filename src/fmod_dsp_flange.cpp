#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_FLANGE

#include "fmod.h"
#include "fmod_dspi.h"
#include "fmod_dsp_flange.h"

#ifdef PLATFORM_PS3_SPU
#include "fmod_systemi_spu.h"
#else
#include "fmod_systemi.h"
#endif

#include <stdio.h>

#ifdef PLATFORM_PS3
extern unsigned int _binary_spu_fmod_dsp_flange_pic_start[];
#endif

namespace FMOD
{

FMOD_DSP_DESCRIPTION_EX dspflange;

#ifdef PLUGIN_EXPORTS

#ifdef __cplusplus
extern "C" {
#endif

    /*
        FMODGetDSPDescription is mandantory for every fmod plugin.  This is the symbol the registerplugin function searches for.
        Must be declared with F_API to make it export as stdcall.
    */
    F_DECLSPEC F_DLLEXPORT FMOD_DSP_DESCRIPTION_EX * F_API FMODGetDSPDescriptionEx()
    {
        return DSPFlange::getDescriptionEx();
    }

#ifdef __cplusplus
}
#endif

#endif  /* PLUGIN_EXPORTS */

#ifndef PLATFORM_PS3_SPU

FMOD_DSP_PARAMETERDESC dspflange_param[4] =
{
    { 0.0f,     1.0f, 0.45f, "Drymix",   "%",     "Volume of original signal to pass to output.  0.0 to 1.0. Default = 0.45." },
    { 0.0f,     1.0f, 0.55f, "Wetmix",   "%",     "Volume of flange signal to pass to output.  0.0 to 1.0. Default = 0.55." },
    { 0.01f,    1.0f, 1.00f, "Depth",    "",      "Flange depth.  0.01 to 1.0.  Default = 1.0." },
    { 0.0f,    20.0f, 0.10f, "Rate",     "hz",    "Flange speed in hz.  0.0 to 20.0.  Default = 0.1." }
};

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
FMOD_DSP_DESCRIPTION_EX *DSPFlange::getDescriptionEx()
{
#ifndef PLATFORM_PS3_SPU
    FMOD_memset(&dspflange, 0, sizeof(FMOD_DSP_DESCRIPTION_EX));

    FMOD_strcpy(dspflange.name, "FMOD Flange");
    dspflange.version       = 0x00010100;
    dspflange.create        = DSPFlange::createCallback;
    dspflange.release       = DSPFlange::releaseCallback;
    dspflange.reset         = DSPFlange::resetCallback;

    #ifdef PLATFORM_PS3
    dspflange.read          = (FMOD_DSP_READCALLBACK)_binary_spu_fmod_dsp_flange_pic_start;    /* SPU PIC entry address */
    #else
    dspflange.read          = DSPFlange::readCallback;
    #endif

    dspflange.numparameters = sizeof(dspflange_param) / sizeof(dspflange_param[0]);
    dspflange.paramdesc     = dspflange_param;
    dspflange.setparameter  = DSPFlange::setParameterCallback;
    dspflange.getparameter  = DSPFlange::getParameterCallback;
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    dspflange.getmemoryused = &DSPFlange::getMemoryUsedCallback;
#endif

    dspflange.mType         = FMOD_DSP_TYPE_FLANGE;
    dspflange.mCategory     = FMOD_DSP_CATEGORY_FILTER;
    dspflange.mSize         = sizeof(DSPFlange);
#else
    dspflange.read          = DSPFlange::readCallback;                  /* We only care about read function on SPU */
#endif
    return &dspflange;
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
FMOD_RESULT DSPFlange::createInternal()
{
    FMOD_RESULT  result;
    int          channels, count;
    unsigned int blocksize;
    float delay;

    init();
    
#ifdef DSP_FLANGE_USECOSTAB
    {
        int count;

        for (count = 0; count < DSP_FLANGE_COSTABSIZE; count++)
        {
            mCosTab[count] = (float)FMOD_COS(FMOD_PI_2 * (float)count / (float)DSP_FLANGE_COSTABSIZE);
        }
    }
#endif

    result = mSystem->getSoftwareFormat(&mOutputRate, 0, &channels, 0, 0, 0);
    if (result != FMOD_OK)
    {
        return result;
    }
    mSystem->getDSPBufferSize(&blocksize, 0);

    mFlangeBufferLength = (int)((float)mOutputRate * DSP_FLANGE_MAXDELAY) / 1000;
    mFlangeBufferLength /= blocksize;
    mFlangeBufferLength++;
    if (mFlangeBufferLength < 2)
    {
        mFlangeBufferLength = 2;
    }
    mFlangeBufferLength *= blocksize;
    
    mFlangeBufferLengthBytes = mFlangeBufferLength * channels;
   
    #ifdef FLANGE_USEFLOAT
    mFlangeBufferLengthBytes *= sizeof(float);
    #else
    mFlangeBufferLengthBytes *= sizeof(short);
    #endif
    
    #if !defined(PLATFORM_PS3) && !defined(PLATFORM_WINDOWS_PS3MODE)
    mFlangeBufferMem = FMOD_Memory_Calloc(mFlangeBufferLengthBytes+16);
    if (!mFlangeBufferMem)
    {
        return FMOD_ERR_MEMORY;
    }
    #else
    if (mFlangeBufferLengthBytes > 32768)
    {
        return FMOD_ERR_INTERNAL; // Memory for PS3 is hardcoded to 32768 bytes as part of this class
    }
    #endif

    #ifdef FLANGE_USEFLOAT
    mFlangeBuffer = (float *)(FMOD_UINT_NATIVE(mFlangeBufferMem) + 15 & ~15);
    #else
    mFlangeBuffer = (signed short *)(FMOD_UINT_NATIVE(mFlangeBufferMem) + 15 & ~15);
    #endif
    
    mFlangeTick = 0;
   
    for (count = 0; count < mDescription.numparameters; count++)
    {      
        result = setParameter(count, mDescription.paramdesc[count].defaultval);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    /*
        Do a forced update here to make sure everything is calculated correctly first.
    */
    mDepth  = mDepthUpdate;
    mDryMix = mDryMixUpdate;
    mWetMix = mWetMixUpdate;
    mRateHz = mRateHzUpdate;

    delay = mDepth * DSP_FLANGE_MAXDELAY;
    mDepthSamples = mOutputRate * delay / 1000.0f;
    mDepthSamples *= (mDepth * 0.5f);
    if (mDepthSamples < 4)
    {
        mDepthSamples = 4;
    }

    resetInternal();

    mFlangeSpeed = mRateHz / (float)mOutputRate;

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
FMOD_RESULT DSPFlange::releaseInternal()
{
    #if !defined(PLATFORM_PS3) && !defined(PLATFORM_WINDOWS_PS3MODE)
    if (mFlangeBufferMem)
    {
        FMOD_Memory_Free(mFlangeBufferMem);
        mFlangeBufferMem = mFlangeBuffer = 0;
    }
    #endif

    return FMOD_OK;
}

#endif //!PLATFORM_PS3_SPU


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]
    FMOD_OK

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPFlange::resetInternal()
{
    mFlangeTick = 0;
    mFlangeBufferPosition = 0;

    if (mFlangeBuffer)
    {
        FMOD_memset(mFlangeBuffer, 0, mFlangeBufferLengthBytes);
    }
    
    mDryMix  = mDryMixUpdate;
    mWetMix  = mWetMixUpdate;
    mDepth   = mDepthUpdate;
    mRateHz  = mRateHzUpdate;
    mDepthSamplesCurrent = mDepthSamples;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]
    FMOD_OK

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPFlange::readInternal(float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{   
    unsigned int length_remaining;
    float        flangebufferlength = (float)mFlangeBufferLength;

    #ifdef PLATFORM_PS3_SPU
    signed short *mram = mFlangeBuffer;
    /*
        Set mFlangeBuffer to SPU address. mFlangeBufferMem is already 16 byte aligned.
    */
    mFlangeBuffer = mFlangeBufferMem;
    #endif

    if (!inbuffer)
    {
        #ifdef PLATFORM_PS3_SPU
        mFlangeBuffer = mram;   /* Set back to MRAM address */
        #endif

        return FMOD_OK;
    }
	
	if (!(speakermask & ((1 << inchannels)-1))) /*No speaker channels are active, copy in buffer to out buffer and skip the DSP*/
	{
		FMOD_memcpy(outbuffer, inbuffer, sizeof(float)*length*inchannels);

        #ifdef PLATFORM_PS3_SPU
        mFlangeBuffer = mram;   /* Set back to MRAM address */
        #endif

		return FMOD_OK;
	}

    /*
        Update parameters if required
    */
    if (mDepth != mDepthUpdate || mDryMix != mDryMixUpdate || mWetMix != mWetMixUpdate || mRateHz != mRateHzUpdate)
    {
        float olddepth = mDepth;

        mDepth  = mDepthUpdate;
        mDryMix = mDryMixUpdate;
        mWetMix = mWetMixUpdate;
        mRateHz = mRateHzUpdate;
        
        if (mDepth != olddepth)
        {
            float delay = mDepth * DSP_FLANGE_MAXDELAY;
            mDepthSamples = mOutputRate * delay / 1000.0f;
            mDepthSamples *= (mDepth * 0.5f);
            if (mDepthSamples < 4)
            {
                mDepthSamples = 4;
            }
        }

        mFlangeSpeed = mRateHz / (float)mOutputRate;
    }

    length_remaining = length;  
    while (length_remaining)
    {
        unsigned int count, length_clamped = length_remaining;
        
        if (mFlangeBufferPosition + length_clamped > mFlangeBufferLength)
        {
            length_clamped = mFlangeBufferLength - mFlangeBufferPosition;
        }
        
	    #ifdef FLANGE_USEFLOAT
        FMOD_memcpy(mFlangeBuffer + (mFlangeBufferPosition * inchannels), inbuffer, length_clamped * inchannels * sizeof(float));
        #else
	    for (count = 0; count < length_clamped * inchannels; count++) 
	    {
	        mFlangeBuffer[(mFlangeBufferPosition * inchannels) + count] = (signed short)(inbuffer[count] * DSP_FLANGE_SCALE);
	    }
	    #endif
	           
	    for (count = 0; count < length_clamped; count++) 
        {
		    int   p1, p2;
		    float p1f, p2f;
		    float frac, flangepos;
            int count2;

            #define RAMPSPEED (1.0f / 64.0f)    // 64 steps to ramp between depth settings.
            mDepthSamplesCurrent = (mDepthSamplesCurrent < mDepthSamples - RAMPSPEED) ? (mDepthSamplesCurrent + RAMPSPEED) : 
                                   (mDepthSamplesCurrent > mDepthSamples + RAMPSPEED) ? (mDepthSamplesCurrent - RAMPSPEED) : 
                                    mDepthSamples;
            
		    flangepos = (1.0f + cosine(mFlangeTick)) * 0.5f;  /* 0.0 to 1.0 */
		    flangepos *= mDepthSamplesCurrent;                /* 0.0 to sample depth */
		    flangepos -= mDepthSamplesCurrent;
		    p1f = (float)mFlangeBufferPosition + flangepos + (float)count;
		    if      (p1f < 0)                   p1f += flangebufferlength;
		    else if (p1f >= flangebufferlength) p1f -= flangebufferlength;
		    p2f = p1f + 1.0f;
		    if      (p2f < 0)                   p2f += flangebufferlength;
		    else if (p2f >= flangebufferlength) p2f -= flangebufferlength;
            p1 = (int)p1f;
            p2 = (int)p2f;
		    frac = p1f - p1;

            for (count2 = 0; count2 < inchannels; count2++)
            {
			    int offset = (count * inchannels) + count2;
        		
			    if (!(speakermask & (1<<count2)))
			    {
				    outbuffer[offset] = inbuffer[offset];
			    }
			    else
			    {
				    float val;

				    val = inbuffer[offset] * mDryMix;

				    #ifdef FLANGE_USEFLOAT
				    val += ((mFlangeBuffer[(p1 * inchannels) + count2] * (1.0f - frac)) + (mFlangeBuffer[(p2 * inchannels) + count2] * frac)) * mWetMix;
                    #else
				    val += (((mFlangeBuffer[(p1 * inchannels) + count2] / DSP_FLANGE_SCALE) * (1.0f - frac)) + ((mFlangeBuffer[(p2 * inchannels) + count2] / DSP_FLANGE_SCALE) * frac)) * mWetMix;
				    #endif
    			    
				    outbuffer[offset] = val;
			    }
            }
            
            mFlangeTick += mFlangeSpeed;
            if (mFlangeTick > 1.0f)
            {
                mFlangeTick -= 1.0f;
            }
        }
        
        mFlangeBufferPosition += length_clamped;
        inbuffer += (length_clamped * inchannels);
        outbuffer += (length_clamped * outchannels);
        if (mFlangeBufferPosition >= mFlangeBufferLength) 
        {
            mFlangeBufferPosition = 0;
        }
        length_remaining -= length_clamped;
	}
       
    #ifdef PLATFORM_PS3_SPU
    mFlangeBuffer = mram;   /* Set back to MRAM address */
    #endif

    return FMOD_OK;
}


#ifndef PLATFORM_PS3_SPU
/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]
    FMOD_OK

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Macintosh, XBox, PlayStation 2, GameCube

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPFlange::setParameterInternal(int index, float value)
{
    switch (index)
    {
        case FMOD_DSP_FLANGE_DRYMIX:
        {
            mDryMixUpdate = value;
            break;
        }
        case FMOD_DSP_FLANGE_WETMIX:
        {
            mWetMixUpdate = value;
            break;
        }
        case FMOD_DSP_FLANGE_DEPTH:
        {
            mDepthUpdate = value;
            break;
        }
        case FMOD_DSP_FLANGE_RATE:
        {
            mRateHzUpdate = value;
            break;
        }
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
FMOD_RESULT DSPFlange::getParameterInternal(int index, float *value, char *valuestr)
{
    switch (index)
    {
        case FMOD_DSP_FLANGE_DRYMIX:
        {
            *value = mDryMixUpdate;
            sprintf(valuestr, "%.1f", mDryMix * 100.0f);
            break;
        }
        case FMOD_DSP_FLANGE_WETMIX:
        {
            *value = mWetMixUpdate;
            sprintf(valuestr, "%.1f", mWetMix * 100.0f);
            break;
        }
        case FMOD_DSP_FLANGE_DEPTH:
        {
            *value = mDepthUpdate;
            sprintf(valuestr, "%.02f", mDepth);
            break;
        }
        case FMOD_DSP_FLANGE_RATE:
        {
            *value = mRateHzUpdate;
            sprintf(valuestr, "%.02f", mRateHz);
            break;
        }
    }

    return FMOD_OK;
}


/*
    ==============================================================================================================

    CALLBACK INTERFACE

    ==============================================================================================================
*/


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
FMOD_RESULT F_CALLBACK DSPFlange::createCallback(FMOD_DSP_STATE *dsp)
{
    DSPFlange *flange = (DSPFlange *)dsp;

    return flange->createInternal();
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
FMOD_RESULT F_CALLBACK DSPFlange::releaseCallback(FMOD_DSP_STATE *dsp)
{
    DSPFlange *flange = (DSPFlange *)dsp;

    return flange->releaseInternal();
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
FMOD_RESULT F_CALLBACK DSPFlange::resetCallback(FMOD_DSP_STATE *dsp)
{
    DSPFlange *flange = (DSPFlange *)dsp;

    return flange->resetInternal();
}
#endif //!PLATFORM_PS3_SPU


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
FMOD_RESULT F_CALLBACK DSPFlange::readCallback(FMOD_DSP_STATE *dsp, float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{
    DSPFlange *flange = (DSPFlange *)dsp;

    return flange->readInternal(inbuffer, outbuffer, length, inchannels, outchannels);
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
FMOD_RESULT F_CALLBACK DSPFlange::setParameterCallback(FMOD_DSP_STATE *dsp, int index, float value)
{
    DSPFlange *flange = (DSPFlange *)dsp;

    return flange->setParameterInternal(index, value);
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
FMOD_RESULT F_CALLBACK DSPFlange::getParameterCallback(FMOD_DSP_STATE *dsp, int index, float *value, char *valuestr)
{
    DSPFlange *flange = (DSPFlange *)dsp;

    return flange->getParameterInternal(index, value, valuestr);
}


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
FMOD_RESULT F_CALLBACK DSPFlange::getMemoryUsedCallback(FMOD_DSP_STATE *dsp, MemoryTracker *tracker)
{
    DSPFlange *flange = (DSPFlange *)dsp;    

    // Size of this class is already accounted for (via description.mSize). Just add extra allocated memory here.

    #if !defined(PLATFORM_PS3) && !defined(PLATFORM_WINDOWS_PS3MODE)
    if (flange->mFlangeBuffer)
    {
        tracker->add(false, FMOD_MEMBITS_DSP, flange->mFlangeBufferLengthBytes);
    }
    #endif

    return FMOD_OK;
}
#endif

#endif //!PLATFORM_PS3_SPU

}

#endif
