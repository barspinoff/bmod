#ifndef _FMOD_OUTPUT_ASIO_H
#define _FMOD_OUTPUT_ASIO_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_ASIO

#include <Windows.h>
#include <mmreg.h>

#include "asio/asiosys.h"
#include "asio/asio.h"
#include "asio/asiodrivers.h"

#include "fmod_outputi.h"
#include "fmod_channel_stream.h"

#include "fmod_codec_wav.h"

namespace FMOD
{

	class OutputASIO : public Output
	{
	protected:

		AsioDrivers* mHandle;
		long mInputChannels;
		long mOutputChannels;
		long mBufferMinSize;
		long mBufferMaxSize;
		long mBufferPreferredSize;
		long mBufferGranularity;
		bool mPostOutput;
		float* mInterleavedBuffer;
#ifdef FMOD_SUPPORT_RECORDING
		float* mRecordBuffer;
		long mRecordPosition;
		bool mRecordLoop;
		SoundI* mRecordSound;
		FMOD_SOUND_FORMAT mRecordFormat;
		long mRecordBufferLength;
#endif
		ASIOCallbacks mCallbacks;
		ASIOBufferInfo* mBufferInfo;
		ASIOChannelInfo* mChannelInfo;

	public:

		ASIOTime* updateMixer(ASIOTime* timeInfo, long index, ASIOBool processNow);
		static void bufferSwitch(long index, ASIOBool processNow);
		static void sampleRateChanged(ASIOSampleRate sRate);
		static long asioMessage(long selector, long value, void* message, double* opt);
		static ASIOTime* bufferSwitchTimeInfo(ASIOTime* timeInfo, long index, ASIOBool processNow);

		FMOD_RESULT getNumDrivers(int* numDrivers);
		FMOD_RESULT getDriverName(int id, char* name, int namelen);
		FMOD_RESULT getDriverCaps(int id, FMOD_CAPS* caps);
		FMOD_RESULT init(int selecteddriver, FMOD_INITFLAGS flags, int* outputrate, int outputchannels, FMOD_SOUND_FORMAT* outputformat, int dspbufferlength, int dspnumbuffers, void* extradriverdata);
		FMOD_RESULT close();
		FMOD_RESULT start();
		FMOD_RESULT stop();
		FMOD_RESULT getHandle(void** handle);
#ifdef FMOD_SUPPORT_RECORDING
		FMOD_RESULT recordGetNumDrivers(int* numdrivers);
		FMOD_RESULT recordGetDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid);
		FMOD_RESULT recordStart(FMOD_RECORDING_INFO* recordinfo, Sound* sound, int loop);
		FMOD_RESULT recordStop(FMOD_RECORDING_INFO* recordinfo);
		FMOD_RESULT recordGetPosition(FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm);
		FMOD_RESULT recordLock(FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);
		FMOD_RESULT recordUnlock(FMOD_RECORDING_INFO* recordinfo, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2);
#endif

		static FMOD_OUTPUT_DESCRIPTION_EX* getDescriptionEx();

		static FMOD_RESULT F_CALLBACK getNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numDrivers);
		static FMOD_RESULT F_CALLBACK getDriverNameCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int nameLen);
		static FMOD_RESULT F_CALLBACK getDriverCapsCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_CAPS* caps);
		static FMOD_RESULT F_CALLBACK initCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_INITFLAGS flags, int* outputRate, int outputChannels, FMOD_SOUND_FORMAT* outputFormat, int dspBufferLength, int dspNumBuffers, void* extraDriverData);
		static FMOD_RESULT F_CALLBACK closeCallback(FMOD_OUTPUT_STATE* output);
		static FMOD_RESULT F_CALLBACK startCallback(FMOD_OUTPUT_STATE* output);
		static FMOD_RESULT F_CALLBACK stopCallback(FMOD_OUTPUT_STATE* output);
		static FMOD_RESULT F_CALLBACK getHandleCallback(FMOD_OUTPUT_STATE* output, void** handle);

#ifdef FMOD_SUPPORT_RECORDING
		static FMOD_RESULT F_CALLBACK recordGetNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numdrivers);
		static FMOD_RESULT F_CALLBACK recordGetDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int namelen, FMOD_GUID* guid);
		static FMOD_RESULT F_CALLBACK recordStartCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, FMOD::Sound* sound, int loop);
		static FMOD_RESULT F_CALLBACK recordStopCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo);
		static FMOD_RESULT F_CALLBACK recordGetPositionCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm);
		static FMOD_RESULT F_CALLBACK recordLockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);
		static FMOD_RESULT F_CALLBACK recordUnlockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2);
#endif
	};
};

#endif /* FMOD_SUPPORT_ASIO */

#endif /* _FMOD_OUTPUT_ASIO_H */
