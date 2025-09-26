#include "fmod_systemi.h"
#include "fmod_output_asio.h"

#ifdef FMOD_SUPPORT_ASIO

namespace FMOD
{
	FMOD_OUTPUT_DESCRIPTION_EX outputasio;
	FMOD::OutputASIO* gASIOObject;


	FMOD_OUTPUT_DESCRIPTION_EX* OutputASIO::getDescriptionEx()
	{
		memset(&outputasio, 0, sizeof(outputasio));

		outputasio.name = "FMOD ASIO Output";
		outputasio.version = 0x00010100;
		outputasio.polling = FALSE;

		outputasio.getnumdrivers = getNumDriversCallback;
		outputasio.getdrivername = getDriverNameCallback;
		outputasio.getdrivercaps = getDriverCapsCallback;
		outputasio.init = initCallback;
		outputasio.close = closeCallback;
		outputasio.start = startCallback;
		outputasio.stop = stopCallback;
		outputasio.gethandle = getHandleCallback;

#ifdef FMOD_SUPPORT_RECORDING
		outputasio.record_getnumdrivers = recordGetNumDriversCallback;
		outputasio.record_getdriverinfo = recordGetDriverInfoCallback;
		outputasio.record_start = (FMOD_OUTPUT_RECORDSTARTCALLBACK)recordStartCallback;
		outputasio.record_stop = recordStopCallback;
		outputasio.record_getposition = recordGetPositionCallback;
		outputasio.record_lock = recordLockCallback;
		outputasio.record_unlock = recordUnlockCallback;
#endif
		
		outputasio.mType = FMOD_OUTPUTTYPE_ASIO;
		outputasio.mSize = sizeof(OutputASIO);

		return &outputasio;
	}

