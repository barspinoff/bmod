#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_HIGHPASS_SIMPLE

#include "fmod.h"
#include "fmod_dspi.h"
#include "fmod_dsp_highpass_simple.h"

#ifdef PLATFORM_PS3_SPU
    #include "fmod_systemi_spu.h"
    #include "fmod_common_spu.h"
    #include "fmod_spu_printf.h"
#else
    #include "fmod_systemi.h"
#endif

#include <stdio.h>
#include <math.h>

#define CUTOFF_MIN 10.0f
#define CUTOFF_MAX 22000.0f

#ifdef PLATFORM_PS3
extern unsigned int _binary_spu_fmod_dsp_highpass_simple_pic_start[];
#endif

namespace FMOD
{

FMOD_DSP_DESCRIPTION_EX dsphighpass_simple;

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
        return DSPHighPassSimple::getDescriptionEx();
    }

#ifdef __cplusplus
}
#endif

#endif  /* PLUGIN_EXPORTS */

#ifndef PLATFORM_PS3_SPU_PIC

FMOD_DSP_PARAMETERDESC dsphighpass_simple_param[1] =
{
    {  CUTOFF_MIN, CUTOFF_MAX,  1000.0f, "Cutoff freq", "hz", "Highpass cutoff frequency in hz.  10.0 to 22000.0.  Default = 1000.0" },
};

