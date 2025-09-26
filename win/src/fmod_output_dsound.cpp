#include "fmod_settings.h"


#ifdef FMOD_SUPPORT_DSOUND

#include "fmod.h"
#include "fmod_output_dsound.h"
#include "fmod_systemi.h"
#include "fmod_file_disk.h"
#include "fmod_stringw.h"


namespace FMOD
{
	FMOD_OUTPUT_DESCRIPTION_EX dsoundoutput;

	FMOD_RESULT OutputDSound::registerDLL()
	{
		if (mDLLInitialized)
			return FMOD_OK;

		Plugin::init();
		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::registerDLL", "Register DLL\n"));

		if (!mDSoundModule)
			mDSoundModule = LoadLibrary("dsound.dll");

		mDirectXVersion = 3;
		mDirectSoundCreate = (decltype(mDirectSoundCreate))GetProcAddress(mDSoundModule, "DirectSoundCreate8");

		if (mDirectSoundCreate)
			mDirectXVersion = 8;
		else
		{
			mDirectSoundCreate = (decltype(mDirectSoundCreate))GetProcAddress(mDSoundModule, "DirectSoundCreate");
			
			if (!mDirectSoundCreate)
				return FMOD_ERR_OUTPUT_INIT;
		}

		mDirectSoundEnumerate = (decltype(mDirectSoundEnumerate))GetProcAddress(mDSoundModule, "DirectSoundEnumerateW");

		if (mDirectXVersion >= 8)
		{
			char szPath[MAX_PATH];
			if (GetSystemDirectory(szPath, MAX_PATH))
			{
				FMOD::DiskFile diskfp;

				char szFile[512];
				FMOD_strcpy(szFile, szPath);
				FMOD_strcat(szFile, "\\d3d9.dll");

				diskfp.init(FMOD::OutputPolled::Output::mSystem, 0, 0);

				if (diskfp.open(szFile, 0) == FMOD_OK)
				{
					diskfp.close();
					FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::registerDLL", "Detected DIRECTX 9\n"));
					mDirectXVersion = 9;
				}
				else
				{
					FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::registerDLL", "Detected DIRECTX 8\n"));
				}
			}
		}
		else
		{
			FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::registerDLL", "Detected DIRECTX %d\n", mDirectXVersion));
		}

		mDirectSoundCaptureCreate = (decltype(mDirectSoundCaptureCreate))GetProcAddress(mDSoundModule, "DirectSoundCaptureCreate8");

		if (mDirectSoundCaptureCreate)
			mDirectSoundCaptureCreate = (decltype(mDirectSoundCaptureCreate))GetProcAddress(mDSoundModule, "DirectSoundCaptureCreate");

		mDirectSoundCaptureEnumerate = (decltype(mDirectSoundCaptureEnumerate))GetProcAddress(mDSoundModule, "DirectSoundCaptureEnumerateW");

		mDLLInitialized = true;

		return FMOD_OK;
	}

