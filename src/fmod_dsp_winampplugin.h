#ifndef _FMOD_DSP_WINAMPPLUGIN_H
#define _FMOD_DSP_WINAMPPLUGIN_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_WINAMPPLUGIN

#include "fmod_dsp_filter.h"
#include "../lib/winamp/dsp.h"

namespace FMOD
{

	class DSPWinampPlugin : DSPFilter
	{
		friend class PluginFactory;

		winampDSPModule* mEffect;

		static short* mEffectBuffer;
		static int mEffectBufferCount;

	public:
		FMOD_RESULT readInternal(float* inbuffer, float* outbuffer, int length, int inchannels, int outchannels);
		FMOD_RESULT create();
		FMOD_RESULT release();
		FMOD_RESULT config(void* hwnd, int show);

		static FMOD_RESULT F_CALLBACK createCallback(FMOD_DSP_STATE* dsp);
		static FMOD_RESULT F_CALLBACK releaseCallback(FMOD_DSP_STATE* dsp);
		static FMOD_RESULT F_CALLBACK resetCallback(FMOD_DSP_STATE* dsp);
		static FMOD_RESULT F_CALLBACK readCallback(FMOD_DSP_STATE* dsp, float* inbuffer, float* outbuffer, int length, int inchannels, int outchannels);
		
		static FMOD_RESULT F_CALLBACK setParameterCallback(FMOD_DSP_STATE* dsp_state, int index, float value);
		static FMOD_RESULT F_CALLBACK getParameterCallback(FMOD_DSP_STATE* dsp_state, int index, float* value, char* valuestr);
		static FMOD_RESULT F_CALLBACK configCallback(FMOD_DSP_STATE* dsp, void* hwnd, int show);

		static FMOD_DSP_DESCRIPTION_EX* getDescriptionEx();
	};

}

#endif

#endif // _FMOD_DSP_WINAMPPLUGIN_H