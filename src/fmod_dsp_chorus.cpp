#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_CHORUS

#include "fmod.h"
#include "fmod_dspi.h"
#include "fmod_dsp_chorus.h"

#include <stdio.h>

#ifdef PLATFORM_PS3_SPU
    #include "fmod_systemi_spu.h"
    #include "fmod_common_spu.h"
    #include "fmod_spu_printf.h"
    #include <cell/dma.h>
#else
    #include "fmod_systemi.h"
#endif

#include <assert.h>
#include <stdio.h>

#ifdef PLATFORM_PS3
extern unsigned int _binary_spu_fmod_dsp_chorus_pic_start[];
#endif


namespace FMOD
{

FMOD_DSP_DESCRIPTION_EX dspchorus;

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
        return DSPChorus::getDescriptionEx();
    }

#ifdef __cplusplus
}
#endif

#endif  /* PLUGIN_EXPORTS */


FMOD_DSP_PARAMETERDESC dspchorus_param[8] =
{
    {  0.0f,   1.0f,  0.50f, "Dry mix",         "",   "Volume of original signal to pass to output.  0.0 to 1.0. Default = 0.5." },
    {  0.0f,   1.0f,  0.50f, "Wet mix tap 1",   "",   "Volume of 1st chorus tap.  0.0 to 1.0.  Default = 0.5." },
    {  0.0f,   1.0f,  0.50f, "Wet mix tap 2",   "",   "Volume of 2nd chorus tap. This tap is 90 degrees out of phase of the first tap.  0.0 to 1.0.  Default = 0.5." },
    {  0.0f,   1.0f,  0.50f, "Wet mix tap 3",   "",   "Volume of 3rd chorus tap. This tap is 90 degrees out of phase of the second tap.  0.0 to 1.0.  Default = 0.5." },
    {  0.0f, 100.0f, 40.00f, "Delay",           "ms", "Chorus delay in ms.  0.1 to 100.0.  Default = 40.0 ms." },
    {  0.0f,  20.0f,  0.80f, "Rate",            "hz", "Chorus modulation rate in hz.  0.0 to 20.0.  Default = 0.8 hz." },
    {  0.0f,   1.0f,  0.03f, "Depth",           "",   "Chorus modulation depth.  0.0 to 1.0.  Default = 0.03." },
    {  -1.0f,   1.0f,  0.00f, "Feedback",       "",   "Chorus feedback.  Controls how much of the wet signal gets fed back into the chorus buffer.  -1.0 to 1.0.  Default = 0.0." }
};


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
FMOD_DSP_DESCRIPTION_EX *DSPChorus::getDescriptionEx()
{
#ifndef PLATFORM_PS3_SPU
    memset(&dspchorus, 0, sizeof(FMOD_DSP_DESCRIPTION_EX));

    FMOD_strcpy(dspchorus.name, "FMOD Chorus");
    dspchorus.version       = 0x00010100;
    dspchorus.create        = DSPChorus::createCallback;
    dspchorus.release       = DSPChorus::releaseCallback;
    dspchorus.reset         = DSPChorus::resetCallback;

    #ifdef PLATFORM_PS3
    dspchorus.read          = (FMOD_DSP_READCALLBACK)_binary_spu_fmod_dsp_chorus_pic_start;    /* SPU PIC entry address */
    #else
    dspchorus.read          = DSPChorus::readCallback;
    #endif

    dspchorus.numparameters = sizeof(dspchorus_param) / sizeof(dspchorus_param[0]);
    dspchorus.paramdesc     = dspchorus_param;
    dspchorus.setparameter  = DSPChorus::setParameterCallback;
    dspchorus.getparameter  = DSPChorus::getParameterCallback;

    dspchorus.mType         = FMOD_DSP_TYPE_CHORUS;
    dspchorus.mCategory     = FMOD_DSP_CATEGORY_FILTER;
    dspchorus.mSize         = sizeof(DSPChorus);
#else
    dspchorus.read          = DSPChorus::readCallback;                  /* We only care about read function on SPU */
#endif

    return &dspchorus;
}

