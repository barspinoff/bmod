#include "fmod_settings.h"


#ifdef FMOD_SUPPORT_DSOUND

#include "fmod.h"
#include "fmod_output_dsound.h"
#include "fmod_systemi.h"
#include "fmod_file_disk.h"
#include "fmod_stringw.h"


namespace FMOD
{
#ifdef FMOD_SUPPORT_RECORDING
	BOOL WINAPI OutputDSound::FMOD_Output_DSound_RecordEnumProc(GUID *lpGUID, const wchar_t *lpszDesc, const wchar_t *lpszDrvName, OutputDSound *lpContext)
	{
		OutputDSound *outputdsound;
		
		outputdsound = lpContext;
		
		if (outputdsound->mNumDrivers >= FMOD_OUTPUT_MAXDRIVERS)
			return TRUE;
		if (!lpGUID)
			return TRUE;
		
		outputdsound->mRecordDriverName[outputdsound->mRecordNumDrivers] = (short*)FMOD_Memory_Calloc(sizeof(wchar_t) * (FMOD_strlenW((short*)lpszDesc) + 1));
		
		if (outputdsound->mRecordDriverName[outputdsound->mRecordNumDrivers])
		{
			FMOD_strncpyW(outputdsound->mRecordDriverName[outputdsound->mRecordNumDrivers], (short*)lpszDesc, FMOD_strlenW((short*)lpszDesc));
		}
		
		outputdsound->mRecordGUID[outputdsound->mRecordNumDrivers] = *lpGUID;
		
		__int16 driverName[256];

		memset(driverName, 0, sizeof(driverName));

		FMOD_strncpyW(driverName, (short*)lpszDesc, sizeof(driverName));
		FMOD_wtoa(driverName);
		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "FMOD_Output_DSound_RecordEnumProc", "Enumerating \"%s\"\n", driverName));
		outputdsound->mRecordNumDrivers++;
		
		return TRUE;
	}
	
	FMOD_RESULT OutputDSound::recordEnumerate()
	{
		if (mRecordEnumerated != 0)
			return FMOD_OK;
		
		FMOD_RESULT systemRet = registerDLL();
		
		if (systemRet != FMOD_OK)
			return systemRet;
		
		for (int i = 0; i < mRecordNumDrivers; i++)
		{
			if (mRecordDriverName[i])
				FMOD_Memory_Free(mRecordDriverName[i]);
		}
		
		mRecordNumDrivers = 0;
		
		if (mDirectSoundCaptureEnumerate)
			mDirectSoundCaptureEnumerate((LPDSENUMCALLBACKW)FMOD_Output_DSound_RecordEnumProc, this);
		
		mRecordEnumerated = true;
		
		return FMOD_OK;
	}

	int OutputDSound::recordGetNumDrivers(int* numdrivers)
	{
		if (!numdrivers)
			return FMOD_ERR_INVALID_PARAM;

		if (!mRecordEnumerated)
		{
			FMOD_RESULT systemRet = recordEnumerate();
			if (systemRet != FMOD_OK)
				return systemRet;
		}

		*numdrivers = mRecordNumDrivers;

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::recordGetDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid)
	{
		if (!mRecordEnumerated)
		{
			FMOD_RESULT systemRet = recordEnumerate();
			if (systemRet != FMOD_OK)
				return systemRet;
		}

		if (id < 0 || id >= mRecordNumDrivers)
			return FMOD_ERR_INVALID_PARAM;

		if (name != NULL && namelen >= 1)
		{
			__int16 driverName[256];

			memset(driverName, 0, sizeof(driverName));
			FMOD_strncpyW(driverName, mRecordDriverName[id], sizeof(driverName) - 1);
			FMOD_wtoa(driverName);
			FMOD_strncpy(name, (char*)driverName, namelen - 1);
			name[namelen - 1] = 0;
		}

		if (guid != NULL)
			memcpy(guid, &mRecordGUID[id], sizeof(FMOD_GUID));

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::recordGetDriverInfoW(int id, __int16* name, int namelen, FMOD_GUID* guid)
	{
		if (!mRecordEnumerated)
		{
			FMOD_RESULT systemRet = recordEnumerate();
			if (systemRet != FMOD_OK)
				return systemRet;
		}

		if (id < 0 || id >= mRecordNumDrivers)
			return FMOD_ERR_INVALID_PARAM;

		if (name != NULL && namelen >= 1)
		{
			FMOD_strncpyW(name, mRecordDriverName[id], namelen - 1);
			name[namelen - 1] = 0;
		}

		if (guid != NULL)
			memcpy(guid, &mRecordGUID[id], sizeof(FMOD_GUID));

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::recordStart(FMOD_RECORDING_INFO* recordinfo, Sound* sound, bool loop)
	{
		if (sound == NULL)
			return FMOD_ERR_INVALID_PARAM;

		SoundI* soundi = (SoundI*)sound;

		FMOD_RESULT systemRet = registerDLL();
		if (systemRet != FMOD_OK)
			return systemRet;

		if (!mDirectSoundCaptureCreate)
			return FMOD_ERR_OUTPUT_DRIVERCALL;

		FMOD_DSoundRecordMembers* recordMembers = FMOD_Object_Calloc(FMOD_DSoundRecordMembers);
		recordinfo->mRecordPlatformSpecific = recordMembers;

		if (mDirectSoundCaptureCreate(&mRecordGUID[recordinfo->mRecordId], (IDirectSoundCapture**)recordMembers, NULL) != S_OK)
			return FMOD_ERR_OUTPUT_DRIVERCALL;

		recordinfo->mRecordFormat = soundi->mFormat;
		recordinfo->mRecordChannels = soundi->mChannels;
		recordinfo->mRecordBufferLength = soundi->mLength;
		recordinfo->mRecordRate = (int)soundi->mDefaultFrequency;

		int bits;
		SoundI::getBitsFromFormat(recordinfo->mRecordFormat, &bits);

		WAVE_FORMATEXTENSIBLE wfx;
		memset(&wfx, 0, sizeof(wfx));

		wfx.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
		wfx.Format.nChannels = recordinfo->mRecordChannels;
		wfx.Format.wBitsPerSample = bits;
		wfx.Format.nBlockAlign = (WORD)bits * wfx.Format.nChannels / 8;
		wfx.Format.nSamplesPerSec = recordinfo->mRecordRate;
		wfx.Format.nAvgBytesPerSec = wfx.Format.nSamplesPerSec * wfx.Format.nBlockAlign;
		wfx.Format.cbSize = sizeof(wfx);
		wfx.Samples.wValidBitsPerSample = bits;

		wfx.SubFormat = soundi->mFormat == FMOD_SOUND_FORMAT_PCMFLOAT ? FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : FMOD_KSDATAFORMAT_SUBTYPE_PCM;

		DSCBUFFERDESC dscbd;
		dscbd.dwSize = sizeof(dscbd);
		dscbd.dwFlags = 0;
		dscbd.dwBufferBytes = recordinfo->mRecordBufferLength * wfx.Format.nBlockAlign;
		dscbd.dwReserved = 0;
		dscbd.lpwfxFormat = (tWAVEFORMATEX*)&wfx;
		dscbd.dwFXCount = 0;
		dscbd.lpDSCFXDesc = 0;

		if (recordMembers->mDirectSoundCapture->CreateCaptureBuffer(&dscbd, &recordMembers->mDirectSoundCaptureBuffer, 0) != S_OK)
			return FMOD_ERR_FORMAT;

		if (recordMembers->mDirectSoundCaptureBuffer->Start(loop) != S_OK)
			return FMOD_ERR_OUTPUT_DRIVERCALL;

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::recordStop(FMOD_RECORDING_INFO* recordinfo)
	{
		FMOD_DSoundRecordMembers* recordMembers = (FMOD_DSoundRecordMembers*)recordinfo->mRecordPlatformSpecific;

		if (recordinfo != NULL)
		{
			if (recordMembers->mDirectSoundCaptureBuffer != NULL)
			{
				recordMembers->mDirectSoundCaptureBuffer->Stop();
				recordMembers->mDirectSoundCaptureBuffer->Release();
				recordMembers->mDirectSoundCaptureBuffer = NULL;
			}

			if (recordMembers->mDirectSoundCapture != NULL)
			{
				recordMembers->mDirectSoundCapture->Release();
				recordMembers->mDirectSoundCapture = NULL;
			}

			FMOD_Memory_Free(recordinfo->mRecordPlatformSpecific);
			recordinfo->mRecordPlatformSpecific = NULL;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::recordGetPosition(FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm)
	{
		FMOD_DSoundRecordMembers* recordMembers = (FMOD_DSoundRecordMembers*)recordinfo->mRecordPlatformSpecific;

		if (!recordMembers->mDirectSoundCaptureBuffer)
			return FMOD_ERR_OUTPUT_DRIVERCALL;

		DWORD position;
		if (recordMembers->mDirectSoundCaptureBuffer->GetCurrentPosition(0, &position) != S_OK)
			return FMOD_ERR_OUTPUT_DRIVERCALL;

		unsigned int lengthbytes;
		FMOD_RESULT systemRet = recordinfo->mRecordSound->getLength(&lengthbytes, FMOD_TIMEUNIT_PCMBYTES);

		if (systemRet != FMOD_OK)
			return systemRet;

		int channels;
		FMOD_SOUND_FORMAT format;
		int bits;

		systemRet = recordinfo->mRecordSound->getFormat(0, &format, &channels, &bits);

		if (systemRet != FMOD_OK)
			return systemRet;

		if (position < lengthbytes)
		{
			position *= 8;
			position /= bits;
			position /= channels;

			if (pcm != NULL)
				*pcm = position;

			return FMOD_OK;
		}

		*pcm = NULL;

		return FMOD_ERR_OUTPUT_DRIVERCALL;
	}

	FMOD_RESULT OutputDSound::recordLock(FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		((FMOD_DSoundRecordMembers*)recordinfo->mRecordPlatformSpecific)->mDirectSoundCaptureBuffer->Lock(offset, length, ptr1, (LPDWORD)len1, ptr2, (LPDWORD)len2, 0);
		
		return FMOD_OK;
	}

	FMOD_RESULT OutputDSound::recordUnlock(FMOD_RECORDING_INFO* recordinfo, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2)
	{
		((FMOD_DSoundRecordMembers*)recordinfo->mRecordPlatformSpecific)->mDirectSoundCaptureBuffer->Unlock(ptr1, len1, ptr2, len2);

		return FMOD_OK;
	}
#endif // FMOD_SUPPORT_RECORDING

} /* namespace FMOD */
#endif
