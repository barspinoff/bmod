#ifndef _FMOD_OUTPUT_WINMM_H
#define _FMOD_OUTPUT_WINMM_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_WINMM

#include <Windows.h>
#include <mmreg.h>

#include "fmod_outputi.h"
#include "fmod_output_polled.h"
#include "fmod_channel_stream.h"

#include "fmod_codec_wav.h"

const int WINMM_OUTPUT_BLOCKS = 1;
const int WINMM_INPUT_BLOCKS = 100;

namespace FMOD
{
	extern FMOD_GUID FMOD_KSDATAFORMAT_SUBTYPE_PCM;
	extern FMOD_GUID FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;

	struct SoundBlock
	{
		wavehdr_tag wavehdr;
		char* data;
	};

	class OutputWinMM : public OutputPolled
	{
	protected:

		bool mCoInitialized;
		HWAVEOUT mHandle;
		bool mRunning;
		char* mBuffer;
		SoundBlock mBlock[WINMM_OUTPUT_BLOCKS];
		int mNumBlocks;
		unsigned int mBlockLengthBytes;
#ifdef FMOD_SUPPORT_RECORDING
		HWAVEIN mRecordHandle;
		Thread mRecordThread;
		bool mRecording;
		int mRecordCurrentBlock;
		int mRecordNextBlock;
		SoundBlock mRecordBlock[WINMM_INPUT_BLOCKS];
		char* mRecordData;
		unsigned int mRecordBlockLenBytes;
		int mRecordBlockAlign;
#endif

	public:
		static FMOD_OUTPUT_DESCRIPTION_EX* getDescriptionEx();

		FMOD_RESULT getNumDrivers(int* numdrivers);
		FMOD_RESULT getDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid);
		FMOD_RESULT getDriverInfoW(int id, short* name, int namelen, FMOD_GUID* guid);
		// must be int
		FMOD_RESULT testFormat(int id, FMOD_SOUND_FORMAT format, int channels);
		FMOD_RESULT getDriverCaps(int id, unsigned int* caps);
		FMOD_RESULT init(int selecteddriver, FMOD_INITFLAGS flags, int* outputrate, int outputchannels, FMOD_SOUND_FORMAT* outputformat, int dspbufferlength, int dspnumbuffers, void* extradriverdata);
		FMOD_RESULT close();
		FMOD_RESULT getHandle(void** handle);
		FMOD_RESULT start();
		FMOD_RESULT stop();
		FMOD_RESULT getPosition(unsigned int* pcm);
		FMOD_RESULT lock(unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);
		//FMOD_RESULT getDriverCapsEx(int id, FMOD_CAPS *caps, int *controlPanelOutputRate, FMOD_SPEAKERMODE *controlPanelSpeakerMode, int *totalhwchannels);

		
#ifdef FMOD_SUPPORT_RECORDING
		// record methods
		FMOD_RESULT recordThread();
		static void recordThreadCallback(OutputWinMM* data);
		static void F_CALLBACK recordCallback(HWAVEIN hwi, unsigned int uMsg, OutputWinMM* dwInstance, unsigned int dwParam1, unsigned int dwParam2);
		// must be int
		FMOD_RESULT recordGetNumDrivers(int* numdrivers);
		FMOD_RESULT recordGetDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid);
		FMOD_RESULT recordGetDriverInfoW(int id, __int16* name, int namelen, FMOD_GUID* guid);
		FMOD_RESULT recordStart(FMOD_RECORDING_INFO* recordinfo, Sound* sound, bool loop);
		FMOD_RESULT recordStop(FMOD_RECORDING_INFO* recordinfo);
		FMOD_RESULT recordGetPosition(FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm);
		FMOD_RESULT recordLock(FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);
#endif


		static FMOD_RESULT F_CALLBACK getNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numdrivers);
		static FMOD_RESULT F_CALLBACK getDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int namelen, FMOD_GUID* guid);
		static FMOD_RESULT F_CALLBACK getDriverInfoWCallback(FMOD_OUTPUT_STATE* output, int id, short* name, int namelen, FMOD_GUID* guid);
		static FMOD_RESULT F_CALLBACK getDriverCapsCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_CAPS* caps);
		static FMOD_RESULT F_CALLBACK initCallback(FMOD_OUTPUT_STATE* output, int selecteddriver, FMOD_INITFLAGS flags, int* outputrate, int outputchannels, FMOD_SOUND_FORMAT* outputformat, int dspbufferlength, int dspnumbuffers, void* extradriverdata);
		static FMOD_RESULT F_CALLBACK closeCallback(FMOD_OUTPUT_STATE* output);
		static FMOD_RESULT F_CALLBACK startCallback(FMOD_OUTPUT_STATE* output);
		static FMOD_RESULT F_CALLBACK stopCallback(FMOD_OUTPUT_STATE* output);
		static FMOD_RESULT F_CALLBACK getHandleCallback(FMOD_OUTPUT_STATE* output, void** handle);
		static FMOD_RESULT F_CALLBACK getPositionCallback(FMOD_OUTPUT_STATE* output, unsigned int* pcm);
		static FMOD_RESULT F_CALLBACK lockCallback(FMOD_OUTPUT_STATE* output, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);

#ifdef FMOD_SUPPORT_RECORDING
		static FMOD_RESULT F_CALLBACK recordGetNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numdrivers);
		static FMOD_RESULT F_CALLBACK recordGetDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int namelen, FMOD_GUID* guid);
		static FMOD_RESULT F_CALLBACK recordGetDriverInfoWCallback(FMOD_OUTPUT_STATE* output, int id, __int16* name, int namelen, FMOD_GUID* guid);
		static FMOD_RESULT F_CALLBACK recordStartCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, Sound* sound, int loop);
		static FMOD_RESULT F_CALLBACK recordStopCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo);
		static FMOD_RESULT F_CALLBACK recordGetPositionCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm);
		static FMOD_RESULT F_CALLBACK recordLockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);
#endif
	};
}

#endif /* FMOD_SUPPORT_WINMM */

#endif /* _FMOD_OUTPUT_WINMM_H */