	ASIOTime* OutputASIO::updateMixer(ASIOTime* timeInfo, long index, ASIOBool processNow)
	{
		int channels;

		if (mSystem->mSpeakerMode > FMOD_SPEAKERMODE_MYEARS)
		{
			if (mSystem->mSpeakerMode != FMOD_SPEAKERMODE_STEREO_LINEAR)
				channels = mSystem->mMaxOutputChannels;
			else
				channels = 2;
		}
		else if (mSystem->mSpeakerMode >= FMOD_SPEAKERMODE_SRS5_1_MATRIX)
		{
			// stereo-compatible
			channels = 2;
		}
		else if (mSystem->mSpeakerMode != FMOD_SPEAKERMODE_STEREO)
		{
			channels = mSystem->mMaxOutputChannels;
		}
		else
		{
			channels = 2;
		}

		float volume = 1.0f;

#ifdef FMOD_SUPPORT_RECORDING
		// this is broken code so fmodex can't record from asio devices
		if (mRecordNumActive != 0 && mRecordSound != NULL)
		{
			for (int i = 0; i < mInputChannels + mOutputChannels; i++)
			{
				if (mBufferInfo[i].isInput)
				{
					int chan = mBufferInfo[i].channelNum;

					if (chan >= mRecordSound->mChannels)
						continue;

					float* dest = &mRecordBuffer[mRecordSound->mChannels * mRecordPosition + chan];

					switch (mChannelInfo[i].type)
					{
					case ASIOSTInt16MSB:
					case ASIOSTInt16LSB:
						DSPI::convert(dest, mBufferInfo[i].buffers[index], mRecordFormat, FMOD_SOUND_FORMAT_PCM16, mBufferPreferredSize, mRecordSound->mChannels, 1, volume);
						break;
					case ASIOSTInt24MSB:
					case ASIOSTInt24LSB:
						DSPI::convert(dest, mBufferInfo[i].buffers[index], mRecordFormat, FMOD_SOUND_FORMAT_PCM24, mBufferPreferredSize, mRecordSound->mChannels, 1, volume);
						break;
					case ASIOSTInt32MSB:
					case ASIOSTInt32LSB:
						DSPI::convert(dest, mBufferInfo[i].buffers[index], mRecordFormat, FMOD_SOUND_FORMAT_PCM32, mBufferPreferredSize, mRecordSound->mChannels, 1, volume);
						break;
					case ASIOSTFloat32MSB:
					case ASIOSTFloat32LSB:
						DSPI::convert(dest, mBufferInfo[i].buffers[index], mRecordFormat, FMOD_SOUND_FORMAT_PCMFLOAT, mBufferPreferredSize, mRecordSound->mChannels, 1, volume);
						break;
					case ASIOSTFloat64MSB:
					{
						double* inbuffer = (double*)mBufferInfo[i].buffers[index];
						int pos = 0;

						if (mBufferPreferredSize >= 4)
						{
							do
							{
								dest[pos] = inbuffer[pos * mRecordSound->mChannels];
								dest[pos + 1] = inbuffer[(pos + 1) * mRecordSound->mChannels];
								dest[pos + 2] = inbuffer[(pos + 2) * mRecordSound->mChannels];
								dest[pos + 3] = inbuffer[(pos + 3) * mRecordSound->mChannels];

								pos += 4;
							} while (pos < mBufferPreferredSize - 3);
						}
						for (; pos < mBufferPreferredSize; pos++)
							dest[pos] = inbuffer[pos * mRecordSound->mChannels];
					}
						break;
					case ASIOSTInt32MSB16:
					case ASIOSTInt32MSB18:
					case ASIOSTInt32MSB20:
					case ASIOSTInt32MSB24:
					case ASIOSTInt32LSB16:
					case ASIOSTInt32LSB18:
					case ASIOSTInt32LSB20:
					case ASIOSTInt32LSB24:
						memset(dest, 0, mBufferPreferredSize * sizeof(int));
						break;
					case ASIOSTFloat64LSB:
					{
						double* inbuffer = (double*)mBufferInfo[i].buffers[index];
						int pos = 0;

						if (mBufferPreferredSize >= 4)
						{
							do
							{
								dest[pos] = inbuffer[pos * mRecordSound->mChannels];
								dest[pos + 1] = inbuffer[(pos + 1) * mRecordSound->mChannels];
								dest[pos + 2] = inbuffer[(pos + 2) * mRecordSound->mChannels];
								dest[pos + 3] = inbuffer[(pos + 3) * mRecordSound->mChannels];

								pos += 4;
							} while (pos < mBufferPreferredSize - 3);
						}
						for (; pos < mBufferPreferredSize; pos++)
							dest[pos] = inbuffer[pos * mRecordSound->mChannels];
					}
						break;
					default:
						break;
					}
				}
			}

			mRecordPosition += mBufferPreferredSize;

			if (mRecordPosition >= mRecordBufferLength)
			{
				if (mRecordLoop)
					mRecordPosition -= mRecordBufferLength;
				else
					mRecordNumActive = 0;
			}
		}
#endif

		if (mix(mInterleavedBuffer, mBufferPreferredSize) == FMOD_OK)
		{
			int speakernum = 0;
			int totalChannels = mOutputChannels;
#ifdef FMOD_SUPPORT_RECORDING
			totalChannels += mInputChannels;
#endif
			for (int doubleBufferIndex = 0; doubleBufferIndex < totalChannels; doubleBufferIndex++)
			{
				if (!mBufferInfo[doubleBufferIndex].isInput)
				{
					FMOD_SPEAKER speaker = mSystem->mASIOSpeakerList[speakernum];

					if (speaker == FMOD_SPEAKER_NULL || speaker < channels)
					{
						float* region = NULL;

						if (speaker != FMOD_SPEAKER_NULL)
							region = &mInterleavedBuffer[speaker];

						speakernum++;

						switch (mChannelInfo[doubleBufferIndex].type)
						{
						case ASIOSTInt16MSB:
						case ASIOSTInt16LSB:
							if (region == NULL)
								memset(mBufferInfo[doubleBufferIndex].buffers[index], 0, mBufferPreferredSize * sizeof(__int16));
							else
								DSPI::convert(mBufferInfo[doubleBufferIndex].buffers[index], region, FMOD_SOUND_FORMAT_PCM16, FMOD_SOUND_FORMAT_PCMFLOAT, mBufferPreferredSize, 1, channels, volume);
							break;
						case ASIOSTInt24MSB:
						case ASIOSTInt24LSB:
							if (region == NULL)
								memset(mBufferInfo[doubleBufferIndex].buffers[index], 0, mBufferPreferredSize * 3);
							else
								DSPI::convert(mBufferInfo[doubleBufferIndex].buffers[index], region, FMOD_SOUND_FORMAT_PCM24, FMOD_SOUND_FORMAT_PCMFLOAT, mBufferPreferredSize, 1, channels, volume);
							break;
						case ASIOSTInt32MSB:
						case ASIOSTInt32LSB:
							if (region == NULL)
								memset(mBufferInfo[doubleBufferIndex].buffers[index], 0, mBufferPreferredSize * sizeof(int));
							else
								DSPI::convert(mBufferInfo[doubleBufferIndex].buffers[index], region, FMOD_SOUND_FORMAT_PCM32, FMOD_SOUND_FORMAT_PCMFLOAT, mBufferPreferredSize, 1, channels, volume);
							break;
						case ASIOSTFloat32MSB:
						case ASIOSTFloat32LSB:
							if (region == NULL)
								memset(mBufferInfo[doubleBufferIndex].buffers[index], 0, mBufferPreferredSize * sizeof(float));
							else
								DSPI::convert(mBufferInfo[doubleBufferIndex].buffers[index], region, FMOD_SOUND_FORMAT_PCMFLOAT, FMOD_SOUND_FORMAT_PCMFLOAT, mBufferPreferredSize, 1, channels, volume);
							break;
						case ASIOSTFloat64MSB:
							if (region == NULL)
								memset(mBufferInfo[doubleBufferIndex].buffers[index], 0, mBufferPreferredSize * sizeof(double));
							else
							{
								double* dest = (double*)mBufferInfo[doubleBufferIndex].buffers[index];
								int pos = 0;

								if (mBufferPreferredSize >= 4)
								{
									int iterations = ((mBufferPreferredSize - 4) / 4) + 1;

									pos = iterations * 4;
									
									for (int i = 0; i < iterations; i++)
									{
										dest[i] = region[i * (4 * channels)];
										dest[i + 1] = region[i * (4 * channels) + channels];
										dest[i + 2] = region[i * (4 * channels) + 2 * channels];
										dest[i + 3] = region[i * (4 * channels) + 3 * channels];
									}
								}

								for (int i = 0; i + pos < mBufferPreferredSize; i++)
									dest[i + pos] = region[pos * (channels + i)];

							}
							break;
						case ASIOSTInt32MSB16:
						case ASIOSTInt32MSB18:
						case ASIOSTInt32MSB20:
						case ASIOSTInt32MSB24:
						case ASIOSTInt32LSB16:
						case ASIOSTInt32LSB18:
						case ASIOSTInt32LSB20:
						case ASIOSTInt32LSB24:
							memset(mBufferInfo[doubleBufferIndex].buffers[index], 0, mBufferPreferredSize * sizeof(int));
							break;
						case ASIOSTFloat64LSB:
							if (region == NULL)
								memset(mBufferInfo[doubleBufferIndex].buffers[index], 0, mBufferPreferredSize * sizeof(double));
							else
							{
								double* dest = (double*)mBufferInfo[doubleBufferIndex].buffers[index];
								int pos = 0;

								if (mBufferPreferredSize >= 4)
								{
									int iterations = ((mBufferPreferredSize - 4) / 4) + 1;

									pos = iterations * 4;

									for (int i = 0; i < iterations; i++)
									{
										dest[i] = region[i * (4 * channels)];
										dest[i + 1] = region[i * (4 * channels) + channels];
										dest[i + 2] = region[i * (4 * channels) + 2 * channels];
										dest[i + 3] = region[i * (4 * channels) + 3 * channels];
									}
								}

								for (int i = 0; i + pos < mBufferPreferredSize; i++)
									dest[i + pos] = region[pos * (channels + i)];
							}
							break;
						default:
							break;
						}
					}
				}
			}

			if (mPostOutput)
				ASIOOutputReady();

		}

		return NULL;
	}

