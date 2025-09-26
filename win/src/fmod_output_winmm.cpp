#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_WINMM

#include "fmod.h"
#include "fmod_output_winmm.h"
#include "fmod_systemi.h"
#include "fmod_file_disk.h"
#include "fmod_stringw.h"


namespace FMOD
{
	FMOD_OUTPUT_DESCRIPTION_EX winmmoutput;

	FMOD_OUTPUT_DESCRIPTION_EX* OutputWinMM::getDescriptionEx()
	{
		memset(&winmmoutput, 0, sizeof(winmmoutput));
		winmmoutput.name = "FMOD WinMM Output";
		winmmoutput.version = 0x00010100;
		winmmoutput.polling = TRUE;
		winmmoutput.mType = FMOD_OUTPUTTYPE_WINMM;
		winmmoutput.mSize = sizeof(OutputWinMM);
		winmmoutput.getnumdrivers = getNumDriversCallback;
		winmmoutput.getdriverinfo = getDriverInfoCallback;
		winmmoutput.getdriverinfow = getDriverInfoWCallback;
		winmmoutput.getdrivercaps = getDriverCapsCallback;
		winmmoutput.init = initCallback;
		winmmoutput.close = closeCallback;
		winmmoutput.start = startCallback;
		winmmoutput.stop = stopCallback;
		winmmoutput.gethandle = getHandleCallback;
		winmmoutput.getposition = getPositionCallback;
		winmmoutput.lock = lockCallback;

#ifdef FMOD_SUPPORT_RECORDING
		winmmoutput.record_getnumdrivers = recordGetNumDriversCallback;
		winmmoutput.record_getdriverinfo = recordGetDriverInfoCallback;
		winmmoutput.record_getdriverinfow = recordGetDriverInfoWCallback;
		winmmoutput.record_start = (FMOD_OUTPUT_RECORDSTARTCALLBACK)recordStartCallback;
		winmmoutput.record_stop = recordStopCallback;
		winmmoutput.record_getposition = recordGetPositionCallback;
		winmmoutput.record_lock = recordLockCallback;
		winmmoutput.record_unlock = NULL;
#endif

		return &winmmoutput;
	}

