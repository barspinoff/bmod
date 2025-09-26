#ifndef _FMOD_DSP_LADSPAPLUGIN_H
#define _FMOD_DSP_LADSPAPLUGIN_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_LADSPA

#include "fmod.h"
#include "fmod_dsp_filter.h"
#include "fmod_os_misc.h"

#include "../lib/ladspa/ladspa.h"

namespace FMOD
{   
    class DSPLADSPAPlugin : public DSPFilter
    {
      private:

        LADSPA_Data    *mControlValue;
        float          *mDeInterleavedInputBuffer[DSP_MAXLEVELS_MAX];
        float          *mDeInterleavedOutputBuffer[DSP_MAXLEVELS_MAX];
        int             mNumInputsOutputs;
        LADSPA_Handle   mHandle[DSP_MAXLEVELS_MAX];
        int             mNumHandles;

        FMOD_RESULT     createInternal();
        FMOD_RESULT     releaseInternal();
        FMOD_RESULT     resetInternal();
        FMOD_RESULT     readInternal(float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels);
        FMOD_RESULT     setParameterInternal(int index, float value);
        FMOD_RESULT     getParameterInternal(int index, float *value, char *valuestr);

      public:
        
        static FMOD_DSP_DESCRIPTION_EX *getDescriptionEx();        

        static FMOD_RESULT F_CALLBACK createCallback(FMOD_DSP_STATE *dsp);
        static FMOD_RESULT F_CALLBACK releaseCallback(FMOD_DSP_STATE *dsp);
        static FMOD_RESULT F_CALLBACK resetCallback(FMOD_DSP_STATE *dsp);
        static FMOD_RESULT F_CALLBACK readCallback(FMOD_DSP_STATE *dsp, float *inbuffer, float *outbuffer, unsigned int length, int inchannels, int outchannels);
        static FMOD_RESULT F_CALLBACK setParameterCallback(FMOD_DSP_STATE *dsp, int index, float value);
        static FMOD_RESULT F_CALLBACK getParameterCallback(FMOD_DSP_STATE *dsp, int index, float *value, char *valuestr);

    };
}

#endif

#endif  