	void OutputASIO::bufferSwitch(long index, ASIOBool processNow)
	{
		ASIOTime timeInfo;

		memset(&timeInfo, 0, sizeof(ASIOTime));
		
		if (!ASIOGetSamplePosition(&timeInfo.timeInfo.samplePosition, &timeInfo.timeInfo.systemTime))
			timeInfo.timeInfo.flags = kSystemTimeValid | kSamplePositionValid;

		gASIOObject->updateMixer(&timeInfo, index, processNow);
	}

	void OutputASIO::sampleRateChanged(ASIOSampleRate sRate)
	{
	}

	long OutputASIO::asioMessage(long selector, long value, void* message, double* opt)
	{
		// currently the parameters "value", "message" and "opt" are not used.
		long ret = 0;
		switch (selector)
		{
		case kAsioSelectorSupported:
			if (value == kAsioResetRequest
				|| value == kAsioEngineVersion
				|| value == kAsioResyncRequest
				|| value == kAsioLatenciesChanged
				// the following three were added for ASIO 2.0, you don't necessarily have to support them
				|| value == kAsioSupportsTimeInfo
				|| value == kAsioSupportsTimeCode
				|| value == kAsioSupportsInputMonitor)
				ret = 1L;
			break;
		case kAsioResetRequest:
			// defer the task and perform the reset of the driver during the next "safe" situation
			// You cannot reset the driver right now, as this code is called from the driver.
			// Reset the driver is done by completely destruct is. I.e. ASIOStop(), ASIODisposeBuffers(), Destruction
			// Afterwards you initialize the driver again.
			//asioDriverInfo.stopped;  // In this sample the processing will just stop
			ret = 1L;
			break;
		case kAsioResyncRequest:
			// This informs the application, that the driver encountered some non fatal data loss.
			// It is used for synchronization purposes of different media.
			// Added mainly to work around the Win16Mutex problems in Windows 95/98 with the
			// Windows Multimedia system, which could loose data because the Mutex was hold too long
			// by another thread.
			// However a driver can issue it in other situations, too.
			ret = 1L;
			break;
		case kAsioLatenciesChanged:
			// This will inform the host application that the drivers were latencies changed.
			// Beware, it this does not mean that the buffer sizes have changed!
			// You might need to update internal delay data.
			ret = 1L;
			break;
		case kAsioEngineVersion:
			// return the supported ASIO version of the host application
			// If a host applications does not implement this selector, ASIO 1.0 is assumed
			// by the driver
			ret = 2L;
			break;
		case kAsioSupportsTimeInfo:
			// informs the driver wether the asioCallbacks.bufferSwitchTimeInfo() callback
			// is supported.
			// For compatibility with ASIO 1.0 drivers the host application should always support
			// the "old" bufferSwitch method, too.
			ret = 1;
			break;
		case kAsioSupportsTimeCode:
			// informs the driver wether application is interested in time code info.
			// If an application does not need to know about time code, the driver has less work
			// to do.
			ret = 0;
			break;
		}
		return ret;
	}