#ifndef PLATFORM_PS3_SPU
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
FMOD_RESULT DSPChorus::createInternal()
{
    FMOD_RESULT  result;
    int          channels, count;
    unsigned int blocksize;
    float delay;

    init();
    mOldSpeakerMask = 0xFFF;
    
#ifdef DSP_CHORUS_USECOSTAB
    {
        int count;

        for (count = 0; count < DSP_CHORUS_COSTABSIZE; count++)
        {
            mCosTab[count] = (float)FMOD_COS(FMOD_PI_2 * (float)count / (float)DSP_CHORUS_COSTABSIZE);
        }
    }
#endif

    result = mSystem->getSoftwareFormat(&mOutputRate, 0, &channels, 0, 0, 0);
    if (result != FMOD_OK)
    {
        return result;
    }
    mSystem->getDSPBufferSize(&blocksize, 0);

    mChorusBufferLength = (int)((float)mOutputRate * DSP_CHORUS_MAXDELAY) / 1000;
    mChorusBufferLength /= blocksize;
    mChorusBufferLength++;
    if (mChorusBufferLength < 2)
    {
        mChorusBufferLength = 2;
    }
    mChorusBufferLength *= blocksize;
    
    mChorusBufferLengthBytes = mChorusBufferLength * channels;
   
    #ifdef CHORUS_USEFLOAT
    mChorusBufferLengthBytes *= sizeof(float);
    #else
    mChorusBufferLengthBytes *= sizeof(short);
    #endif
    
    #if !defined(PLATFORM_PS3) && !defined(PLATFORM_WINDOWS_PS3MODE)
    mChorusBufferMem = FMOD_Memory_Calloc(mChorusBufferLengthBytes+16);
    if (!mChorusBufferMem)
    {
        return FMOD_ERR_MEMORY;
    }
    #else
    if (mChorusBufferLengthBytes > CHORUSBUFFERMEM_MAX)
    {
        return FMOD_ERR_INTERNAL; // Memory for PS3 is hardcoded to 77824 bytes as part of this class
    }
    #endif

    #ifdef CHORUS_USEFLOAT
    mChorusBuffer = (float *)(FMOD_UINT_NATIVE(mChorusBufferMem) + 15 & ~15);
    #else
    mChorusBuffer = (signed short *)(FMOD_UINT_NATIVE(mChorusBufferMem) + 15 & ~15);
    #endif
    
    mChorusTick = 0;
   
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
    mWetMix[0] = mWetMixUpdate[0];
    mWetMix[1] = mWetMixUpdate[1];
    mWetMix[2] = mWetMixUpdate[2];
    mFeedback = mFeedbackUpdate;
    mDelay = mDelayUpdate;
    mRateHz = mRateHzUpdate;
    mPhase[0] = 0.00f;
    mPhase[1] = 0.25f;
    mPhase[2] = 0.50f;
    
    delay = mDepth * mDelay;
    mDepthSamples = mOutputRate * delay / 1000.0f;
    mDepthSamples *= mDepth;
    if (mDepthSamples < 4)
    {
        mDepthSamples = 4;
    }

    resetInternal();

    mChorusSpeed = mRateHz / (float)mOutputRate;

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
FMOD_RESULT DSPChorus::releaseInternal()
{
    #if !defined(PLATFORM_PS3) && !defined(PLATFORM_WINDOWS_PS3MODE)
    if (mChorusBufferMem)
    {
        FMOD_Memory_Free(mChorusBufferMem);
        mChorusBufferMem = mChorusBuffer = 0;
    }
    #endif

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
FMOD_RESULT DSPChorus::resetInternal()
{
    mChorusTick = 0;
    mChorusBufferPosition = 0;

    if (mChorusBuffer)
    {
        FMOD_memset(mChorusBuffer, 0, mChorusBufferLengthBytes);
    }
    
    mDryMix    = mDryMixUpdate;
    mWetMix[0] = mWetMixUpdate[0];
    mWetMix[1] = mWetMixUpdate[1];
    mWetMix[2] = mWetMixUpdate[2];
    mDelay     = mDelayUpdate;
    mRateHz    = mRateHzUpdate;
    mDepth     = mDepthUpdate;
    mFeedback  = mFeedbackUpdate;
    mDepthSamplesCurrent = mDepthSamples;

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

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPChorus::readInternal(float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{   
    unsigned int length_remaining;
    float        chorusbufferlength = (float)mChorusBufferLength;

    #ifdef PLATFORM_PS3_SPU
    signed short *mram = mChorusBuffer;

    /*
        Set mChorusBuffer to SPU address. mChorusBufferMem is already 16 byte aligned.
    */
    mChorusBuffer = (short *)mChorusBufferMem;
    #endif

    if (!inbuffer)
    {
        #ifdef PLATFORM_PS3_SPU
        mChorusBuffer = mram;   /* Set back to MRAM address */
        #endif

        return FMOD_OK;
    }
    
	if (speakermask != mOldSpeakerMask) /* a channel has been deactivated: clear the buffer for that channels so that there isn't any artifacts if/when it is reenabled. */
	{
		unsigned int diff = mOldSpeakerMask ^ speakermask;
		unsigned int count;
		
		for (count = 0; count < (unsigned int)inchannels; count++)
		{
			if (diff & (1 << count))
			{
			    #ifdef CHORUS_USEFLOAT
			    float *buff = mChorusBuffer + count;
			    #else
				short *buff = mChorusBuffer + count;
				#endif
				for (count=0; count < mChorusBufferLength; count++) 
				{
					buff[0]=0;
					buff += inchannels;
				}
			}
		}
		mOldSpeakerMask = speakermask;
	}    
	
	if (!(speakermask & ((1 << inchannels)-1))) /*No speaker channels are active, copy in buffer to out buffer and skip the DSP*/
	{
		FMOD_memcpy(outbuffer, inbuffer, sizeof(float)*length*inchannels);

        #ifdef PLATFORM_PS3_SPU
        mChorusBuffer = mram;   /* Set back to MRAM address */
        #endif

		return FMOD_OK;
	}

    /*
        Update parameters if required
    */
    if (mDepth != mDepthUpdate || mDryMix != mDryMixUpdate || mWetMix[0] != mWetMixUpdate[0] || mWetMix[1] != mWetMixUpdate[1] || mWetMix[2] != mWetMixUpdate[2] || mRateHz != mRateHzUpdate)
    {
        float olddepth = mDepth;
        float olddelay = mDelay;

        mDepth      = mDepthUpdate;
        mDryMix     = mDryMixUpdate;
        mWetMix[0]  = mWetMixUpdate[0];
        mWetMix[1]  = mWetMixUpdate[1];
        mWetMix[2]  = mWetMixUpdate[2];
        mRateHz     = mRateHzUpdate;
        mFeedback   = mFeedbackUpdate;
        mDelay      = mDelayUpdate;
        
        if (mDepth != olddepth || mDelay != olddelay)
        {
            float delay = mDepth * mDelay;

            mDepthSamples = mOutputRate * delay / 1000.0f;
            mDepthSamples *= mDepth;
            if (mDepthSamples < 4)
            {
                mDepthSamples = 4;
            }
        }

        mChorusSpeed = mRateHz / (float)mOutputRate;
    }

    length_remaining = length;  
    while (length_remaining)
    {
        unsigned int count, length_clamped = length_remaining;
        
        if (mChorusBufferPosition + length_clamped > mChorusBufferLength)
        {
            length_clamped = mChorusBufferLength - mChorusBufferPosition;
        }
        
	    #ifdef CHORUS_USEFLOAT
        FMOD_memcpy(mChorusBuffer + (mChorusBufferPosition * inchannels), inbuffer, length_clamped * inchannels * sizeof(float));
        #else
	    for (count = 0; count < length_clamped * inchannels; count++) 
	    {
	        mChorusBuffer[(mChorusBufferPosition * inchannels) + count] = (signed short)(inbuffer[count] * DSP_CHORUS_SCALE);
	    }
	    #endif
	           
	    for (count = 0; count < length_clamped; count++) 
        {
            int count2, tap = 0;

            #define RAMPSPEED (1.0f / 64.0f)    // 64 steps to ramp between depth settings.
            mDepthSamplesCurrent = (mDepthSamplesCurrent < mDepthSamples - RAMPSPEED) ? (mDepthSamplesCurrent + RAMPSPEED) : 
                                   (mDepthSamplesCurrent > mDepthSamples + RAMPSPEED) ? (mDepthSamplesCurrent - RAMPSPEED) : 
                                    mDepthSamples;
            
            for (count2 = 0; count2 < inchannels; count2++)
            {
			    int offset = (count * inchannels) + count2;
		        int p1, p2;
    		    float p1f, p2f;
		        float frac, choruspos;

                choruspos = (1.0f + cosine(mChorusTick + mPhase[tap])) * 0.5f;  /* 0.0 to 1.0 */
		        choruspos *= mDepthSamplesCurrent;                              /* 0.0 to sample depth */
		        choruspos -= mDepthSamplesCurrent;
		        p1f = (float)mChorusBufferPosition + choruspos + (float)count;
		        if      (p1f < 0)                   p1f += chorusbufferlength;
		        else if (p1f >= chorusbufferlength) p1f -= chorusbufferlength;
		        p2f = p1f + 1.0f;
		        if      (p2f < 0)                   p2f += chorusbufferlength;
		        else if (p2f >= chorusbufferlength) p2f -= chorusbufferlength;
                p1 = (int)p1f;
                p2 = (int)p2f;
		        frac = p1f - p1;
        		
			    if (!(speakermask & (1<<count2)))
			    {
				    outbuffer[offset] = inbuffer[offset];
			    }
			    else
			    {
				    float val;

				    val = inbuffer[offset] * mDryMix;

				    #ifdef CHORUS_USEFLOAT
				    val += ((mChorusBuffer[(p1 * inchannels) + count2] * (1.0f - frac)) + (mChorusBuffer[(p2 * inchannels) + count2] * frac)) * mWetMix[tap];
                    #else
				    val += (((mChorusBuffer[(p1 * inchannels) + count2] / DSP_CHORUS_SCALE) * (1.0f - frac)) + ((mChorusBuffer[(p2 * inchannels) + count2] / DSP_CHORUS_SCALE) * frac)) * mWetMix[tap];
				    #endif
    			    
				    outbuffer[offset] = val;
			    }
			    
			    tap++;
			    if (tap >= 3)
			    {
			        tap = 0;
			    }
            }
            
            mChorusTick += mChorusSpeed;
            if (mChorusTick > 1.0f)
            {
                mChorusTick -= 1.0f;
            }            
        }
        
        mChorusBufferPosition += length_clamped;
        inbuffer += (length_clamped * inchannels);
        outbuffer += (length_clamped * outchannels);
        if (mChorusBufferPosition >= mChorusBufferLength) 
        {
            mChorusBufferPosition = 0;
        }
        length_remaining -= length_clamped;
	}

    #ifdef PLATFORM_PS3_SPU
    mChorusBuffer = mram;   /* Set back to MRAM address */
    #endif

    return FMOD_OK;
}

#ifndef PLATFORM_PS3_SPU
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
FMOD_RESULT DSPChorus::setParameterInternal(int index, float value)
{
    switch (index)
    {
        case FMOD_DSP_CHORUS_DRYMIX:
        {
            mDryMixUpdate = value;
            break;
        }
        case FMOD_DSP_CHORUS_WETMIX1:
        {
            mWetMixUpdate[0] = value;
            break;
        }
        case FMOD_DSP_CHORUS_WETMIX2:
        {
            mWetMixUpdate[1] = value;
            break;
        }
        case FMOD_DSP_CHORUS_WETMIX3:
        {
            mWetMixUpdate[2] = value;
            break;
        }
        case FMOD_DSP_CHORUS_DELAY:
        {
            mDelayUpdate = value;
            break;
        }
        case FMOD_DSP_CHORUS_RATE:
        {
            mRateHzUpdate = value;
            break;
        }
        case FMOD_DSP_CHORUS_DEPTH:
        {
            mDepthUpdate = value;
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
    
	[SEE_ALSO]
]
*/
FMOD_RESULT DSPChorus::getParameterInternal(int index, float *value, char *valuestr)
{
    switch (index)
    {
        case FMOD_DSP_CHORUS_DRYMIX:
        {
            *value = mDryMixUpdate;
            sprintf(valuestr, "%.02f", mDryMix);
            break;
        }
        case FMOD_DSP_CHORUS_WETMIX1:
        {
            *value = mWetMixUpdate[0];
            sprintf(valuestr, "%.02f", mWetMixUpdate[0]);
            break;
        }
        case FMOD_DSP_CHORUS_WETMIX2:
        {
            *value = mWetMixUpdate[1];
            sprintf(valuestr, "%.02f", mWetMixUpdate[1]);
            break;
        }
        case FMOD_DSP_CHORUS_WETMIX3:
        {
            *value = mWetMixUpdate[2];
            sprintf(valuestr, "%.02f", mWetMixUpdate[2]);
            break;
        }
        case FMOD_DSP_CHORUS_DELAY:
        {
            *value = mDelayUpdate;
            sprintf(valuestr, "%.02f", mDelayUpdate);
            break;
        }
        case FMOD_DSP_CHORUS_RATE:
        {
            *value = mRateHzUpdate;
            sprintf(valuestr, "%.02f", mRateHzUpdate);
            break;
        }
        case FMOD_DSP_CHORUS_DEPTH:
        {
            *value = mDepthUpdate;
            sprintf(valuestr, "%.02f", mDepthUpdate);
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
    
	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK DSPChorus::createCallback(FMOD_DSP_STATE *dsp)
{
    DSPChorus *chorus = (DSPChorus *)dsp;

    return chorus->createInternal();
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
FMOD_RESULT F_CALLBACK DSPChorus::releaseCallback(FMOD_DSP_STATE *dsp)
{
    DSPChorus *chorus = (DSPChorus *)dsp;

    return chorus->releaseInternal();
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
FMOD_RESULT F_CALLBACK DSPChorus::resetCallback(FMOD_DSP_STATE *dsp)
{
    DSPChorus *chorus = (DSPChorus *)dsp;

    return chorus->resetInternal();
}
#endif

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
FMOD_RESULT F_CALLBACK DSPChorus::readCallback(FMOD_DSP_STATE *dsp, float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{
    DSPChorus *chorus = (DSPChorus *)dsp;

    return chorus->readInternal(inbuffer, outbuffer, length, inchannels, outchannels);
}


#ifndef PLATFORM_PS3_SPU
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
FMOD_RESULT F_CALLBACK DSPChorus::setParameterCallback(FMOD_DSP_STATE *dsp, int index, float value)
{
    DSPChorus *chorus = (DSPChorus *)dsp;

    return chorus->setParameterInternal(index, value);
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
FMOD_RESULT F_CALLBACK DSPChorus::getParameterCallback(FMOD_DSP_STATE *dsp, int index, float *value, char *valuestr)
{
    DSPChorus *chorus = (DSPChorus *)dsp;

    return chorus->getParameterInternal(index, value, valuestr);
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
FMOD_RESULT F_CALLBACK DSPChorus::getMemoryUsedCallback(FMOD_DSP_STATE *dsp, MemoryTracker *tracker)
{
    DSPChorus *chorus = (DSPChorus *)dsp;

    // Size of this class is already accounted for (via description.mSize). Just add extra allocated memory here.

    if (chorus->mChorusBuffer)
    {
        tracker->add(false, FMOD_MEMBITS_DSP, chorus->mChorusBufferLengthBytes);
    }

    return FMOD_OK;
}
#endif
#endif

}

#endif