#endif // PLATFORM_PS3_SPU_PIC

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
FMOD_DSP_DESCRIPTION_EX *DSPHighPassSimple::getDescriptionEx()
{
#ifndef PLATFORM_PS3_SPU
    FMOD_memset(&dsphighpass_simple, 0, sizeof(FMOD_DSP_DESCRIPTION_EX));

    FMOD_strcpy(dsphighpass_simple.name, "FMOD Highpass Simple");
    dsphighpass_simple.version       = 0x00010100;
    dsphighpass_simple.create        = DSPHighPassSimple::createCallback;
    dsphighpass_simple.reset         = DSPHighPassSimple::resetCallback;

    #ifdef PLATFORM_PS3
    dsphighpass_simple.read          = (FMOD_DSP_READCALLBACK)_binary_spu_fmod_dsp_highpass_simple_pic_start;    /* SPU PIC entry address */
    #else
    dsphighpass_simple.read          = DSPHighPassSimple::readCallback;
    #endif

    dsphighpass_simple.numparameters = sizeof(dsphighpass_simple_param) / sizeof(dsphighpass_simple_param[0]);
    dsphighpass_simple.paramdesc     = dsphighpass_simple_param;
    dsphighpass_simple.setparameter  = DSPHighPassSimple::setParameterCallback;
    dsphighpass_simple.getparameter  = DSPHighPassSimple::getParameterCallback;
#ifdef FMOD_SUPPORT_MEMORYTRACKER
    dsphighpass_simple.getmemoryused = &DSPHighPassSimple::getMemoryUsedCallback;
#endif

    dsphighpass_simple.mType         = FMOD_DSP_TYPE_HIGHPASS_SIMPLE;
    dsphighpass_simple.mCategory     = FMOD_DSP_CATEGORY_FILTER;
    dsphighpass_simple.mSize         = sizeof(DSPHighPassSimple);
#else
    dsphighpass_simple.read          = DSPHighPassSimple::readCallback;                  /* We only care about read function on SPU */
#endif
    return &dsphighpass_simple;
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
FMOD_RESULT DSPHighPassSimple::createInternal()
{
    int count;

    init();

    for (count = 0; count < mDescription.numparameters; count++)
    {
        FMOD_RESULT result;

        result = setParameter(count, mDescription.paramdesc[count].defaultval);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    resetInternal();

    /*
        Do a forced update here to make sure everything is calculated correctly first.
    */
    mCutoffHz = mCutoffHzUpdate;
    updateCoefficients(mCutoffHz);
    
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
FMOD_RESULT DSPHighPassSimple::resetInternal()
{
    int count;

    for (count = 0; count < DSP_MAXLEVELS_MAX; count++)
    {
    	mFilter_X[count] = 0;
    	mFilter_Y[count] = 0;
    }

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
FMOD_RESULT DSPHighPassSimple::updateCoefficients(float cutoffhz)
{
    /*
        Simple RC based time constant method H(z) = tc / (1 - (1-tc)z^-1)
        Single pole {0 -> 0.99..} on real axis
    */
    int   outputrate;
    float RC;
    float dt;
    float threshold;

#ifdef PLATFORM_PS3_SPU
    outputrate = 48000;
#else
    mSystem->getSoftwareFormat(&outputrate, 0, 0, 0, 0, 0);
#endif

    dt = 1.0f/outputrate;
    threshold = outputrate/3.14159265358979323846f;

    if (cutoffhz >= CUTOFF_MAX)
    {
        mFilter_tc = 1.0f;
    }
    else if (cutoffhz <= threshold)
    {
        RC = 1.0f / (2.0f * FMOD_PI * mCutoffHz);
        mFilter_tc = RC / (RC + dt);
    }
    else
    {
        mFilter_tc = (CUTOFF_MAX - cutoffhz) / (3.0f * (CUTOFF_MAX - threshold));
    }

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
FMOD_RESULT DSPHighPassSimple::readInternal(float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{
    static float dc = (float)1E-20;

    if (!inbuffer)
    {
        return FMOD_OK;
    }
    
    if (mCutoffHz != mCutoffHzUpdate)
    {
        mCutoffHz = mCutoffHzUpdate;
        updateCoefficients(mCutoffHz);
    }

    if (mFilter_tc == 0.0f || !(speakermask & ((1 << inchannels)-1)))
    {
        FMOD_memcpy(outbuffer, inbuffer, sizeof(float)*length*inchannels);
        return FMOD_OK;
    }
	else if (mFilter_tc == 1.0f)
    {
        int count;

        FMOD_memset(outbuffer, 0, sizeof(float)*length*inchannels);

        for (count = 0; count < inchannels; count++)
        {
    	    mFilter_X[count] = 0;
    	    mFilter_Y[count] = 0;
        }
        return FMOD_OK;
    }
	
	if (inchannels == 1 && (speakermask & 1))
	{
		float prev_x = mFilter_X[0];
		float y = mFilter_Y[0];

		while (length)
		{
			y =  mFilter_tc * (y + inbuffer[0] + dc - prev_x);
            prev_x = inbuffer[0];
			outbuffer[0] = y;

			dc = -dc;
			length--;
			outbuffer++;
			inbuffer++;
		}

		mFilter_X[0] = prev_x;
		mFilter_Y[0] = y;
	}
	else if (inchannels == 2 && ((speakermask & 0x03) == 0x03))
	{
		float prev_xL = mFilter_X[0];
		float prev_xR = mFilter_X[1];
		float yL = mFilter_Y[0];
		float yR = mFilter_Y[1];

		while (length)
		{
			yL =  mFilter_tc * (yL + inbuffer[0] + dc - prev_xL);
			yR =  mFilter_tc * (yR + inbuffer[1] + dc - prev_xR);
            
            prev_xL = inbuffer[0];
            prev_xR = inbuffer[1];
            
			outbuffer[0] = yL;
			outbuffer[1] = yR;

			dc = -dc;
			length--;
			outbuffer+=2;
			inbuffer+=2;
		}

		mFilter_X[0] = prev_xL;
		mFilter_X[1] = prev_xR;
		mFilter_Y[0] = yL;
		mFilter_Y[1] = yR;
	}
	else if (inchannels == 6 && ((speakermask & 0x3F) == 0x3F))
	{
		float prev_xA = mFilter_X[0];
		float prev_xB = mFilter_X[1];
		float prev_xC = mFilter_X[2];
		float prev_xD = mFilter_X[3];
		float prev_xE = mFilter_X[4];
		float prev_xF = mFilter_X[5];
		float yA = mFilter_Y[0];
		float yB = mFilter_Y[1];
		float yC = mFilter_Y[2];
		float yD = mFilter_Y[3];
		float yE = mFilter_Y[4];
		float yF = mFilter_Y[5];

		while (length)
		{
			yA =  mFilter_tc * (yA + inbuffer[0] + dc - prev_xA);
			yB =  mFilter_tc * (yB + inbuffer[1] + dc - prev_xB);
			yC =  mFilter_tc * (yC + inbuffer[2] + dc - prev_xC);
			yD =  mFilter_tc * (yD + inbuffer[3] + dc - prev_xD);
			yE =  mFilter_tc * (yE + inbuffer[4] + dc - prev_xE);
			yF =  mFilter_tc * (yF + inbuffer[5] + dc - prev_xF);
        
            prev_xA = inbuffer[0];
            prev_xB = inbuffer[1];
            prev_xC = inbuffer[2];
            prev_xD = inbuffer[3];
            prev_xE = inbuffer[4];
            prev_xF = inbuffer[5];
           
			outbuffer[0] = yA;
			outbuffer[1] = yB;
			outbuffer[2] = yC;
			outbuffer[3] = yD;
			outbuffer[4] = yE;
			outbuffer[5] = yF;

			dc = -dc;
			length--;
			outbuffer+=6;
			inbuffer+=6;
		}

		mFilter_X[0] = prev_xA;
		mFilter_X[1] = prev_xB;
		mFilter_X[2] = prev_xC;
		mFilter_X[3] = prev_xD;
		mFilter_X[4] = prev_xE;
		mFilter_X[5] = prev_xF;
		mFilter_Y[0] = yA;
		mFilter_Y[1] = yB;
		mFilter_Y[2] = yC;
		mFilter_Y[3] = yD;
		mFilter_Y[4] = yE;
		mFilter_Y[5] = yF;
	}
	else if (inchannels == 8 && ((speakermask & 0xFF) == 0xFF))
	{
		float prev_xA = mFilter_X[0];
		float prev_xB = mFilter_X[1];
		float prev_xC = mFilter_X[2];
		float prev_xD = mFilter_X[3];
		float prev_xE = mFilter_X[4];
		float prev_xF = mFilter_X[5];
		float prev_xG = mFilter_X[6];
		float prev_xH = mFilter_X[7];
		float yA = mFilter_Y[0];
		float yB = mFilter_Y[1];
		float yC = mFilter_Y[2];
		float yD = mFilter_Y[3];
		float yE = mFilter_Y[4];
		float yF = mFilter_Y[5];
		float yG = mFilter_Y[6];
		float yH = mFilter_Y[7];

		while (length)
		{
			yA =  mFilter_tc * (yA + inbuffer[0] + dc - prev_xA);
			yB =  mFilter_tc * (yB + inbuffer[1] + dc - prev_xB);
			yC =  mFilter_tc * (yC + inbuffer[2] + dc - prev_xC);
			yD =  mFilter_tc * (yD + inbuffer[3] + dc - prev_xD);
			yE =  mFilter_tc * (yE + inbuffer[4] + dc - prev_xE);
			yF =  mFilter_tc * (yF + inbuffer[5] + dc - prev_xF);
			yG =  mFilter_tc * (yG + inbuffer[6] + dc - prev_xG);
			yH =  mFilter_tc * (yH + inbuffer[7] + dc - prev_xH);
        
            prev_xA = inbuffer[0];
            prev_xB = inbuffer[1];
            prev_xC = inbuffer[2];
            prev_xD = inbuffer[3];
            prev_xE = inbuffer[4];
            prev_xF = inbuffer[5];
            prev_xG = inbuffer[6];
            prev_xH = inbuffer[7];
           
			outbuffer[0] = yA;
			outbuffer[1] = yB;
			outbuffer[2] = yC;
			outbuffer[3] = yD;
			outbuffer[4] = yE;
			outbuffer[5] = yF;
			outbuffer[6] = yG;
			outbuffer[7] = yH;

			dc = -dc;
			length--;
			outbuffer+=8;
			inbuffer+=8;
		}

		mFilter_X[0] = prev_xA;
		mFilter_X[1] = prev_xB;
		mFilter_X[2] = prev_xC;
		mFilter_X[3] = prev_xD;
		mFilter_X[4] = prev_xE;
		mFilter_X[5] = prev_xF;
		mFilter_X[6] = prev_xG;
		mFilter_X[7] = prev_xH;
		mFilter_Y[0] = yA;
		mFilter_Y[1] = yB;
		mFilter_Y[2] = yC;
		mFilter_Y[3] = yD;
		mFilter_Y[4] = yE;
		mFilter_Y[5] = yF;
		mFilter_Y[6] = yG;
		mFilter_Y[7] = yH;
	}
	else
	{
		int count2;

		for (count2 = 0; count2 < inchannels; count2++)
		{
			float *in = inbuffer + count2;
			float *out = outbuffer + count2;
			int len;
			
			if (!((1 << count2) & speakermask))
			{	
				int inc;
				int offset1, offset2, offset3;
				
				offset1 = inchannels;  
				offset2 = inchannels * 2;  
				offset3 = inchannels * 3; 
				
				len = length >> 2;
				inc = inchannels << 2;
				while (len)
				{    
					out[0] = in[0];	
					out[offset1] = in[offset1];
					out[offset2] = in[offset2];
					out[offset3] = in[offset3];
					
					len--;
					in += inc;
					out += inc;
				}
				
				len = length & 3;
				while (len)
				{    
					out[0] = in[0];
					len--;
					in += inchannels;
					out += inchannels;
				}
				continue; 
			}
			else
			{
				float prev_x = mFilter_X[count2];
				float y = mFilter_Y[count2];
				len = length;
				while (len)
				{    

		            y =  mFilter_tc * (y + in[0] + dc - prev_x);
                    prev_x = in[0];
		            out[0] = y;

			        dc = -dc;
					len--;
					in += inchannels;
					out += inchannels;
				}

				mFilter_X[count2] = prev_x;
				mFilter_Y[count2] = y;
			}
		}
	}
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
FMOD_RESULT DSPHighPassSimple::setParameterInternal(int index, float value)
{
    switch (index)
    {
        case FMOD_DSP_HIGHPASS_SIMPLE_CUTOFF:
        {
            mCutoffHzUpdate = value;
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
FMOD_RESULT DSPHighPassSimple::getParameterInternal(int index, float *value, char *valuestr)
{
    switch (index)
    {
        case FMOD_DSP_HIGHPASS_SIMPLE_CUTOFF:
        {
            *value = mCutoffHzUpdate;
            sprintf(valuestr, "%.02f", mCutoffHzUpdate);
            break;
        }
    }

    return FMOD_OK;
}

#endif //!PLATFORM_PS3_SPU


/*
    ==============================================================================================================

    CALLBACK INTERFACE

    ==============================================================================================================
*/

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
FMOD_RESULT F_CALLBACK DSPHighPassSimple::createCallback(FMOD_DSP_STATE *dsp)
{
    DSPHighPassSimple *highpass_simple = (DSPHighPassSimple *)dsp;

    return highpass_simple->createInternal();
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
FMOD_RESULT F_CALLBACK DSPHighPassSimple::resetCallback(FMOD_DSP_STATE *dsp)
{
    DSPHighPassSimple *highpass_simple = (DSPHighPassSimple *)dsp;

    return highpass_simple->resetInternal();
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
FMOD_RESULT F_CALLBACK DSPHighPassSimple::readCallback(FMOD_DSP_STATE *dsp, float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{
    DSPHighPassSimple *highpass_simple = (DSPHighPassSimple *)dsp;

    return highpass_simple->readInternal(inbuffer, outbuffer, length, inchannels, outchannels);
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
FMOD_RESULT F_CALLBACK DSPHighPassSimple::setParameterCallback(FMOD_DSP_STATE *dsp, int index, float value)
{
    DSPHighPassSimple *highpass_simple = (DSPHighPassSimple *)dsp;

    return highpass_simple->setParameterInternal(index, value);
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
FMOD_RESULT F_CALLBACK DSPHighPassSimple::getParameterCallback(FMOD_DSP_STATE *dsp, int index, float *value, char *valuestr)
{
    DSPHighPassSimple *highpass_simple = (DSPHighPassSimple *)dsp;

    return highpass_simple->getParameterInternal(index, value, valuestr);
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
FMOD_RESULT F_CALLBACK DSPHighPassSimple::getMemoryUsedCallback(FMOD_DSP_STATE *dsp, MemoryTracker *tracker)
{
    DSPHighPassSimple *highpass_simple = (DSPHighPassSimple *)dsp;    

    return FMOD_OK;
}
#endif

#endif

}

#endif