	BOOL WINAPI OutputDSound::FMOD_Output_DSound_EnumProc(GUID *lpGUID, const wchar_t *lpszDesc, const wchar_t *lpszDrvName, OutputDSound *lpContext)
	{
		OutputDSound *outputdsound;
		
		outputdsound = lpContext;
		
		if (outputdsound->mNumDrivers >= FMOD_OUTPUT_MAXDRIVERS)
			return TRUE;
		if (!lpGUID)
			return TRUE;

		outputdsound->mDriverName[outputdsound->mNumDrivers] = (short*)FMOD_Memory_Calloc(sizeof(wchar_t) * (FMOD_strlenW((short*)lpszDesc) + 1));

		if (outputdsound->mDriverName[outputdsound->mNumDrivers])
		{
			FMOD_strncpyW(outputdsound->mDriverName[outputdsound->mNumDrivers], (short*)lpszDesc, FMOD_strlenW((short*)lpszDesc));
		}

		outputdsound->mGUID[outputdsound->mNumDrivers] = *lpGUID;

		__int16 driverName[256];

		memset(driverName, 0, sizeof(driverName));

		FMOD_strncpyW(driverName, (short*)lpszDesc, sizeof(driverName));
		FMOD_wtoa(driverName);
		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "FMOD_Output_DSound_EnumProc", "Enumerating \"%s\"\n", driverName));
		outputdsound->mNumDrivers++;

		return TRUE;
	}

	FMOD_RESULT OutputDSound::enumerate()
	{
		if (mEnumerated)
			return FMOD_OK;

		FMOD_RESULT systemRet = registerDLL();

		if (systemRet != FMOD_OK)
			return systemRet;

		for (int i = 0; i < mNumDrivers; i++)
		{
			if (mDriverName[i])
				FMOD_Memory_Free(mDriverName[i]);
		}

		mNumDrivers = 0;

		if (mDirectSoundEnumerate)
			mDirectSoundEnumerate((LPDSENUMCALLBACKW)FMOD_Output_DSound_EnumProc, this);

		if (!mNumDrivers || mDriverName[mNumDrivers - 1] != NULL)
		{
			mEnumerated = true;

			return FMOD_OK;
		}

		for (int i = 0; i < mNumDrivers; i++)
		{
			if (mDriverName[i])
				FMOD_Memory_Free(mDriverName[i]);
		}

		return FMOD_ERR_MEMORY;
	}

	/*
	[
	[DESCRIPTION]
	Return the number of attached audio output devices

	[REMARKS]
	]
	*/
	FMOD_RESULT OutputDSound::getNumDrivers(int *numdrivers)
	{
		if (!numdrivers)
			return FMOD_ERR_INVALID_PARAM;

		FMOD_RESULT systemRet;

		if (mEnumerated || (systemRet = enumerate()) == FMOD_OK)
		{
			*numdrivers = mNumDrivers;

			return FMOD_OK;
		}

		return systemRet;
	}

	/*
	[
	[DESCRIPTION]
	Return the name of the output device

	[REMARKS]
	]
	*/
	FMOD_RESULT OutputDSound::getDriverInfo(int driver, char *name, int namelen, FMOD_GUID *guid)
	{
		FMOD_RESULT systemRet;

		if (mEnumerated || (systemRet = enumerate()) == FMOD_OK)
		{
			if (driver < 0 || driver >= mNumDrivers)
				return FMOD_ERR_INVALID_PARAM;

			if (name && namelen >= 1)
			{
				short driverName[256];

				ZeroMemory(driverName, sizeof(driverName));
				FMOD_strncpyW(driverName, mDriverName[driver], 255);
				FMOD_wtoa(driverName);
				FMOD_strncpy(name, (char*)driverName, namelen - 1);
				name[namelen - 1] = 0;
			}

			if (guid)
				*((GUID*)guid) = mGUID[driver];

			return FMOD_OK;
		}

		return systemRet;
	}

	FMOD_RESULT OutputDSound::getDriverInfoW(int driver, short *name, int namelen, FMOD_GUID *guid)
	{
		FMOD_RESULT systemRet;

		if (mEnumerated || (systemRet = enumerate()) == FMOD_OK)
		{
			if (driver < 0 || driver >= mNumDrivers)
				return FMOD_ERR_INVALID_PARAM;

			if (name && namelen >= 1)
			{
				FMOD_strncpyW(name, mDriverName[driver], namelen - 1);
				name[namelen - 1] = 0;
			}

			if (guid)
				*((GUID*)guid) = mGUID[driver];

			return FMOD_OK;
		}

		return systemRet;
	}

	/*
	[
	[DESCRIPTION]
	Shutdown and cleanup resources created

	[REMARKS]
	]
	*/
	FMOD_RESULT OutputDSound::close()
	{
		Plugin::init();
		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::close", "\n"));

		if (mDirectSound != NULL)
		{
			mDirectSound->Release();
			mDirectSound = NULL;
		}

		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::close", "FreeLibrary on dsound.dll\n"));
		
		if (mDSoundModule != NULL)
		{
			FreeLibrary(mDSoundModule);
			mDSoundModule = NULL;
			mDLLInitialized = false;;
		}

		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::close", "Free driver list\n"));

		for (int i = 0; i < mNumDrivers; i++)
		{
			if (mDriverName[i])
				FMOD_Memory_Free(mDriverName[i]);
		}

		mEnumerated = false;
		mNumDrivers = 0;

#ifdef FMOD_SUPPORT_RECORDING
		for (int i = 0; i < mRecordNumDrivers; i++)
		{
			if (mRecordDriverName[i])
				FMOD_Memory_Free(mRecordDriverName[i]);
		}

		mRecordEnumerated = false;
		mRecordNumDrivers = 0;
#endif

		if (mCoInitialized)
		{
			CoUninitialize();
			mCoInitialized = false;
		}

		
		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::close", "done.\n"));

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::getHandle(void** handle)
	{
		if (!handle)
			return FMOD_ERR_INVALID_PARAM;

		*handle = mDirectSound;

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::stop()
	{
		if (mBuffer != NULL)
			mBuffer->Stop();

		FMOD_RESULT systemRet = OutputPolled::stop();

		if (systemRet == FMOD_OK)
		{
			if (mBuffer != NULL)
			{
				mBuffer->Release();
				mBuffer = NULL;
			}
		}

		return systemRet;
	}

	FMOD_RESULT OutputDSound::lock(unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		if (mBuffer == NULL)
			return FMOD_ERR_INVALID_PARAM;

//		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, __FUNCTION__, "trying to lock offset %u len %u len1 %u len2 %u\n",
//			offset, length, len1, len2));

		switch (mBuffer->Lock(offset, length, ptr1, (LPDWORD)len1, ptr2, (LPDWORD)len2, NULL))
		{
		case DSERR_INVALIDPARAM:
			return FMOD_ERR_INVALID_PARAM;
		case DSCAPS_PRIMARYSTEREO:
			mBuffer->Restore();
			mBuffer->Play(0, 0, DSBCAPS_PRIMARYBUFFER);
		case DS_OK:
			return FMOD_OK;
		}
		return FMOD_ERR_OUTPUT_DRIVERCALL;
	}

	FMOD_RESULT OutputDSound::update()
	{
		if (mNeedsReset)
			mNeedsReset = false;

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::unlock(BYTE *ptr1, BYTE *ptr2, unsigned int len1, unsigned int len2)
	{
		if (mBuffer == NULL)
			return FMOD_ERR_INVALID_PARAM;

		if (mWaveFormat.format == FMOD_SOUND_FORMAT_PCM8)
		{
			BYTE* destptr;
			if (ptr1 != NULL && len1 != 0)
			{
				destptr = ptr1;
				for (unsigned int count = 0; count < len1; count++)
					*destptr++ ^= 0x80;
			}

			if (ptr2 != NULL && len2 != 0)
			{
				destptr = ptr2;
				for (unsigned int i = 0; i < len2; i++)
					*destptr++ ^= 0x80;
			}
		}

		HRESULT hr = mBuffer->Unlock(ptr1, len1, ptr2, len2);
		
		if (hr == S_OK)
			return FMOD_OK;
		
		return FMOD_ERR_OUTPUT_DRIVERCALL;
	}

#ifdef FMOD_SUPPORT_MEMORYTRACKER
	/*
	[
	[DESCRIPTION]
	Describe any memory allocations made by this class

	[REMARKS]
	]
	*/
	FMOD_RESULT OutputDSound::getMemoryUsedImpl(MemoryTracker *tracker)
	{
		tracker->add(false, FMOD_MEMBITS_OUTPUT, sizeof(*this));

		for (int i = 0; i < mNumDrivers; i++)
		{
			if (mDriverName[i])
				tracker->add(false, FMOD_MEMBITS_STRING, (FMOD_strlenW(mDriverName[i]) + 1) * sizeof(short));
		}

#ifdef FMOD_SUPPORT_RECORDING
		for (int i = 0; i < mRecordNumDrivers; i++)
		{
			if (mRecordDriverName[i])
				tracker->add(false, FMOD_MEMBITS_STRING, (FMOD_strlenW(mRecordDriverName[i]) + 1) * sizeof(short));
		}
#endif

		return Output::getMemoryUsedImpl(tracker);
	}
#endif




	/*
	==============================================================================================================
	CALLBACK INTERFACE
	==============================================================================================================
	*/

	FMOD_RESULT OutputDSound::getNumDriversCallback(FMOD_OUTPUT_STATE *output, int *numDrivers)
	{
		if (output)
			return ((OutputDSound *)output)->getNumDrivers(numDrivers);

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::getDriverInfoCallback(FMOD_OUTPUT_STATE *output, int id, char *name, int nameLen, FMOD_GUID *guid)
	{
		if (output)
			return ((OutputDSound *)output)->getDriverInfo(id, name, nameLen, guid);

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::getDriverInfoWCallback(FMOD_OUTPUT_STATE *output, int id, short *name, int nameLen, FMOD_GUID *guid)
	{
		if (output)
			return ((OutputDSound *)output)->getDriverInfoW(id, name, nameLen, guid);

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::closeCallback(FMOD_OUTPUT_STATE *output)
	{
		if (output)
			return ((OutputDSound *)output)->close();

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::stopCallback(FMOD_OUTPUT_STATE *output)
	{
		if (output)
			return ((OutputDSound *)output)->stop();

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::getHandleCallback(FMOD_OUTPUT_STATE *output, void **handle)
	{
		if (output)
			return ((OutputDSound *)output)->getHandle(handle);

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::lockCallback(FMOD_OUTPUT_STATE *output, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		if (output)
			return ((OutputDSound *)output)->lock(offset, length, ptr1, ptr2, len1, len2);

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::unlockCallback(FMOD_OUTPUT_STATE *output, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2)
	{
		if (output)
			return ((OutputDSound *)output)->unlock((BYTE*)ptr1, (BYTE*)ptr2, len1, len2);

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::updateCallback(FMOD_OUTPUT_STATE *output)
	{
		if (output)
			return ((OutputDSound *)output)->update();

		return FMOD_OK;
	}


	
	FMOD_RESULT OutputDSound::getDriverCapsExCallback(FMOD_OUTPUT_STATE *output, int id, FMOD_CAPS *caps, int *controlPanelOutputRate, FMOD_SPEAKERMODE *controlPanelSpeakerMode, int *totalhwchannels)
	{
		return ((OutputDSound *)output)->getDriverCapsEx(id, caps, controlPanelOutputRate, controlPanelSpeakerMode, totalhwchannels);
	}

	FMOD_RESULT OutputDSound::initExCallback(FMOD_OUTPUT_STATE *output, int id, FMOD_INITFLAGS flags, int *outputRate, int outputChannels, FMOD_SOUND_FORMAT *outputFormat, FMOD_SPEAKERMODE *speakermode, int dspBufferLength, int dspNumBuffers, int *hwchannels, void *extraDriverData)
	{
		return ((OutputDSound *)output)->init(id, flags, outputRate, outputChannels, outputFormat, speakermode, dspBufferLength, dspNumBuffers, hwchannels, extraDriverData);
	}

#ifdef FMOD_SUPPORT_MEMORYTRACKER
	FMOD_RESULT OutputDSound::getMemoryUsedCallback(FMOD_OUTPUT_STATE *output, MemoryTracker *tracker)
	{
		return ((OutputDSound *)output)->getMemoryUsed(tracker);
	}
#endif

	FMOD_RESULT OutputDSound::getDriverCapsEx(int id, unsigned int *caps, int *controlpaneloutputrate, FMOD_SPEAKERMODE *controlpanelspeakermode, int *totalhwchannels)
	{
		unsigned int speakermode;

		Plugin::init();
		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::getDriverCapsEx", "Register DLL\n"));

		FMOD_RESULT systemRet = registerDLL();

		if (systemRet == FMOD_OK)
		{
			FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::getDriverCapsEx", "Enumerate Drivers\n"));
			systemRet = enumerate();

			if (systemRet == FMOD_OK)
			{
				if (mNumDrivers != 0)
				{
					if (!mCoInitialized)
					{
						FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::getDriverCapsEx", "CoInitialize\n"));
						if (CoInitialize(NULL) <= S_FALSE)
							mCoInitialized = true;
					}

					if (!mDirectSoundCreate)
					{
						close();
						return FMOD_ERR_OUTPUT_INIT;
					}

					if (mDirectSoundCreate(id < 0 ? NULL : &mGUID[id], &mDirectSound, NULL) != DS_OK)
					{
						close();
						return FMOD_ERR_OUTPUT_INIT;
					}

					DSCAPS dscaps;
					memset(&dscaps, 0, sizeof(dscaps));
					dscaps.dwSize = sizeof(DSCAPS);

					FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::getDriverCapsEx", "GetCaps\n"));

					if (mDirectSound->GetCaps(&dscaps) != DS_OK)
					{
						close();
						return FMOD_ERR_OUTPUT_INIT;
					}

					if (caps != NULL)
					{
						if (dscaps.dwFlags & DSCAPS_EMULDRIVER)
							*caps |= FMOD_CAPS_HARDWARE_EMULATED;
						if (mDirectXVersion >= 9)
							*caps |= (FMOD_CAPS_OUTPUT_FORMAT_PCMFLOAT | FMOD_CAPS_OUTPUT_FORMAT_PCM32 | FMOD_CAPS_OUTPUT_FORMAT_PCM24 | FMOD_CAPS_OUTPUT_FORMAT_PCM16 | FMOD_CAPS_OUTPUT_FORMAT_PCM8 | FMOD_CAPS_OUTPUT_MULTICHANNEL);
					}

					if (controlpanelspeakermode != NULL)
					{
						speakermode = 0;
						mDirectSound->GetSpeakerConfig((LPDWORD)&speakermode);
						switch (speakermode)
						{
						case DSSPEAKER_HEADPHONE:
						case DSSPEAKER_STEREO:
							*controlpanelspeakermode = FMOD_SPEAKERMODE_STEREO;
							break;
						case DSSPEAKER_MONO:
							*controlpanelspeakermode = FMOD_SPEAKERMODE_MONO;
							break;
						case DSSPEAKER_QUAD:
							*controlpanelspeakermode = FMOD_SPEAKERMODE_QUAD;
							break;
						case DSSPEAKER_SURROUND:
							*controlpanelspeakermode = FMOD_SPEAKERMODE_SURROUND;
							break;
						case DSSPEAKER_5POINT1:
							*controlpanelspeakermode = FMOD_SPEAKERMODE_5POINT1;
							break;
						case DSSPEAKER_7POINT1:
						case DSSPEAKER_7POINT1_SURROUND:
							*controlpanelspeakermode = FMOD_SPEAKERMODE_7POINT1;
							break;
						default:
							break;
						}
					}

					if (controlpaneloutputrate != NULL)
						*controlpaneloutputrate = 48000;

					close();
					return FMOD_OK;
				}
				else
				{
					FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputDSound::getDriverCapsEx", "No sound devices!\n"));
					close();
					return FMOD_ERR_OUTPUT_INIT;
				}
			}

		}

		return systemRet;
	}

	/*
	[
	[DESCRIPTION]
	Initialize the interface with the output hardware

	[REMARKS]
	]
	*/
	FMOD_RESULT OutputDSound::init(int selecteddriver, FMOD_INITFLAGS flags, int *outputrate, int outputchannels, FMOD_SOUND_FORMAT *outputformat, FMOD_SPEAKERMODE *speakermode, int dspbufferlength, int dspnumbuffers, int *hwchannels, void *extradriverdata)
	{
		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "Initializing...\n"));

		//HWND DesktopWindow = (HWND)extradriverdata;

		FMOD_RESULT systemRet = registerDLL();

		if (systemRet == FMOD_OK)
		{
			FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "Enumerate Drivers\n"));
			systemRet = enumerate();

			if (systemRet == FMOD_OK)
			{
				if (!mNumDrivers)
				{
					FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputDSound::init", "No sound devices!\n"));
					close();
					return FMOD_ERR_OUTPUT_INIT;
				}

				// S_FALSE == already initialized
				if (!mCoInitialized)
				{
					FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "CoInitialize\n"));
					if (CoInitialize(NULL) <= S_FALSE)
						mCoInitialized = true;
				}

				mInitFlags = flags;

				if (!mDirectSoundCreate)
				{
					close();
					return FMOD_ERR_OUTPUT_INIT;
				}

				FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "DirectSoundCreate8 : mSelectedDriver = %d\n", selecteddriver));
				if (mDirectSoundCreate(&mGUID[selecteddriver], &mDirectSound, 0) != DS_OK)
				{
					close();
					return FMOD_ERR_OUTPUT_INIT;
				}

				mGlobalFocus = false;

				if (extradriverdata == NULL)
				{
					mGlobalFocus = true;
					extradriverdata = GetDesktopWindow();
				}

				FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "SetCooperativeLevel\n"));
				if (mDirectSound->SetCooperativeLevel((HWND)extradriverdata, DSSCL_PRIORITY) != DS_OK)
				{
					close();
					return FMOD_ERR_OUTPUT_ALLOCATED;
				}

				mSpeakerMode = *speakermode;

				DSCAPS dscaps;
				memset(&dscaps, 0, sizeof(dscaps));

				dscaps.dwSize = sizeof(dscaps);
				FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "GetCaps\n"));
				mDirectSound->GetCaps(&dscaps);

				mBufferLength = dspbufferlength;

//				FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, __FUNCTION__, "dspbuf(n %d len %d) outrate %d\n",
//					dspnumbuffers, dspbufferlength, *outputrate));

				for (mNumBuffers = dspnumbuffers; (1000 * dspbufferlength * mNumBuffers / *outputrate) < DSOUND_MIN_BUFFERS; mNumBuffers++);

				mMixAheadBlocks = mNumBuffers - dspnumbuffers;

				DSBUFFERDESC dsbdesc;
				memset(&dsbdesc, 0, sizeof(dsbdesc));

				dsbdesc.dwFlags = DSBCAPS_PRIMARYBUFFER;
				dsbdesc.dwBufferBytes = 0;
				dsbdesc.lpwfxFormat = NULL;

				// choose dsound version for this pc
				dsbdesc.dwSize = mDirectXVersion < 8 ? sizeof(DSBUFFERDESC) - sizeof(GUID) : sizeof(DSBUFFERDESC);
				
				dsbdesc.dwFlags |= DSBCAPS_CTRL3D;

				// @SH_CODE: ds3d code from fmod 4.3
				if (mInitFlags & FMOD_INIT_HRTF_LOWPASS)
				{
					if (mInitFlags & FMOD_INIT_DSOUND_HRTFNONE)
						dsbdesc.guid3DAlgorithm = DS3DALG_NO_VIRTUALIZATION;
					else if (mInitFlags & FMOD_INIT_DSOUND_HRTFLIGHT)
						dsbdesc.guid3DAlgorithm = DS3DALG_HRTF_LIGHT;
					else if (mInitFlags & FMOD_INIT_DSOUND_HRTFFULL)
						dsbdesc.guid3DAlgorithm = DS3DALG_HRTF_FULL;
				}

				IDirectSoundBuffer *primary;

				FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "Create Primary Buffer\n"));
				if SUCCEEDED(mDirectSound->CreateSoundBuffer(&dsbdesc, &primary, NULL))
				{
					WAVEFORMATEX pcmwf;

					pcmwf.cbSize = 0;
					pcmwf.wFormatTag = WAVE_FORMAT_PCM;
					pcmwf.nChannels = 2;
					pcmwf.wBitsPerSample = 16;
					pcmwf.nBlockAlign = 4;
					pcmwf.nSamplesPerSec = DEFAULT_FREQUENCY;
					pcmwf.nAvgBytesPerSec = 176100; // pcmwf.nBlockAlign* pcmwf.nSamplesPerSec;

					FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "Set Primary Buffer Format\n"));
					if (primary->SetFormat(&pcmwf) != S_OK)
					{
						close();
						return FMOD_ERR_OUTPUT_FORMAT;
					}
					else
					{
						FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputDSound::init", "Done\n"));
						primary->Release();
						return FMOD_OK;
					}
				}
				else
				{
					close();
					return FMOD_ERR_OUTPUT_CREATEBUFFER;
				}
			}
		}

		return systemRet;
	}

	FMOD_RESULT OutputDSound::start()
	{
		memset(&mWaveFormat, 0, sizeof(mWaveFormat));

		FMOD_RESULT systemRet;

		systemRet = mSystem->getSoftwareFormat(&mWaveFormat.frequency, &mWaveFormat.format, NULL, NULL, NULL, NULL);

		if (systemRet != FMOD_OK)
			return systemRet;

		mWaveFormat.lengthpcm = mBufferLength * mNumBuffers;

		systemRet = mSystem->getNumOutputChannels(mSystem->mSpeakerMode, &mWaveFormat.channels);

		if (systemRet != FMOD_OK)
			return systemRet;

		FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputDSound::start", "buffer created with length %d, channels %d, format %d\n", 
			mWaveFormat.lengthpcm, mWaveFormat.channels, mWaveFormat.format));

		int bits;

		systemRet = SoundI::getBitsFromFormat(mWaveFormat.format, &bits);

		if (systemRet != FMOD_OK)
			return systemRet;

		if (bits == 0 && mWaveFormat.format != FMOD_SOUND_FORMAT_NONE)
			return FMOD_ERR_FORMAT;

		if (mDirectXVersion < 9 && (bits > 16 || mWaveFormat.channels > 2))
			return FMOD_ERR_FORMAT;

		DSBUFFERDESC dsbdesc;
		GUID nullguid;
		WAVE_FORMATEXTENSIBLE pcmwf;

		memset(&nullguid, 0, sizeof(nullguid));
		memset(&dsbdesc, 0, sizeof(dsbdesc));

		dsbdesc.dwSize = sizeof(DSBUFFERDESC);
		dsbdesc.dwBufferBytes = mWaveFormat.channels * ((bits * mWaveFormat.lengthpcm) / 8);
		dsbdesc.lpwfxFormat = (tWAVEFORMATEX *)&pcmwf.Format;
		dsbdesc.guid3DAlgorithm = nullguid;

