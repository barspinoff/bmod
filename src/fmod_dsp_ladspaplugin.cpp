#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_LADSPA

#include "fmod.h"
#include "fmod_dspi.h"
#include "fmod_dsp_ladspaplugin.h"
#include "fmod_memory.h"
#include "fmod_os_misc.h"
#include "fmod_systemi.h"

namespace FMOD
{

FMOD_DSP_DESCRIPTION_EX dspLADSPAplugin;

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
        return DSPLADSPAPlugin::getDescriptionEx();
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
    Win32

	[SEE_ALSO]
]
*/
FMOD_DSP_DESCRIPTION_EX *DSPLADSPAPlugin::getDescriptionEx()
{
    FMOD_memset(&dspLADSPAplugin, 0, sizeof(FMOD_DSP_DESCRIPTION_EX));

    // name is stamped in later.
    dspLADSPAplugin.create             = DSPLADSPAPlugin::createCallback;
    dspLADSPAplugin.release            = DSPLADSPAPlugin::releaseCallback;
    dspLADSPAplugin.reset              = DSPLADSPAPlugin::resetCallback;
    dspLADSPAplugin.read               = DSPLADSPAPlugin::readCallback;

    dspLADSPAplugin.setparameter       = DSPLADSPAPlugin::setParameterCallback;
    dspLADSPAplugin.getparameter       = DSPLADSPAPlugin::getParameterCallback;

    dspLADSPAplugin.mType              = FMOD_DSP_TYPE_LADSPAPLUGIN;
    dspLADSPAplugin.mCategory          = FMOD_DSP_CATEGORY_FILTER;
    dspLADSPAplugin.mSize              = sizeof(DSPLADSPAPlugin);

    return &dspLADSPAplugin;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPLADSPAPlugin::createInternal()
{
    unsigned int             buffersize;
    int                      count, samplerate;
    LADSPA_Descriptor       *psDescriptor = (LADSPA_Descriptor *)mDescription.mAEffect;
    static LADSPA_Data       fDummyControlOutput;
    int inindex = 0, outindex = 0;
    int handleindex, numin, numout;

    init();

    /*
        Initialise the plugin
    */
    mSystem->getDSPBufferSize(&buffersize, 0);
    mSystem->getSoftwareFormat(&samplerate, 0, &numout, &numin, 0, 0);

    mNumInputsOutputs = 0;

    for (count = 0; count < (int)psDescriptor->PortCount; count++) 
    {
        LADSPA_PortDescriptor iPortDescriptor = psDescriptor->PortDescriptors[count];
      
        if (LADSPA_IS_PORT_INPUT(iPortDescriptor) && LADSPA_IS_PORT_AUDIO(iPortDescriptor))
        {
            mNumInputsOutputs++;
        }     
    }

    if (numin > numout)
    {
        numout = numin;
    }
    
    mNumHandles = numout / mNumInputsOutputs;

    /*
        Allocate memory for the deinterleaved buffers
    */
    for (count = 0; count < numout; count ++)
    {
        mDeInterleavedInputBuffer[count] = (float *)FMOD_Memory_Alloc(sizeof(float) * buffersize);
        if (!mDeInterleavedInputBuffer[count])
        {
            return FMOD_ERR_MEMORY;
        }
    }

    for (count = 0; count < numout; count ++)
    {
        mDeInterleavedOutputBuffer[count] = (float *)FMOD_Memory_Alloc(sizeof(float) * buffersize);
        if (!mDeInterleavedOutputBuffer[count])
        {
            return FMOD_ERR_MEMORY;
        }
    }
   
    if (mDescription.numparameters > 0)
    {
        mControlValue = (LADSPA_Data *)FMOD_Memory_Calloc(sizeof(LADSPA_Data) * mDescription.numparameters);
        if (!mControlValue)
        {
            return FMOD_ERR_MEMORY;
        }

        for (count = 0; count < mDescription.numparameters; count++)
        {
            FMOD_RESULT result;

            result = setParameter(count, mDescription.paramdesc[count].defaultval);
            if (result != FMOD_OK)
            {
                return result;
            }
        }        
    }
    
    for (handleindex = 0; handleindex < mNumHandles; handleindex++)
    {
        int controlindex = 0;
        
        mHandle[handleindex] = psDescriptor->instantiate(psDescriptor, samplerate);
        if (!mHandle[handleindex])
        {
            return FMOD_ERR_PLUGIN;
        }
        
        for (count = 0; count < (int)psDescriptor->PortCount; count++) 
        {
            LADSPA_PortDescriptor iPortDescriptor = psDescriptor->PortDescriptors[count];
          
            if (LADSPA_IS_PORT_CONTROL(iPortDescriptor)) 
            {           
	            if (LADSPA_IS_PORT_INPUT(iPortDescriptor))
	            {
	                psDescriptor->connect_port(mHandle[handleindex], count, &mControlValue[controlindex++]);
	            }
    	
    	        if (LADSPA_IS_PORT_OUTPUT(iPortDescriptor))	  
    	        {
    	            psDescriptor->connect_port(mHandle[handleindex],count, &fDummyControlOutput);
    	        }
            }
            else
            {
                if (LADSPA_IS_PORT_INPUT(iPortDescriptor) && LADSPA_IS_PORT_AUDIO(iPortDescriptor))
                {
                    psDescriptor->connect_port(mHandle[handleindex],count, mDeInterleavedInputBuffer[inindex++]);
                }
              
                if (LADSPA_IS_PORT_OUTPUT(iPortDescriptor) && LADSPA_IS_PORT_AUDIO(iPortDescriptor)) 
                {
                    psDescriptor->connect_port(mHandle[handleindex], count, mDeInterleavedOutputBuffer[outindex++]);
                }
            }
        }

        psDescriptor->activate(mHandle[handleindex]);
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
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPLADSPAPlugin::releaseInternal()
{
    const LADSPA_Descriptor *psDescriptor = (LADSPA_Descriptor *)mDescription.mAEffect;
    int count, handleindex;

    for (handleindex = 0; handleindex < mNumHandles; handleindex++)
    {
        psDescriptor->deactivate(mHandle[handleindex]);
        psDescriptor->cleanup(mHandle[handleindex]);
    }
    
    for (count = 0; count < DSP_MAXLEVELS_MAX; count++)
    {
        if (mDeInterleavedInputBuffer[count])
        {
            FMOD_Memory_Free(mDeInterleavedInputBuffer[count]);
            mDeInterleavedInputBuffer[count] = 0;
        }
        if (mDeInterleavedOutputBuffer[count])
        {
            FMOD_Memory_Free(mDeInterleavedOutputBuffer[count]);
            mDeInterleavedOutputBuffer[count] = 0;
        }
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
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPLADSPAPlugin::resetInternal()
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
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPLADSPAPlugin::readInternal(float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{
    const LADSPA_Descriptor *psDescriptor = (LADSPA_Descriptor *)mDescription.mAEffect;
    unsigned int count;
    int channelin, channelout, handleindex;

    if (!inbuffer)
    {
        return FMOD_OK;
    }

	if (!(speakermask & ((1 << outchannels)-1)))
	{
		FMOD_memcpy(outbuffer, inbuffer, length * outchannels * sizeof(float));
        return FMOD_OK;	
	}

    channelin = 0;
    channelout = 0;
    
    for (handleindex = 0; handleindex < mNumHandles && channelin < inchannels && channelout < outchannels; handleindex++)
    {
        int input, output;
        
        /*
            Copy from the interleaved FMOD buffer to the ladspa deinterleaved buffer.
        */
        for (input = 0; input < mNumInputsOutputs && input < inchannels; input++)
        {
            int len = length >> 2;
            float *destptr = mDeInterleavedInputBuffer[channelin+input];
            float *srcptr = inbuffer + channelin + input;
            
            while (len)
            {
                destptr[0] = *srcptr; srcptr += inchannels;
                destptr[1] = *srcptr; srcptr += inchannels;
                destptr[2] = *srcptr; srcptr += inchannels;
                destptr[3] = *srcptr; srcptr += inchannels;
                len --;
                destptr+=4;
            }

            len = length & 3;
            while (len)
            {
                destptr[0] = *srcptr; srcptr += inchannels;
                destptr++;
                len --;
            }
        }
                
        /*
            Run the plugin.
        */
        psDescriptor->run(mHandle[handleindex], length);

        /*
            Copy from the ladspa deinterleaved buffer to the interleaved FMOD buffer.
        */
        for (output = 0; output < mNumInputsOutputs && output < outchannels; output++)
        {
            if (!((1 << channelout) & speakermask))
            {
                for (count = 0; count < length; count++)
                {                
                    outbuffer[count * outchannels + channelout] = inbuffer[count * inchannels + channelin];
                }
            }
            else
            {
                int len = length >> 2;
                float *srcptr = mDeInterleavedOutputBuffer[channelout+output];
                float *destptr = outbuffer + channelout + output;
                
                while (len)
                {
                    *destptr = srcptr[0]; destptr += outchannels;
                    *destptr = srcptr[1]; destptr += outchannels;
                    *destptr = srcptr[2]; destptr += outchannels;
                    *destptr = srcptr[3]; destptr += outchannels;
                    len --;
                    srcptr+=4;
                }

                len = length & 3;
                while (len)
                {
                    *destptr = srcptr[0]; destptr += outchannels;
                    len --;
                    srcptr++;
                }
            }
        }
        
        channelin += mNumInputsOutputs;      
        channelout += mNumInputsOutputs;
    }

    /*
        Just copy the remaining channels across unfiltered
    */    
    for (; channelout < outchannels && channelin < inchannels; channelout++,channelin++)
    {
        for (count = 0; count < length; count++)
        {
            outbuffer[count * outchannels + channelout] = inbuffer[count * inchannels + channelin];
        }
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
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPLADSPAPlugin::setParameterInternal(int index, float value)
{
    mControlValue[index] = value;

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT DSPLADSPAPlugin::getParameterInternal(int index, float *value, char *valuestr)
{
    *value = mControlValue[index];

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
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK DSPLADSPAPlugin::createCallback(FMOD_DSP_STATE *dsp)
{
    DSPLADSPAPlugin *LADSPA = (DSPLADSPAPlugin *)dsp;

    return LADSPA->createInternal();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK DSPLADSPAPlugin::releaseCallback(FMOD_DSP_STATE *dsp)
{
    DSPLADSPAPlugin *LADSPA = (DSPLADSPAPlugin *)dsp;

    return LADSPA->releaseInternal();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK DSPLADSPAPlugin::resetCallback(FMOD_DSP_STATE *dsp)
{
    DSPLADSPAPlugin *LADSPA = (DSPLADSPAPlugin *)dsp;

    return LADSPA->resetInternal();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK DSPLADSPAPlugin::readCallback(FMOD_DSP_STATE *dsp, float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels)
{
    DSPLADSPAPlugin *LADSPA = (DSPLADSPAPlugin *)dsp;

    return LADSPA->readInternal(inbuffer, outbuffer, length, inchannels, outchannels);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK DSPLADSPAPlugin::setParameterCallback(FMOD_DSP_STATE *dsp, int index, float value)
{
    DSPLADSPAPlugin *LADSPA = (DSPLADSPAPlugin *)dsp;

    return LADSPA->setParameterInternal(index, value);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK DSPLADSPAPlugin::getParameterCallback(FMOD_DSP_STATE *dsp, int index, float *value, char *valuestr)
{
    DSPLADSPAPlugin *LADSPA = (DSPLADSPAPlugin *)dsp;

    return LADSPA->getParameterInternal(index, value, valuestr);
}

}

#endif
