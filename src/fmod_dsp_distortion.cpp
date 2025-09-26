#include "fmod_settings.h" 

#ifdef FMOD_SUPPORT_DISTORTION

#include "fmod.h"
#include "fmod_dspi.h"
#include "fmod_dsp_distortion.h"

#ifdef PLATFORM_PS3_SPU
    #include "fmod_systemi_spu.h"
#else
    #include "fmod_systemi.h"
#endif

#include <stdio.h>

#ifdef PLATFORM_PS3
extern unsigned int _binary_spu_fmod_dsp_distortion_pic_start[];
#endif

#ifdef FMOD_SUPPORT_SIMD
extern "C"
{
    void FMOD_DSP_Distortion_SIMD(float* inbuffer, float* outbuffer, unsigned int length, int inchannels, int outchannels, float k);
};
#endif

namespace FMOD
{

FMOD_DSP_DESCRIPTION_EX dspdistortion;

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
        return DSPDistortion::getDescriptionEx();
    }

#ifdef __cplusplus
}
#endif

#endif  /* PLUGIN_EXPORTS */

#ifndef PLATFORM_PS3_SPU

FMOD_DSP_PARAMETERDESC dspdistortion_param[1] =
{
    { 0.0f,     1.0f,   0.5, "Level",   "",     "Distortion value.  0.0 to 1.0.  Default = 0.5." },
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
FMOD_DSP_DESCRIPTION_EX *DSPDistortion::getDescriptionEx()
{
#ifndef PLATFORM_PS3_SPU
    memset(&dspdistortion, 0, sizeof(FMOD_DSP_DESCRIPTION_EX));

    FMOD_strcpy(dspdistortion.name, "FMOD Distortion");
    dspdistortion.version       = 0x00010100;
    dspdistortion.create        = DSPDistortion::createCallback;
    dspdistortion.release       = DSPDistortion::releaseCallback;
    dspdistortion.reset         = DSPDistortion::resetCallback;

    #ifdef PLATFORM_PS3
    dspdistortion.read          = (FMOD_DSP_READCALLBACK)_binary_spu_fmod_dsp_distortion_pic_start;    /* SPU PIC entry address */
    #else
    dspdistortion.read          = DSPDistortion::readCallback;
    #endif

    dspdistortion.numparameters = sizeof(dspdistortion_param) / sizeof(dspdistortion_param[0]);
    dspdistortion.paramdesc     = dspdistortion_param;
    dspdistortion.setparameter  = DSPDistortion::setParameterCallback;
    dspdistortion.getparameter  = DSPDistortion::getParameterCallback;

    dspdistortion.mType         = FMOD_DSP_TYPE_DISTORTION;
    dspdistortion.mCategory     = FMOD_DSP_CATEGORY_FILTER;
    dspdistortion.mSize         = sizeof(DSPDistortion);
#else
    dspdistortion.read          = DSPDistortion::readCallback;                  /* We only care about read function on SPU */
#endif

    return &dspdistortion;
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
FMOD_RESULT DSPDistortion::createInternal()
{
    int count;

    init();

    mSupportsSIMD = FMOD_OS_SupportsSIMD();
    
    for (count = 0; count < mDescription.numparameters; count++)
    {
        FMOD_RESULT result;

        result = setParameter(count, mDescription.paramdesc[count].defaultval);
        if (result != FMOD_OK)
        {
            return result;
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
FMOD_RESULT DSPDistortion::releaseInternal()
{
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
FMOD_RESULT DSPDistortion::resetInternal()
{
    return FMOD_OK;
}

#endif // !PLATFORM_PS3_SPU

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
FMOD_RESULT DSPDistortion::readInternal(float * inbuffer, float * outbuffer, unsigned int length, int inchannels, int outchannels)
{   
    float k, kplus1;
    unsigned int len;
    float level = mLevel;   /* Copy once for better thead safety. */
    
    if (!inbuffer)
    {
        return FMOD_OK;
    }

    if (!(speakermask & ((1 << inchannels)-1)))
	{
		FMOD_memcpy(outbuffer, inbuffer, sizeof(float)*length*inchannels);
		return FMOD_OK;
	}

    if (mLevel < 1.0f)
    {
        k = 2.0f * level / (1.0f - level);
    }
    else
    {
        k = 2.0f * 0.9999f / (1.0f - 0.9999f);
    }
    kplus1 = 1.0f + k;
    
#ifdef FMOD_SUPPORT_SIMD
    if (mSupportsSIMD)
    {
        FMOD_DSP_Distortion_SIMD(inbuffer, outbuffer, length, inchannels, outchannels, k);

        // patch unmasked channels
        if ((speakermask & ((1 << inchannels) - 1)) != ((1 << inchannels) - 1))
        {
            int count, inc;

            for (count = 0; count < inchannels; count++)
            {
                float* in = inbuffer + count;
                float* out = outbuffer + count;
                len = length >> 3;
                inc = inchannels << 3;
                int offset1, offset2, offset3, offset4, offset5, offset6, offset7;
                offset1 = inchannels;
                offset2 = inchannels * 2;
                offset3 = inchannels * 3;
                offset4 = inchannels * 4;
                offset5 = inchannels * 5;
                offset6 = inchannels * 6;
                offset7 = inchannels * 7;

                if (!((1 << count) & speakermask))
                {
                    while (len)
                    {
                        out[0] = in[0];
                        out[offset1] = in[offset1];
                        out[offset2] = in[offset2];
                        out[offset3] = in[offset3];
                        out[offset4] = in[offset4];
                        out[offset5] = in[offset5];
                        out[offset6] = in[offset6];
                        out[offset7] = in[offset7];
                        in += inc;
                        out += inc;
                        len--;
                    }

                    len = length & 7;

                    while (len)
                    {
                        outbuffer[0] = inbuffer[0];
                        inbuffer += inchannels;
                        outbuffer += inchannels;
                        len--;
                    }
                }
            }
        }
    }
    else
#endif
    {
        if ((speakermask & ((1 << inchannels) - 1)) != ((1 << inchannels) - 1))
        {
            int count, inc;

            for (count = 0; count < inchannels; count++)
            {
                float* in = inbuffer + count;
                float* out = outbuffer + count;
                len = length >> 3;
                inc = inchannels << 3;
                int offset1, offset2, offset3, offset4, offset5, offset6, offset7;
                offset1 = inchannels;
                offset2 = inchannels * 2;
                offset3 = inchannels * 3;
                offset4 = inchannels * 4;
                offset5 = inchannels * 5;
                offset6 = inchannels * 6;
                offset7 = inchannels * 7;

                if (!((1 << count) & speakermask))
                {
                    while (len)
                    {
                        out[0] = in[0];
                        out[offset1] = in[offset1];
                        out[offset2] = in[offset2];
                        out[offset3] = in[offset3];
                        out[offset4] = in[offset4];
                        out[offset5] = in[offset5];
                        out[offset6] = in[offset6];
                        out[offset7] = in[offset7];
                        in += inc;
                        out += inc;
                        len--;
                    }

                    len = length & 7;

                    while (len)
                    {
                        outbuffer[0] = inbuffer[0];
                        inbuffer += inchannels;
                        outbuffer += inchannels;
                        len--;
                    }
                }
                else
                {
                    while (len)
                    {
                        outbuffer[0] = kplus1 * inbuffer[0] / (1.0f + k * FMOD_FABS(inbuffer[0]));
                        outbuffer[offset1] = kplus1 * inbuffer[offset1] / (1.0f + k * FMOD_FABS(inbuffer[offset1]));
                        outbuffer[offset2] = kplus1 * inbuffer[offset2] / (1.0f + k * FMOD_FABS(inbuffer[offset2]));
                        outbuffer[offset3] = kplus1 * inbuffer[offset3] / (1.0f + k * FMOD_FABS(inbuffer[offset3]));
                        outbuffer[offset4] = kplus1 * inbuffer[offset4] / (1.0f + k * FMOD_FABS(inbuffer[offset4]));
                        outbuffer[offset5] = kplus1 * inbuffer[offset5] / (1.0f + k * FMOD_FABS(inbuffer[offset5]));
                        outbuffer[offset6] = kplus1 * inbuffer[offset6] / (1.0f + k * FMOD_FABS(inbuffer[offset6]));
                        outbuffer[offset7] = kplus1 * inbuffer[offset7] / (1.0f + k * FMOD_FABS(inbuffer[offset7]));
                        inbuffer += inc;
                        outbuffer += inc;
                        len--;
                    }

                    len = length & 7;

                    while (len)
                    {
                        outbuffer[0] = kplus1 * inbuffer[0] / (1.0f + k * FMOD_FABS(inbuffer[0]));
                        inbuffer += inchannels;
                        outbuffer += inchannels;
                        len--;
                    }
                }
            }
        }
        else
        {
            len = (length * inchannels) >> 3;
            while (len)
            {
                outbuffer[0] = kplus1 * inbuffer[0] / (1.0f + k * FMOD_FABS(inbuffer[0]));
                outbuffer[1] = kplus1 * inbuffer[1] / (1.0f + k * FMOD_FABS(inbuffer[1]));
                outbuffer[2] = kplus1 * inbuffer[2] / (1.0f + k * FMOD_FABS(inbuffer[2]));
                outbuffer[3] = kplus1 * inbuffer[3] / (1.0f + k * FMOD_FABS(inbuffer[3]));
                outbuffer[4] = kplus1 * inbuffer[4] / (1.0f + k * FMOD_FABS(inbuffer[4]));
                outbuffer[5] = kplus1 * inbuffer[5] / (1.0f + k * FMOD_FABS(inbuffer[5]));
                outbuffer[6] = kplus1 * inbuffer[6] / (1.0f + k * FMOD_FABS(inbuffer[6]));
                outbuffer[7] = kplus1 * inbuffer[7] / (1.0f + k * FMOD_FABS(inbuffer[7]));
                inbuffer += 8;
                outbuffer += 8;
                len--;
            }

            len = (length * inchannels) & 7;
            while (len)
            {
                outbuffer[0] = kplus1 * inbuffer[0] / (1.0f + k * FMOD_FABS(inbuffer[0]));
                inbuffer++;
                outbuffer++;
                len--;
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
FMOD_RESULT DSPDistortion::setParameterInternal(int index, float value)
{
    mLevel = value;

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
FMOD_RESULT DSPDistortion::getParameterInternal(int index, float *value, char *valuestr)
{
    *value = mLevel;
    sprintf(valuestr, "%.02f", mLevel);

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
FMOD_RESULT F_CALLBACK DSPDistortion::createCallback(FMOD_DSP_STATE *dsp)
{
    DSPDistortion *distortion = (DSPDistortion *)dsp;

    return distortion->createInternal();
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
FMOD_RESULT F_CALLBACK DSPDistortion::releaseCallback(FMOD_DSP_STATE *dsp)
{
    DSPDistortion *distortion = (DSPDistortion *)dsp;

    return distortion->releaseInternal();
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
FMOD_RESULT F_CALLBACK DSPDistortion::resetCallback(FMOD_DSP_STATE *dsp)
{
    DSPDistortion *distortion = (DSPDistortion *)dsp;

    return distortion->resetInternal();
}

#endif // !PLATFORM_PS3_SPU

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
FMOD_RESULT F_CALLBACK DSPDistortion::readCallback(FMOD_DSP_STATE *dsp, float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{
    DSPDistortion *distortion = (DSPDistortion *)dsp;

    return distortion->readInternal(inbuffer, outbuffer, length, inchannels, outchannels);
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
FMOD_RESULT F_CALLBACK DSPDistortion::setParameterCallback(FMOD_DSP_STATE *dsp, int index, float value)
{
    DSPDistortion *distortion = (DSPDistortion *)dsp;

    return distortion->setParameterInternal(index, value);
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
FMOD_RESULT F_CALLBACK DSPDistortion::getParameterCallback(FMOD_DSP_STATE *dsp, int index, float *value, char *valuestr)
{
    DSPDistortion *distortion = (DSPDistortion *)dsp;

    return distortion->getParameterInternal(index, value, valuestr);
}

#endif // !PLATFORM_PS3_SPU

}

#endif
