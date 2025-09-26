#ifndef _FMOD_OUTPUT_DSOUND_H
#define _FMOD_OUTPUT_DSOUND_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_DSOUND

#include <Windows.h>
#include <dsound.h>
#include <mmreg.h>

#include "fmod_outputi.h"
#include "fmod_output_polled.h"
#include "fmod_channel_stream.h"

#include "fmod_codec_wav.h"

enum FMOD_INFO
{
    FMOD_INFO_SAMPLERATE,
    FMOD_INFO_DSPBUFFERLENGTH,
    FMOD_INFO_DSPNUMBUFFERS,
    FMOD_INFO_MIXERRUNNING,
    FMOD_INFO_CHANNELCOUNT
};

const int DSOUND_MIN_BUFFERS = 500;

namespace FMOD
{
	struct FMOD_DSoundRecordMembers
	{
		IDirectSoundCapture *mDirectSoundCapture;
		IDirectSoundCaptureBuffer *mDirectSoundCaptureBuffer;
	};

	extern FMOD_GUID FMOD_KSDATAFORMAT_SUBTYPE_PCM;
	extern FMOD_GUID FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;

    class OutputDSound : public OutputPolled
    {
        DECLARE_MEMORYTRACKER_NONVIRTUAL

	protected:      

		bool mDLLInitialized;
		bool mCoInitialized;
		bool mGlobalFocus;
		unsigned int mInitFlags;
		bool mNeedsReset;
		int mDirectXVersion;
		HMODULE mDSoundModule;
		HRESULT(WINAPI *mDirectSoundCreate)(const GUID *, IDirectSound8 **, IUnknown *);
		int(WINAPI *mDirectSoundEnumerate)(int(WINAPI *)(GUID *, const wchar_t *, const wchar_t *, void *), void *);
		IDirectSound8 *mDirectSound;
		int(WINAPI *mDirectSoundCaptureEnumerate)(int(WINAPI *)(GUID *, const wchar_t *, const wchar_t *, void *), void *);
		HRESULT(WINAPI *mDirectSoundCaptureCreate)(const GUID *, IDirectSoundCapture **, IUnknown *);
		FMOD_CODEC_WAVEFORMAT mWaveFormat;
		unsigned int mBufferLength;
		unsigned int mNumBuffers;
		unsigned int mLength;
		unsigned int mLengthBytes;
		IDirectSoundBuffer *mBuffer;
		FMOD_SPEAKERMODE mSpeakerMode;
		int mNumDrivers;
		__int16 *mDriverName[FMOD_OUTPUT_MAXDRIVERS];
		GUID mGUID[FMOD_OUTPUT_MAXDRIVERS];
#ifdef FMOD_SUPPORT_RECORDING
		int mRecordNumDrivers;
		__int16 *mRecordDriverName[FMOD_OUTPUT_MAXDRIVERS];
		GUID mRecordGUID[FMOD_OUTPUT_MAXDRIVERS];
#endif

	public:

        FMOD_RESULT getNumDrivers(int *numDrivers);
        FMOD_RESULT getDriverInfo(int id, char *name, int nameLen, FMOD_GUID *guid);
		//FMOD_RESULT getDriverCapsEx(int id, FMOD_CAPS *caps, int *controlPanelOutputRate, FMOD_SPEAKERMODE *controlPanelSpeakerMode, int *totalhwchannels);
        FMOD_RESULT init(int selecteddriver, FMOD_INITFLAGS flags, int *outputrate, int outputchannels, FMOD_SOUND_FORMAT *outputformat, FMOD_SPEAKERMODE *speakermode, int dspbufferlength, int dspnumbuffers, int *hwchannels, void *extradriverdata);
	    FMOD_RESULT close();

		FMOD_RESULT getDriverInfoW(int driver, short *name, int namelen, FMOD_GUID *guid);
		FMOD_RESULT getHandle(void** handle);
		FMOD_RESULT stop();
		FMOD_RESULT lock(unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);
		FMOD_RESULT update();
		FMOD_RESULT unlock(BYTE *ptr1, BYTE *ptr2, unsigned int len1, unsigned int len2);
		FMOD_RESULT getDriverCapsEx(int id, unsigned int *caps, int *controlpaneloutputrate, FMOD_SPEAKERMODE *controlpanelspeakermode, int *totalhwchannels);
		FMOD_RESULT start();
		FMOD_RESULT getPosition(unsigned int *pcm);

#ifdef FMOD_SUPPORT_RECORDING
		// record methods
		FMOD_RESULT recordEnumerate();
		int recordGetNumDrivers(int *numdrivers);
		FMOD_RESULT recordGetDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid);
		FMOD_RESULT recordGetDriverInfoW(int id, __int16* name, int namelen, FMOD_GUID* guid);
		FMOD_RESULT recordStart(FMOD_RECORDING_INFO* recordinfo, Sound* sound, bool loop);
		FMOD_RESULT recordStop(FMOD_RECORDING_INFO* recordinfo);
		FMOD_RESULT recordGetPosition(FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm);
		FMOD_RESULT recordLock(FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);
		FMOD_RESULT recordUnlock(FMOD_RECORDING_INFO* recordinfo, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2);
#endif