//		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, __FUNCTION__, "channels %d bits %d lenpcm %d dwBufferBytes %u\n",
//			mWaveFormat.channels, bits, mWaveFormat.lengthpcm, dsbdesc.dwBufferBytes));

		mLengthBytes = dsbdesc.dwBufferBytes;
		dsbdesc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_GETCURRENTPOSITION2;
		if (mGlobalFocus)
			dsbdesc.dwFlags |= DSBCAPS_GLOBALFOCUS;


		if (mDirectXVersion < 9 || mWaveFormat.channels <= 2 && (mWaveFormat.format == FMOD_SOUND_FORMAT_PCM8 || mWaveFormat.format == FMOD_SOUND_FORMAT_PCM16))
		{
			pcmwf.Format.wFormatTag = WAVE_FORMAT_PCM;
		}
		else
		{
			pcmwf.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
		}

		pcmwf.Format.nChannels = mWaveFormat.channels;
		pcmwf.Format.wBitsPerSample = bits;
		pcmwf.Format.nBlockAlign = LOWORD(bits) * pcmwf.Format.nChannels / 8;
		pcmwf.Format.nSamplesPerSec = mWaveFormat.frequency;
		pcmwf.Format.nAvgBytesPerSec = pcmwf.Format.nSamplesPerSec * pcmwf.Format.nBlockAlign;

		if (pcmwf.Format.wFormatTag == WAVE_FORMAT_EXTENSIBLE)
		{
			pcmwf.Format.cbSize = sizeof(WAVE_FORMATEX) + sizeof(int);
			pcmwf.Samples.wValidBitsPerSample = bits;
			if ((mWaveFormat.channelmask & 0xFFFFF) != 0)
			{
				pcmwf.dwChannelMask = mWaveFormat.channelmask & 0xFFFFF;
			}
			else
			{
				switch (mSpeakerMode)
				{
				case FMOD_SPEAKERMODE_MONO:
					pcmwf.dwChannelMask = SPEAKER_FRONT_CENTER;
					break;
				case FMOD_SPEAKERMODE_STEREO:
					pcmwf.dwChannelMask = SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
					break;
				case FMOD_SPEAKERMODE_QUAD:
					pcmwf.dwChannelMask = SPEAKER_BACK_RIGHT | SPEAKER_BACK_LEFT | SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
					break;
				case FMOD_SPEAKERMODE_SURROUND:
					pcmwf.dwChannelMask = SPEAKER_FRONT_CENTER | SPEAKER_BACK_RIGHT | SPEAKER_BACK_LEFT | SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
					break;
				case FMOD_SPEAKERMODE_5POINT1:
					pcmwf.dwChannelMask = SPEAKER_LOW_FREQUENCY | SPEAKER_FRONT_CENTER | SPEAKER_BACK_RIGHT | SPEAKER_BACK_LEFT | SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
					break;
				case FMOD_SPEAKERMODE_7POINT1:
					pcmwf.dwChannelMask = SPEAKER_SIDE_RIGHT | SPEAKER_SIDE_LEFT | SPEAKER_LOW_FREQUENCY | SPEAKER_FRONT_CENTER | SPEAKER_BACK_RIGHT | SPEAKER_BACK_LEFT | SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;
					break;
				default:
					pcmwf.dwChannelMask = 0;
					break;
				}
			}

			pcmwf.SubFormat = (mWaveFormat.format == FMOD_SOUND_FORMAT_PCMFLOAT) ? FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : FMOD_KSDATAFORMAT_SUBTYPE_PCM;
		}

		HRESULT dsres = mDirectSound->CreateSoundBuffer(&dsbdesc, &mBuffer, NULL);
		if FAILED(dsres)
			return FMOD_ERR_OUTPUT_CREATEBUFFER;

		void *ptr1, *ptr2;
		unsigned int len1, len2;

		systemRet = lock(0, mWaveFormat.channels * ((bits * mWaveFormat.lengthpcm) / 8), &ptr1, &ptr2, &len1, &len2);

		if (systemRet != FMOD_OK)
			return systemRet;

		if (ptr1)
			memset(ptr1, 0, len1);
		if (ptr2)
			memset(ptr2, 0, len2);

		systemRet = unlock(reinterpret_cast<byte*>(ptr1), reinterpret_cast<byte*>(ptr2), len1, len2);

		if (systemRet != FMOD_OK)
			return systemRet;

		mBuffer->SetCurrentPosition(0);
		mLength = mWaveFormat.lengthpcm;

		FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputDSound::start", "done creating Directsound buffer\n"));

		systemRet = OutputPolled::start();

		if (systemRet != FMOD_OK)
			return systemRet;

		dsres = mBuffer->SetVolume(0);

		if (dsres == DS_OK)
		{
			dsres = mBuffer->Play(0, 0, DSBCAPS_PRIMARYBUFFER);

			if (dsres == DS_OK)
				return FMOD_OK;

			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputDSound::start", "IDirectSoundBuffer::Play returned errcode %08X\n",
				dsres));
		}
		else
		{
			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputDSound::start", "IDirectSoundBuffer::SetVolume(0) returned errcode %08X\n", 
				dsres));
		}


		return FMOD_ERR_OUTPUT_DRIVERCALL;
	}

	FMOD_RESULT OutputDSound::getPosition(unsigned int *pcm)
	{
		if (!pcm)
			return FMOD_ERR_INVALID_PARAM;

		DWORD dwPlay, dwWrite;

		HRESULT dsret = mBuffer->GetCurrentPosition(&dwPlay, &dwWrite);

		if (dsret != DS_OK)
		{
			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputDSound::getPosition", "IDirectSoundBuffer::Play returned errcode %08X\n",
				dsret));

			mNeedsReset = true;

			return FMOD_ERR_OUTPUT_DRIVERCALL;
		}
		else if (mMixAheadBlocks)
		{
			return SoundI::getSamplesFromBytes(dwWrite, pcm, mWaveFormat.channels, mWaveFormat.format);
		}
		else
		{
			return SoundI::getSamplesFromBytes(dwPlay, pcm, mWaveFormat.channels, mWaveFormat.format);
		}
	}

	FMOD_RESULT OutputDSound::startCallback(FMOD_OUTPUT_STATE *output)
	{
		return ((OutputDSound *)output)->start();
	}

	FMOD_RESULT OutputDSound::getPositionCallback(FMOD_OUTPUT_STATE *output, unsigned int *pcm)
	{
		return ((OutputDSound *)output)->getPosition(pcm);
	}

	FMOD_RESULT F_CALLBACK OutputDSound::recordGetNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numdrivers)
	{
		return ((OutputDSound*)output)->getNumDrivers(numdrivers);
	}

	FMOD_RESULT F_CALLBACK OutputDSound::recordGetDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputDSound*)output)->getDriverInfo(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputDSound::recordGetDriverInfoWCallback(FMOD_OUTPUT_STATE* output, int id, __int16* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputDSound*)output)->getDriverInfoW(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputDSound::recordStartCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, Sound* sound, int loop)
	{
		return ((OutputDSound*)output)->recordStart(recordinfo, sound, loop);
	}

	FMOD_RESULT F_CALLBACK OutputDSound::recordStopCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo)
	{
		return ((OutputDSound*)output)->recordStop(recordinfo);
	}

	FMOD_RESULT F_CALLBACK OutputDSound::recordGetPositionCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm)
	{
		return ((OutputDSound*)output)->recordGetPosition(recordinfo, pcm);
	}

	FMOD_RESULT F_CALLBACK OutputDSound::recordLockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		return ((OutputDSound*)output)->recordLock(recordinfo, offset, length, ptr1, ptr2, len1, len2);
	}

	FMOD_RESULT F_CALLBACK OutputDSound::recordUnlockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2)
	{
		return ((OutputDSound*)output)->recordUnlock(recordinfo, ptr1, ptr2, len1, len2);
	}

	FMOD_OUTPUT_DESCRIPTION_EX* OutputDSound::getDescriptionEx()
	{
		memset(&dsoundoutput, 0, sizeof(dsoundoutput));
		dsoundoutput.name = "FMOD DirectSound Output";
		dsoundoutput.version = 0x00010100;
		dsoundoutput.polling = 1;
		dsoundoutput.getnumdrivers = getNumDriversCallback;
		dsoundoutput.getdriverinfo = getDriverInfoCallback;
		dsoundoutput.getdriverinfow = getDriverInfoWCallback;
		dsoundoutput.close = closeCallback;
		dsoundoutput.start = (FMOD_RESULT(F_CALLBACK *)(FMOD_OUTPUT_STATE *))startCallback;
		dsoundoutput.stop = stopCallback;
		dsoundoutput.gethandle = getHandleCallback;
		dsoundoutput.getposition = getPositionCallback;
		dsoundoutput.lock = lockCallback;
		dsoundoutput.unlock = unlockCallback;
		dsoundoutput.update = updateCallback;
		dsoundoutput.getdrivercapsex2 = getDriverCapsExCallback;
		dsoundoutput.initex = initExCallback;
		dsoundoutput.record_getnumdrivers = recordGetNumDriversCallback;
		dsoundoutput.record_getdriverinfo = recordGetDriverInfoCallback;
		dsoundoutput.record_getdriverinfow = recordGetDriverInfoWCallback;
		dsoundoutput.record_start = (FMOD_OUTPUT_RECORDSTARTCALLBACK)recordStartCallback;
		dsoundoutput.record_stop = recordStopCallback;
		dsoundoutput.record_getposition = recordGetPositionCallback;
		dsoundoutput.record_lock = recordLockCallback;
		dsoundoutput.record_unlock = recordUnlockCallback;
		dsoundoutput.getmemoryused = getMemoryUsedCallback;
		dsoundoutput.mType = FMOD_OUTPUTTYPE_DSOUND;
		dsoundoutput.mSize = sizeof(OutputDSound);

		return &dsoundoutput;
	}

} /* namespace FMOD */

#endif /* FMOD_SUPPORT_DSOUND */