	ASIOTime* OutputASIO::bufferSwitchTimeInfo(ASIOTime* timeInfo, long index, ASIOBool processNow)
	{
		gASIOObject->updateMixer(timeInfo, index, processNow);
		return NULL;
	}

	FMOD_RESULT OutputASIO::getNumDrivers(int* numDrivers)
	{
		Plugin::init();

		if (mHandle == NULL)
		{
			mHandle = FMOD_Object_Calloc(AsioDrivers);
			if (mHandle == NULL)
				return FMOD_ERR_MEMORY;
		}

		*numDrivers = mHandle->asioGetNumDev();

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::getDriverName(int id, char* name, int namelen)
	{
		Plugin::init();

		if (name != NULL && namelen >= 1)
		{
			mHandle = FMOD_Object_Calloc(AsioDrivers);
			if (mHandle == NULL)
				return FMOD_ERR_MEMORY;

			mHandle->asioGetDriverName(id, name, namelen);
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::getDriverCaps(int id, FMOD_CAPS* caps)
	{
		Plugin::init();

		if (mHandle == NULL)
		{
			mHandle = FMOD_Object_Calloc(AsioDrivers);
			if (mHandle == NULL)
				return FMOD_ERR_MEMORY;
		}

		if (mHandle->asioGetNumDev() <= 0)
		{
			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::getDriverCaps", "Error - No sound devices!\n"));
			return FMOD_ERR_PLUGIN_RESOURCE;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::init(int selecteddriver, FMOD_INITFLAGS flags, int* outputrate, int outputchannels, FMOD_SOUND_FORMAT* outputformat, int dspbufferlength, int dspnumbuffers, void* extradriverdata)
	{
		Plugin::init();

		if (ASIOOutputReady() != ASE_NotPresent)
		{
			FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputASIO::init", "Error - Only one ASIO instance allowed!\n"));
			return FMOD_ERR_OUTPUT_INIT;
		}

		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputASIO::init", "Initializing.\n"));

		if (mHandle == NULL)
		{
			mHandle = FMOD_Object_Calloc(AsioDrivers);
			if (mHandle == NULL)
				return FMOD_ERR_MEMORY;
		}

		if (mHandle->asioGetNumDev() <= 0)
		{
			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::init", "Error - No sound devices!\n"));
			return FMOD_ERR_PLUGIN_RESOURCE;
		}

		if (selecteddriver < 0)
			selecteddriver = 0;

		char name[256];
		ASIODriverInfo asioinf;

		mHandle->asioGetDriverName(selecteddriver, name, sizeof(name));

		memset(&asioinf, 0, sizeof(asioinf));

		asioinf.sysRef = extradriverdata;

		bool loaded = mHandle->loadDriver(name);

		if (!loaded)
		{
			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::init", "loadDriver failed using %s as the driver name (%d).\n",
				name, loaded));
			return FMOD_ERR_OUTPUT_INIT;
		}

		*outputformat = FMOD_SOUND_FORMAT_PCMFLOAT;

		ASIOError asioResult = ASIOInit(&asioinf);

		if (asioResult != ASE_OK)
		{
			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::init", "ASIOInit failed (%d).\n", asioResult));
			return FMOD_ERR_OUTPUT_INIT;
		}

		asioResult = ASIOGetBufferSize(&mBufferMinSize, &mBufferMaxSize, &mBufferPreferredSize, &mBufferGranularity);

		if (asioResult != ASE_OK)
		{
			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::init", "ASIOGetBufferSize failed (%d).\n", asioResult));
			return FMOD_ERR_OUTPUT_INIT;
		}

		ASIOSampleRate rate;

		asioResult = ASIOGetSampleRate(&rate);

		if (asioResult != ASE_OK)
		{
			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::init", "ASIOGetSampleRate failed (%d).\n", asioResult));
			return FMOD_ERR_OUTPUT_INIT;
		}

		*outputrate = (int)rate;

		mPostOutput = ASIOOutputReady() == ASE_OK;

		asioResult = ASIOGetChannels(&mInputChannels, &mOutputChannels);

		if (asioResult != ASE_OK)
		{
			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::init", "ASIOGetChannels failed (%d).\n", asioResult));
			return FMOD_ERR_OUTPUT_INIT;
		}

		int totalChannels = mOutputChannels;
#ifdef FMOD_SUPPORT_RECORDING
		totalChannels += mInputChannels;
#endif

		mBufferInfo = (ASIOBufferInfo*)FMOD_Memory_Calloc(sizeof(ASIOBufferInfo) * (totalChannels));

		if (mBufferInfo == NULL)
			return FMOD_ERR_MEMORY;

		mChannelInfo = (ASIOChannelInfo*)FMOD_Memory_Calloc(sizeof(ASIOChannelInfo) * (totalChannels));

		if (mChannelInfo == NULL)
		{
			FMOD_Memory_Free(mBufferInfo);
			mBufferInfo = NULL;

			return FMOD_ERR_MEMORY;
		}

		unsigned int bytes;
		SoundI::getBytesFromSamples(mBufferPreferredSize, &bytes, outputchannels, *outputformat);

		mInterleavedBuffer = (float*)FMOD_Memory_Calloc(bytes);

		if (mInterleavedBuffer == NULL)
		{
			FMOD_Memory_Free(mBufferInfo);
			FMOD_Memory_Free(mChannelInfo);

			mBufferInfo = NULL;
			mChannelInfo = NULL;

			return FMOD_ERR_MEMORY;
		}

		int i = 0;

#ifdef FMOD_SUPPORT_RECORDING
		for (i; i < mInputChannels; i++)
		{
			mBufferInfo[i].isInput = ASIOTrue;
			mBufferInfo[i].channelNum = i;
			mBufferInfo[i].buffers[0] = mBufferInfo[i].buffers[1] = NULL;
		}
#endif

		for (int j = 0; j < mOutputChannels; j++)
		{
			mBufferInfo[j + i].isInput = ASIOFalse;
			mBufferInfo[j + i].channelNum = j;
			mBufferInfo[j + i].buffers[0] = mBufferInfo[j].buffers[1] = NULL;
		}

		mCallbacks.bufferSwitch = bufferSwitch;
		mCallbacks.sampleRateDidChange = sampleRateChanged;
		mCallbacks.asioMessage = asioMessage;
		mCallbacks.bufferSwitchTimeInfo = bufferSwitchTimeInfo;

		gASIOObject = this;

		asioResult = ASIOCreateBuffers(mBufferInfo, totalChannels, mBufferPreferredSize, &mCallbacks);

		if (asioResult != ASE_OK)
		{
			FMOD_Memory_Free(mBufferInfo);
			FMOD_Memory_Free(mChannelInfo);
			FMOD_Memory_Free(mInterleavedBuffer);

			mBufferInfo = NULL;
			mChannelInfo = NULL;
			mInterleavedBuffer = NULL;

			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::init", "ASIOCreateBuffers failed (%d).\n", asioResult));
			return FMOD_ERR_OUTPUT_CREATEBUFFER;
		}

		mSystem->mAdvancedSettings.ASIOChannelList = (char**)FMOD_Memory_Calloc(sizeof(char*) * (totalChannels));

		if (mSystem->mAdvancedSettings.ASIOChannelList == NULL)
			return FMOD_ERR_MEMORY;

		mSystem->mAdvancedSettings.ASIONumChannels = 0;

		for (i = 0; i < totalChannels; i++)
		{
			mChannelInfo[i].channel = mBufferInfo[i].channelNum;
			mChannelInfo[i].isInput = mBufferInfo[i].isInput;

			if (ASIOGetChannelInfo(&mChannelInfo[i]) != ASE_OK)
				break;

			if (!mChannelInfo[i].isInput)
			{
				mSystem->mAdvancedSettings.ASIOChannelList[mSystem->mAdvancedSettings.ASIONumChannels] = mChannelInfo[i].name;
				mSystem->mAdvancedSettings.ASIONumChannels++;
			}
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::close()
	{
		Plugin::init();

		if (mBufferInfo != NULL)
		{
			ASIODisposeBuffers();
			ASIOExit();

			FMOD_Memory_Free(mBufferInfo);
			mBufferInfo = NULL;
		}

		if (mChannelInfo != NULL)
		{
			FMOD_Memory_Free(mChannelInfo);
			mChannelInfo = NULL;
		}

		if (mHandle != NULL)
		{
			mHandle->~AsioDrivers();
			FMOD_Memory_Free(mHandle);
			mHandle = NULL;
		}

		if (mSystem->mAdvancedSettings.ASIOChannelList != NULL)
		{
			FMOD_Memory_Free(mSystem->mAdvancedSettings.ASIOChannelList);
			mSystem->mAdvancedSettings.ASIOChannelList = NULL;
			mSystem->mAdvancedSettings.ASIONumChannels = 0;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::start()
	{
		ASIOError asioResult = ASIOStart();

		if (asioResult != ASE_OK)
		{
			FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "OutputASIO::init", "ASIOStart failed (%d).\n", asioResult));
			return FMOD_ERR_OUTPUT_DRIVERCALL;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::stop()
	{
		if (mBufferInfo != NULL)
		{
			if (ASIOStop() != ASE_OK)
				return FMOD_ERR_OUTPUT_DRIVERCALL;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::getHandle(void** handle)
	{
		*handle = mHandle;

		return FMOD_OK;
	}

#ifdef FMOD_SUPPORT_RECORDING
	FMOD_RESULT OutputASIO::recordGetNumDrivers(int* numdrivers)
	{
		if (mHandle == NULL)
		{
			mHandle = FMOD_Object_Calloc(AsioDrivers);
			if (mHandle == NULL)
				return FMOD_ERR_MEMORY;
		}

		if (numdrivers == NULL)
			return FMOD_ERR_INVALID_PARAM;

		*numdrivers = 1; // mHandle->asioGetNumDev();

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::recordGetDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid)
	{
		// only first driver can record
		if (id != 0)
			return FMOD_ERR_INVALID_PARAM;

		if (name != NULL && namelen >= 1)
		{
			if (mHandle == NULL)
			{
				mHandle = FMOD_Object_Calloc(AsioDrivers);
				if (mHandle == NULL)
					return FMOD_ERR_MEMORY;
			}

			mHandle->asioGetDriverName(id, name, namelen);
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::recordStart(FMOD_RECORDING_INFO* recordinfo, Sound* sound, int loop)
	{
		if (sound == NULL)
			return FMOD_ERR_INVALID_PARAM;

		if (mRecordNumActive != 0)
			return FMOD_ERR_UNSUPPORTED;

		recordinfo->mRecordBufferLength = mRecordBufferLength = mBufferPreferredSize * 2; // double-buffered
		recordinfo->mRecordFormat = mRecordFormat = FMOD_SOUND_FORMAT_PCMFLOAT;
		mRecordLoop = loop;
		mRecordSound = (SoundI*) sound;

		mRecordBuffer = (float*)FMOD_Memory_Calloc(mRecordBufferLength * mRecordSound->mChannels * sizeof(float)); // 32 bits - PCMFLOAT

		if (mRecordBuffer == NULL)
			return FMOD_ERR_MEMORY;

		mRecordPosition = 0;

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::recordStop(FMOD_RECORDING_INFO* recordinfo)
	{
		mRecordSound = NULL;

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::recordGetPosition(FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm)
	{
		if (pcm == NULL)
			return FMOD_ERR_INVALID_PARAM;

		*pcm = mRecordPosition;

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::recordLock(FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		if (mRecordSound == NULL)
			return FMOD_ERR_INTERNAL;

		unsigned int bytes;
		if (SoundI::getBytesFromSamples(mRecordBufferLength, &bytes, mRecordSound->mChannels, mRecordFormat) != FMOD_OK)
			return FMOD_ERR_FORMAT;

		if (offset >= bytes)
		{
			*ptr1 = NULL;
			*ptr2 = NULL;
			*len1 = 0;
			*len2 = 0;

			return FMOD_ERR_INVALID_PARAM;
		}

		//printf("sent %d bytes from %d offset | total %d\n", length, offset, bytes);

		*ptr1 = &((char*)mRecordBuffer)[offset];

		if (offset + length > bytes)
		{
			*len1 = bytes - offset;
			*ptr2 = &mRecordBuffer[0];
			*len2 = length - *len1;
		}
		else
		{
			*len1 = length;
			*ptr2 = NULL;
			*len2 = 0;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputASIO::recordUnlock(FMOD_RECORDING_INFO* recordinfo, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2)
	{
		return FMOD_OK;
	}
#endif

	FMOD_RESULT F_CALLBACK OutputASIO::getNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numDrivers)
	{
		return ((OutputASIO*)output)->getNumDrivers(numDrivers);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::getDriverNameCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int nameLen)
	{
		return ((OutputASIO*)output)->getDriverName(id, name, nameLen);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::getDriverCapsCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_CAPS* caps)
	{
		return ((OutputASIO*)output)->getDriverCaps(id, caps);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::initCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_INITFLAGS flags, int* outputRate, int outputChannels, FMOD_SOUND_FORMAT* outputFormat, int dspBufferLength, int dspNumBuffers, void* extraDriverData)
	{
		return ((OutputASIO*)output)->init(id, flags, outputRate, outputChannels, outputFormat, dspBufferLength, dspNumBuffers, extraDriverData);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::closeCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputASIO*)output)->close();
	}

	FMOD_RESULT F_CALLBACK OutputASIO::startCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputASIO*)output)->start();
	}

	FMOD_RESULT F_CALLBACK OutputASIO::stopCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputASIO*)output)->stop();
	}

	FMOD_RESULT F_CALLBACK OutputASIO::getHandleCallback(FMOD_OUTPUT_STATE* output, void** handle)
	{
		return ((OutputASIO*)output)->getHandle(handle);
	}

#ifdef FMOD_SUPPORT_RECORDING
	FMOD_RESULT F_CALLBACK OutputASIO::recordGetNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numdrivers)
	{
		return ((OutputASIO*)output)->recordGetNumDrivers(numdrivers);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::recordGetDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputASIO*)output)->recordGetDriverInfo(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::recordStartCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, FMOD::Sound* sound, int loop)
	{
		return ((OutputASIO*)output)->recordStart(recordinfo, (Sound*)sound, loop);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::recordStopCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo)
	{
		return ((OutputASIO*)output)->recordStop(recordinfo);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::recordGetPositionCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm)
	{
		return ((OutputASIO*)output)->recordGetPosition(recordinfo, pcm);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::recordLockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		return ((OutputASIO*)output)->recordLock(recordinfo, offset, length, ptr1, ptr2, len1, len2);
	}

	FMOD_RESULT F_CALLBACK OutputASIO::recordUnlockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, void* ptr1, void* ptr2, unsigned int len1, unsigned int len2)
	{
		return ((OutputASIO*)output)->recordUnlock(recordinfo, ptr1, ptr2, len1, len2);
	}
#endif

};

#endif