		FMOD_RESULT registerDLL();
		FMOD_RESULT enumerate();

		static BOOL WINAPI FMOD_Output_DSound_EnumProc(GUID* lpGUID, const wchar_t* lpszDesc, const wchar_t* lpszDrvName, OutputDSound* lpContext);
#ifdef FMOD_SUPPORT_RECORDING
		static BOOL WINAPI FMOD_Output_DSound_RecordEnumProc(GUID* lpGUID, const wchar_t* lpszDesc, const wchar_t* lpszDrvName, OutputDSound* lpContext);
#endif

        
        static FMOD_OUTPUT_DESCRIPTION_EX *getDescriptionEx();

		static FMOD_RESULT F_CALLBACK getNumDriversCallback(FMOD_OUTPUT_STATE *output, int *numDrivers);
		static FMOD_RESULT F_CALLBACK getDriverInfoCallback(FMOD_OUTPUT_STATE *output, int id, char *name, int nameLen, FMOD_GUID *guid);
		static FMOD_RESULT F_CALLBACK getDriverInfoWCallback(FMOD_OUTPUT_STATE *output, int id, short *name, int nameLen, FMOD_GUID *guid);
		static FMOD_RESULT F_CALLBACK getDriverCapsExCallback(FMOD_OUTPUT_STATE *output, int id, FMOD_CAPS *caps, int *controlPanelOutputRate, FMOD_SPEAKERMODE *controlPanelspeakerMode, int *totalhwchannels);
		static FMOD_RESULT F_CALLBACK initExCallback(FMOD_OUTPUT_STATE *output, int id, FMOD_INITFLAGS flags, int *outputRate, int outputChannels, FMOD_SOUND_FORMAT *outputFormat, FMOD_SPEAKERMODE *speakermode, int dspBufferLength, int dspNumBuffers, int *hwchannels, void *extraDriverData);
		static FMOD_RESULT F_CALLBACK closeCallback(FMOD_OUTPUT_STATE *output);
		static FMOD_RESULT F_CALLBACK stopCallback(FMOD_OUTPUT_STATE *output);
		static FMOD_RESULT F_CALLBACK getPositionCallback(FMOD_OUTPUT_STATE *output, unsigned int *pcm);
		static FMOD_RESULT F_CALLBACK startCallback(FMOD_OUTPUT_STATE *output);
		static FMOD_RESULT F_CALLBACK getHandleCallback(FMOD_OUTPUT_STATE *output, void **handle);
		static FMOD_RESULT F_CALLBACK lockCallback(FMOD_OUTPUT_STATE *output, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2);
		static FMOD_RESULT F_CALLBACK unlockCallback(FMOD_OUTPUT_STATE *output, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2);
		static FMOD_RESULT F_CALLBACK updateCallback(FMOD_OUTPUT_STATE *output);
#ifdef FMOD_SUPPORT_MEMORYTRACKER
		static FMOD_RESULT F_CALLBACK getMemoryUsedCallback(FMOD_OUTPUT_STATE *output, MemoryTracker *tracker);
#endif        
#ifdef FMOD_SUPPORT_RECORDING
		static FMOD_RESULT F_CALLBACK recordGetNumDriversCallback(FMOD_OUTPUT_STATE *output, int *numdrivers);
		static FMOD_RESULT F_CALLBACK recordGetDriverInfoCallback(FMOD_OUTPUT_STATE *output, int id, char *name, int namelen, FMOD_GUID *guid);
		static FMOD_RESULT F_CALLBACK recordGetDriverInfoWCallback(FMOD_OUTPUT_STATE *output, int id, __int16 *name, int namelen, FMOD_GUID *guid);
		static FMOD_RESULT F_CALLBACK recordStartCallback(FMOD_OUTPUT_STATE *output, FMOD_RECORDING_INFO *recordinfo, Sound *sound, int loop);
		static FMOD_RESULT F_CALLBACK recordStopCallback(FMOD_OUTPUT_STATE *output, FMOD_RECORDING_INFO *recordinfo);
		static FMOD_RESULT F_CALLBACK recordGetPositionCallback(FMOD_OUTPUT_STATE *output, FMOD_RECORDING_INFO *recordinfo, unsigned int *pcm);
		static FMOD_RESULT F_CALLBACK recordLockCallback(FMOD_OUTPUT_STATE *output, FMOD_RECORDING_INFO *recordinfo, unsigned int offset, unsigned int length, void **ptr1, void **ptr2, unsigned int *len1, unsigned int *len2);
		static FMOD_RESULT F_CALLBACK recordUnlockCallback(FMOD_OUTPUT_STATE *output, FMOD_RECORDING_INFO *recordinfo, void *ptr1, void *ptr2, unsigned int len1, unsigned int len2);
#endif
    };
}

#endif /* FMOD_SUPPORT_DSOUND */

#endif /* _FMOD_OUTPUT_DSOUND_H */