	FMOD_RESULT OutputWinMM::getNumDrivers(int* numdrivers)
	{
		*numdrivers = waveOutGetNumDevs();
		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::getDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid)
	{
		WAVEOUTCAPSA waveoutcaps;

		if (name == NULL || namelen < 1)
			return FMOD_OK;

		waveOutGetDevCapsA(id, &waveoutcaps, sizeof(waveoutcaps));
		FMOD_strncpy(name, waveoutcaps.szPname, namelen);
		name[namelen - 1] = 0;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::getDriverInfoW(int id, short* name, int namelen, FMOD_GUID* guid)
	{
		WAVEOUTCAPSW pwoc;

		if (name == NULL || namelen < 1)
			return FMOD_OK;

		waveOutGetDevCapsW(id, &pwoc, sizeof(pwoc));
		FMOD_strncpyW(name, (short*)pwoc.szPname, namelen);
		name[namelen - 1] = 0;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::testFormat(int id, FMOD_SOUND_FORMAT format, int channels)
	{
		WAVE_FORMATEXTENSIBLE pcmwf;
		int bits;

		SoundI::getBitsFromFormat(format, &bits);

		memset(&pcmwf, 0, sizeof(pcmwf));

		pcmwf.Format.wFormatTag = (bits <= 16 && channels <= 2) ? WAVE_FORMAT_PCM : WAVE_FORMAT_EXTENSIBLE;

		pcmwf.Format.nChannels = channels;
		pcmwf.Format.wBitsPerSample = bits;
		pcmwf.Format.nBlockAlign = (WORD)bits * (WORD)channels / 8;
		pcmwf.Format.nSamplesPerSec = DEFAULT_FREQUENCY;
		pcmwf.Format.nAvgBytesPerSec = pcmwf.Format.nSamplesPerSec * pcmwf.Format.nBlockAlign;

		if (pcmwf.Format.wFormatTag == WAVE_FORMAT_EXTENSIBLE)
		{
			pcmwf.Format.cbSize = sizeof(WAVE_FORMATEX) + sizeof(int);
			pcmwf.Samples.wValidBitsPerSample = bits;
			pcmwf.dwChannelMask = 0;
			pcmwf.SubFormat = (format == FMOD_SOUND_FORMAT_PCMFLOAT) ? FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : FMOD_KSDATAFORMAT_SUBTYPE_PCM;
		}

		HWAVEOUT handle;
		HRESULT hr = waveOutOpen(&handle, id, (LPCWAVEFORMATEX)&pcmwf, 0, 0, 0);
		waveOutClose(handle);

		if (hr != S_OK)
			return FMOD_ERR_FORMAT;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::getDriverCaps(int id, unsigned int* caps)
	{
		if (!testFormat(id, FMOD_SOUND_FORMAT_PCM16, 8))
			*caps |= FMOD_CAPS_OUTPUT_MULTICHANNEL;
		if (!testFormat(id, FMOD_SOUND_FORMAT_PCM8, 2))
			*caps |= FMOD_CAPS_OUTPUT_FORMAT_PCM8;
		if (!testFormat(id, FMOD_SOUND_FORMAT_PCM16, 2))
			*caps |= FMOD_CAPS_OUTPUT_FORMAT_PCM16;
		if (!testFormat(id, FMOD_SOUND_FORMAT_PCM24, 2))
			*caps |= FMOD_CAPS_OUTPUT_FORMAT_PCM24;
		if (!testFormat(id, FMOD_SOUND_FORMAT_PCM32, 2))
			*caps |= FMOD_CAPS_OUTPUT_FORMAT_PCM32;
		if (!testFormat(id, FMOD_SOUND_FORMAT_PCMFLOAT, 2))
			*caps |= FMOD_CAPS_OUTPUT_FORMAT_PCMFLOAT;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::init(int selecteddriver, FMOD_INITFLAGS flags, int* outputrate, int outputchannels, FMOD_SOUND_FORMAT* outputformat, int dspbufferlength, int dspnumbuffers, void* extradriverdata)
	{
		Plugin::init();
		FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Initializing.\n"));

		if (!mCoInitialized)
		{
			CoInitialize(NULL);
			mCoInitialized = true;
		}

		WAVE_FORMATEXTENSIBLE pcmwf;
		int bits;

		SoundI::getBitsFromFormat(*outputformat, &bits);

		memset(&pcmwf, 0, sizeof(pcmwf));

		pcmwf.Format.wFormatTag = (bits <= 16 && outputchannels <= 2) ? WAVE_FORMAT_PCM : WAVE_FORMAT_EXTENSIBLE;

		pcmwf.Format.nChannels = outputchannels;
		pcmwf.Format.wBitsPerSample = bits;
		pcmwf.Format.nBlockAlign = (WORD)bits * (WORD)outputchannels / 8;
		pcmwf.Format.nSamplesPerSec = *outputrate;
		pcmwf.Format.nAvgBytesPerSec = pcmwf.Format.nBlockAlign * pcmwf.Format.nBlockAlign;

		if (pcmwf.Format.wFormatTag == WAVE_FORMAT_EXTENSIBLE)
		{
			pcmwf.Format.cbSize = sizeof(WAVE_FORMATEX) + sizeof(int);
			pcmwf.Samples.wValidBitsPerSample = bits;
			pcmwf.dwChannelMask = 0;
			pcmwf.SubFormat = (*outputformat == FMOD_SOUND_FORMAT_PCMFLOAT) ? FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : FMOD_KSDATAFORMAT_SUBTYPE_PCM;
		}

		HRESULT hr = waveOutOpen(&mHandle, selecteddriver, (LPCWAVEFORMATEX)&pcmwf, 0, 0, 0);

		if (hr != S_OK)
		{
			switch (hr)
			{
			case MMSYSERR_BADDEVICEID:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Specified device ID is out of range.\n"));
				break;
			case MMSYSERR_ALLOCATED:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Specified resource is already allocated.\n"));
				break;
			case MMSYSERR_NOMEM:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Unable to allocate or lock memory.\n"));
				break;
			case WAVERR_BADFORMAT:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Attempted to open with an unsupported wave format.\n"));
				break;
			case WAVERR_SYNC:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Attempted to open a synchronous driver without specifying the WAVE_ALLOWSYNC flag.\n"));
				break;
			default:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Unknown Error trying to open wave device!.\n"));
				break;
			}

			if (hr == WAVERR_BADFORMAT)
				return FMOD_ERR_FORMAT;

			if (hr == MMSYSERR_ALLOCATED)
				return FMOD_ERR_OUTPUT_ALLOCATED;

			return FMOD_ERR_OUTPUT_INIT;
		}

		FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Opened wave device successfully.\n"));

		unsigned int bufferlength;
		int numbuffers;

		FMOD_RESULT systemRet = mSystem->getDSPBufferSize(&bufferlength, &numbuffers);

		if (systemRet != FMOD_OK)
			return systemRet;

		SoundI::getBytesFromSamples(numbuffers * bufferlength, &mBlockLengthBytes, outputchannels, *outputformat);

		int loops = -1;
		mNumBlocks = WINMM_OUTPUT_BLOCKS;

		mBuffer = (char*)FMOD_Memory_Calloc(mBlockLengthBytes);

		if (mBuffer == NULL)
			return FMOD_ERR_MEMORY;

		WAVEHDR* pwh;
		for (int count = 0; count < mNumBlocks; count++)
		{
			pwh = &mBlock[count].wavehdr;
			mBlock[count].data = &mBuffer[count * (mBlockLengthBytes / mNumBlocks)];

//			pwh->reserved = mBlock[count].data;
			pwh->dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
			pwh->lpData = mBlock[count].data;
			pwh->dwBufferLength = mBlockLengthBytes / mNumBlocks;
			pwh->dwBytesRecorded = 0;
			pwh->dwUser = count;
			pwh->dwLoops = loops;

			if (waveOutPrepareHeader(mHandle, pwh, sizeof(*pwh)) != S_OK)
			{
				mRunning = false;
				return FMOD_ERR_OUTPUT_CREATEBUFFER;
			}
		}

		FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::init", "Done.\n"));


		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::close()
	{
		Plugin::init();
		mRunning = false;

		if (mNumBlocks != 0)
		{
			for (int count = 0; count < mNumBlocks; count++)
			{
				waveOutUnprepareHeader(mHandle, &mBlock[count].wavehdr, sizeof(mBlock[count].wavehdr));
				mBlock[count].wavehdr.dwFlags &= ~WHDR_PREPARED;
				mBlock[count].data = 0;
			}

			mNumBlocks = 0;
		}

		if (mBuffer != NULL)
			FMOD_Memory_Free(mBuffer);

		mBuffer = NULL;

		waveOutClose(mHandle);

		if (mCoInitialized)
		{
			CoUninitialize();
			mCoInitialized = false;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::getHandle(void** handle)
	{
		*handle = mHandle;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::start()
	{
		FMOD_RESULT systemRet = OutputPolled::start();

		if (systemRet != FMOD_OK)
			return systemRet;

		int totalblocks = mNumBlocks;

		mRunning = true;

		WAVEHDR* pwh;
		for (int count = 0; count < totalblocks; count++)
		{
			pwh = &mBlock[count].wavehdr;
			if (waveOutWrite(mHandle, pwh, sizeof(*pwh)) != S_OK)
			{
				mRunning = false;
				return FMOD_ERR_OUTPUT_DRIVERCALL;
			}
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::stop()
	{
		FMOD_RESULT systemRet = OutputPolled::stop();

		if (systemRet != FMOD_OK)
			return systemRet;

		mRunning = false;
		waveOutReset(mHandle);

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::getPosition(unsigned int* pcm)
	{
		FMOD_SOUND_FORMAT outputformat;
		int outputrate, outputchannels, bits;
		mmtime_tag mmt;
		
		mmt.wType = TIME_BYTES;
		waveOutGetPosition(mHandle, &mmt, sizeof(mmt));

		FMOD_RESULT systemRet = mSystem->getSoftwareFormat(&outputrate, &outputformat, NULL, NULL, NULL, &bits);

		if (systemRet != FMOD_OK)
			return systemRet;

		systemRet = mSystem->getNumOutputChannels(mSystem->mSpeakerMode, &outputchannels);

		if (systemRet != FMOD_OK)
			return systemRet;

		mmt.u.ms = 8 * mmt.u.ms / bits;
		mmt.u.ms /= outputchannels;

		*pcm = mmt.u.ms;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::lock(unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		int currentBlockOffset = offset % mBlockLengthBytes;
		int delta = mBlockLengthBytes - currentBlockOffset;

		if (length > delta)
		{
			*ptr1 = &mBuffer[currentBlockOffset];
			*ptr2 = mBuffer;
			*len1 = delta;
			*len2 = length - *len1;
		}
		else
		{
			*ptr1 = &mBuffer[currentBlockOffset];
			*ptr2 = NULL;
			*len1 = length;
			*len2 = 0;
		}

		return FMOD_OK;
	}

#ifdef FMOD_SUPPORT_RECORDING
	FMOD_RESULT OutputWinMM::recordThread()
	{
		int lastblock, fillblock;

		if (!mRecording)
			return FMOD_OK;

		while (mRecordCurrentBlock < mRecordNextBlock)
		{
			fillblock = mRecordCurrentBlock % WINMM_INPUT_BLOCKS;
			
			waveInUnprepareHeader(mRecordHandle, &mRecordBlock[fillblock].wavehdr, sizeof(wavehdr_tag));
			
			lastblock = fillblock - 1;
			if (lastblock < 0)
				lastblock = WINMM_INPUT_BLOCKS - 1;
			
			waveInPrepareHeader(mRecordHandle, &mRecordBlock[lastblock].wavehdr, sizeof(wavehdr_tag));
			waveInAddBuffer(mRecordHandle, &mRecordBlock[lastblock].wavehdr, sizeof(wavehdr_tag));
			
			mRecordCurrentBlock++;
		}

		return FMOD_OK;
	}

	void OutputWinMM::recordThreadCallback(OutputWinMM* data)
	{
		data->recordThread();
	}

	void F_CALLBACK OutputWinMM::recordCallback(HWAVEIN hwi, unsigned int uMsg, OutputWinMM* dwInstance, unsigned int dwParam1, unsigned int dwParam2)
	{
		if (dwInstance->mRecording && uMsg == WIM_DATA)
		{
			dwInstance->mRecordNextBlock++;
			dwInstance->mRecordThread.wakeupThread();
		}
	}

	FMOD_RESULT OutputWinMM::recordGetNumDrivers(int* numdrivers)
	{
		if (numdrivers == NULL)
			return FMOD_ERR_INVALID_PARAM;

		*numdrivers = waveInGetNumDevs();

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::recordGetDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid)
	{
		WAVEINCAPSA waveincaps;

		if (name == NULL || namelen < 1)
			return FMOD_OK;

		waveInGetDevCapsA(id, &waveincaps, sizeof(waveincaps));
		FMOD_strncpy(name, waveincaps.szPname, namelen - 1);
		name[namelen - 1] = 0;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::recordGetDriverInfoW(int id, __int16* name, int namelen, FMOD_GUID* guid)
	{
		WAVEINCAPSW waveincaps;

		if (name == NULL || namelen < 1)
			return FMOD_OK;

		waveInGetDevCapsW(id, &waveincaps, sizeof(waveincaps));
		FMOD_strncpyW(name, (short*)waveincaps.szPname, namelen - 1);
		name[namelen - 1] = 0;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::recordStart(FMOD_RECORDING_INFO* recordinfo, Sound* sound, bool loop)
	{
		if (sound == NULL)
			return FMOD_ERR_INVALID_PARAM;

		SoundI* soundi = (SoundI*)sound;

		if (soundi->mLength == 0)
			return FMOD_ERR_INVALID_PARAM;

		if (mRecordNumActive != 0)
			return FMOD_ERR_UNSUPPORTED;

		recordinfo->mRecordFormat = soundi->mFormat;
		recordinfo->mRecordChannels = soundi->mChannels;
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
		wfx.Format.cbSize = sizeof(wfx.Format) + sizeof(int);
		wfx.Samples.wValidBitsPerSample = bits;
		wfx.SubFormat = soundi->mFormat == FMOD_SOUND_FORMAT_PCMFLOAT ? FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : FMOD_KSDATAFORMAT_SUBTYPE_PCM;
		
		mRecordBlockAlign = wfx.Format.nBlockAlign;

		mRecordBlockLenBytes = 5;
		mRecordBlockLenBytes *= recordinfo->mRecordRate;
		mRecordBlockLenBytes /= 1000;
		
		recordinfo->mRecordBufferLength = WINMM_INPUT_BLOCKS * mRecordBlockLenBytes;

		mRecordBlockLenBytes *= mRecordBlockAlign;

		HRESULT hr = waveInOpen(&mRecordHandle, recordinfo->mRecordId, (LPCWAVEFORMATEX)&wfx, (DWORD_PTR)FMOD::OutputWinMM::recordCallback, (DWORD_PTR)this, CALLBACK_FUNCTION);

		if (hr != S_OK)
		{
			switch (hr)
			{
			case MMSYSERR_BADDEVICEID:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::recordStart", "Specified device ID is out of range.\n"));
				break;
			case MMSYSERR_ALLOCATED:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::recordStart", "Specified resource is already allocated.\n"));
				break;
			case MMSYSERR_NOMEM:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::recordStart", "Unable to allocate or lock memory.\n"));
				break;
			case WAVERR_BADFORMAT:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::recordStart", "Attempted to open with an unsupported wave format.\n"));
				break;
			case WAVERR_SYNC:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::recordStart", "Attempted to open a synchronous driver without specifying the WAVE_ALLOWSYNC flag.\n"));
				break;
			default:
				FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputWinMM::recordStart", "Unknown Error trying to open wave device!.\n"));
				break;
			}

			if (hr == MMSYSERR_ALLOCATED)
				return FMOD_ERR_OUTPUT_ALLOCATED;

			if (hr == WAVERR_BADFORMAT)
				return FMOD_ERR_OUTPUT_FORMAT;

			return FMOD_ERR_OUTPUT_CREATEBUFFER;
		}
		
		mRecordData = (char*)FMOD_Memory_Calloc(mRecordBlockLenBytes * WINMM_INPUT_BLOCKS);

		wavehdr_tag* wavehdr;
		for (int count = 0; count < WINMM_INPUT_BLOCKS; count++)
		{
			wavehdr = &mRecordBlock[count].wavehdr;
			mRecordBlock[count].data = &mRecordData[count * mRecordBlockLenBytes];

			wavehdr->dwFlags = 0;
			wavehdr->lpData = mRecordBlock[count].data;
			wavehdr->dwBufferLength = mRecordBlockLenBytes;
			wavehdr->dwBytesRecorded = mRecordBlockLenBytes;
			wavehdr->dwUser = count;
			wavehdr->dwLoops = 0;
		}

		for (int count = 0; count < WINMM_INPUT_BLOCKS - 1; count++)
		{
			wavehdr = &mRecordBlock[count].wavehdr;
			
			hr = waveInPrepareHeader(mRecordHandle, wavehdr, sizeof(*wavehdr));

			if (hr != S_OK)
			{
				mRecording = false;
				return FMOD_ERR_OUTPUT_CREATEBUFFER;
			}

			hr = waveInAddBuffer(mRecordHandle, wavehdr, sizeof(*wavehdr));
			
			if (hr != S_OK)
			{
				mRecording = false;
				return FMOD_ERR_OUTPUT_CREATEBUFFER;
			}
		}

		mRecordCurrentBlock = 0;
		mRecordNextBlock = 0;
		mRecording = true;

		FMOD_RESULT inited = mRecordThread.initThread("FMOD Record thread", (void(*)(void*))recordThreadCallback, this, Thread::PRIORITY_CRITICAL, NULL, 0, true, 0, mSystem);

		if (inited != FMOD_OK)
			return inited;

		hr = waveInStart(mRecordHandle);

		if (hr != S_OK)
		{
			mRecording = false;
			return FMOD_ERR_RECORD;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::recordStop(FMOD_RECORDING_INFO* recordinfo)
	{
		mRecording = false;

		mRecordThread.closeThread();
		waveInReset(mRecordHandle);
		waveInClose(mRecordHandle);

		for (int count = 0; count < WINMM_INPUT_BLOCKS; count++)
		{
			waveInUnprepareHeader(mRecordHandle, &mRecordBlock[count].wavehdr, sizeof(WAVEHDR));
			mRecordBlock[count].data = NULL;
		}

		if (mRecordData != NULL)
		{
			FMOD_Memory_Free(mRecordData);
			mRecordData = NULL;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::recordGetPosition(FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm)
	{
		if (pcm == NULL)
			return FMOD_ERR_INVALID_PARAM;

		if (mRecordBlockAlign == 0)
			return FMOD_ERR_INTERNAL;

		*pcm = mRecordBlockLenBytes * (mRecordCurrentBlock % WINMM_INPUT_BLOCKS) / mRecordBlockAlign;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWinMM::recordLock(FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		unsigned int lenbytes = mRecordBlockLenBytes * WINMM_INPUT_BLOCKS;

		if (length > lenbytes)
			length = lenbytes;

		if (offset >= lenbytes)
		{
			*ptr1 = NULL;
			*ptr2 = NULL;

			*len1 = 0;
			*len2 = 0;

			return FMOD_ERR_INVALID_PARAM;
		}

		*ptr1 = &mRecordData[offset];

		if (length + offset > lenbytes)
		{
			*len1 = lenbytes - offset;
			*ptr2 = mRecordData;
			*len2 = length - (lenbytes - offset);
		}
		else
		{
			*len1 = length;
			*ptr2 = NULL;
			*len2 = 0;
		}

		return FMOD_OK;
	}
#endif


	FMOD_RESULT F_CALLBACK OutputWinMM::getNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numdrivers)
	{
		return ((OutputWinMM*)output)->getNumDrivers(numdrivers);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::getDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputWinMM*)output)->getDriverInfo(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::getDriverInfoWCallback(FMOD_OUTPUT_STATE* output, int id, short* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputWinMM*)output)->getDriverInfoW(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::getDriverCapsCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_CAPS* caps)
	{
		return ((OutputWinMM*)output)->getDriverCaps(id, caps);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::initCallback(FMOD_OUTPUT_STATE* output, int selecteddriver, FMOD_INITFLAGS flags, int* outputrate, int outputchannels, FMOD_SOUND_FORMAT* outputformat, int dspbufferlength, int dspnumbuffers, void* extradriverdata)
	{
		return ((OutputWinMM*)output)->init(selecteddriver, flags, outputrate, outputchannels, outputformat, dspbufferlength, dspnumbuffers, extradriverdata);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::closeCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputWinMM*)output)->close();
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::startCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputWinMM*)output)->start();
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::stopCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputWinMM*)output)->stop();
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::getHandleCallback(FMOD_OUTPUT_STATE* output, void** handle)
	{
		return ((OutputWinMM*)output)->getHandle(handle);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::getPositionCallback(FMOD_OUTPUT_STATE* output, unsigned int* pcm)
	{
		return ((OutputWinMM*)output)->getPosition(pcm);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::lockCallback(FMOD_OUTPUT_STATE* output, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		return ((OutputWinMM*)output)->lock(offset, length, ptr1, ptr2, len1, len2);
	}

#ifdef FMOD_SUPPORT_RECORDING
	FMOD_RESULT F_CALLBACK OutputWinMM::recordGetNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numdrivers)
	{
		return ((OutputWinMM*)output)->recordGetNumDrivers(numdrivers);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::recordGetDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputWinMM*)output)->recordGetDriverInfo(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::recordGetDriverInfoWCallback(FMOD_OUTPUT_STATE* output, int id, __int16* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputWinMM*)output)->recordGetDriverInfoW(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::recordStartCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, Sound* sound, int loop)
	{
		return ((OutputWinMM*)output)->recordStart(recordinfo, sound, loop);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::recordStopCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo)
	{
		return ((OutputWinMM*)output)->recordStop(recordinfo);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::recordGetPositionCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm)
	{
		return ((OutputWinMM*)output)->recordGetPosition(recordinfo, pcm);
	}

	FMOD_RESULT F_CALLBACK OutputWinMM::recordLockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		return ((OutputWinMM*)output)->recordLock(recordinfo, offset, length, ptr1, ptr2, len1, len2);
	}
#endif

};

#endif