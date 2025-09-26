#include "fmod_settings.h"


#ifdef FMOD_SUPPORT_WASAPI

#include "fmod.h"
#include "fmod_output_wasapi.h"
#include "fmod_systemi.h"
#include "fmod_file_disk.h"
#include "fmod_stringw.h"


#define SafeRelease(p)	\
if (p != NULL)	\
{	\
	p->Release();	\
	p = NULL;	\
}

#define FreeBuffer(p)	\
if (p != NULL)	\
{	\
	FMOD_Memory_Free(p);	\
	p = NULL;	\
}


namespace FMOD
{
	FMOD_OUTPUT_DESCRIPTION_EX wasapioutput;

	FMOD_RESULT OutputWASAPI::cleanUpEnumeration()
	{
		for (int i = 0; i < FMOD_OUTPUT_MAXDRIVERS; i++)
		{
			FreeBuffer(mRenderDrivers[i].desc);
			CoTaskMemFree(mRenderDrivers[i].id);
			mRenderDrivers[i].id = NULL;
		}
		for (int i = 0; i < FMOD_OUTPUT_MAXDRIVERS; i++) 
		{
			FreeBuffer(mCaptureDrivers[i].desc);
			CoTaskMemFree(mCaptureDrivers[i].id);
			mCaptureDrivers[i].id = NULL;
		}

		mNumRenderDrivers = 0;
		mNumCaptureDrivers = 0;

		return FMOD_OK;
	}

	// @SH_CODE: this method was rewritten to avoid labels using
	FMOD_RESULT OutputWASAPI::enumerateDefaultDevices(IMMDeviceEnumerator* pEnumerator)
	{
		PROPVARIANT propDesc, propName;
		IMMDevice* pDevice = NULL;
		IPropertyStore* pProperties = NULL;
		FMOD_RESULT fResult = FMOD_OK;
		wchar_t deviceString[256];

		memset(&deviceString, 0, sizeof(deviceString));
		memset(&propDesc, 0, sizeof(propDesc));
		memset(&propName, 0, sizeof(propName));

		// find output device

		HRESULT hr = pEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &pDevice);

		if SUCCEEDED(hr)
		{
			if SUCCEEDED(pDevice->OpenPropertyStore(0, &pProperties))
			{
				memset(&propDesc, 0, sizeof(propDesc));
				memset(&propName, 0, sizeof(propName));

				if SUCCEEDED(pProperties->GetValue(PKEY_Device_DeviceDesc, &propDesc))
				{
					if SUCCEEDED(pProperties->GetValue(PKEY_DeviceInterface_FriendlyName, &propDesc))
					{
						_snwprintf(deviceString, sizeof(deviceString), L"%s (%s)", propDesc.bstrVal, propName.bstrVal);

						mRenderDrivers[0].desc = (short*)FMOD_Memory_Calloc((FMOD_strlenW((short*)deviceString) + 1) * sizeof(OLECHAR));

						if (mRenderDrivers[0].desc != NULL)
						{
							FMOD_strncpyW((short*)mRenderDrivers[0].desc, (short*)deviceString, FMOD_strlenW((short*)deviceString));

							if SUCCEEDED(pDevice->GetId((LPWSTR*)&mRenderDrivers[0].id))
							{
								mNumRenderDrivers++;

								PropVariantClear(&propDesc);
								PropVariantClear(&propName);
								SafeRelease(pProperties);
								SafeRelease(pDevice);
								memset(&propDesc, 0, sizeof(propDesc));
								memset(&propName, 0, sizeof(propName));
							}
							else
								fResult = FMOD_ERR_OUTPUT_INIT;
						}
						else
							fResult = FMOD_ERR_MEMORY;
					}
					else
						fResult = FMOD_ERR_OUTPUT_INIT;
				}
				else
					fResult = FMOD_ERR_OUTPUT_INIT;
			}
			else
				fResult = FMOD_ERR_OUTPUT_INIT;
		}
		else if (hr != E_NOTFOUND)
			fResult = FMOD_ERR_OUTPUT_INIT;

		// find record device

		hr = pEnumerator->GetDefaultAudioEndpoint(eCapture, eConsole, &pDevice);
		
		if SUCCEEDED(hr)
		{
			if SUCCEEDED(pDevice->OpenPropertyStore(STGM_READ, &pProperties))
			{
				memset(&propDesc, 0, sizeof(propDesc));
				memset(&propName, 0, sizeof(propName));

				if SUCCEEDED(pProperties->GetValue(PKEY_Device_DeviceDesc, &propDesc))
				{
					if SUCCEEDED(pProperties->GetValue(PKEY_DeviceInterface_FriendlyName, &propDesc))
					{
						_snwprintf(deviceString, sizeof(deviceString), L"%s (%s)", propDesc.bstrVal, propName.bstrVal);

						mCaptureDrivers[0].desc = (short*)FMOD_Memory_Calloc((FMOD_strlenW((short*)deviceString) + 1) * sizeof(OLECHAR));

						if (mCaptureDrivers[0].desc != NULL)
						{
							FMOD_strncpyW((short*)mCaptureDrivers[0].desc, (short*)deviceString, FMOD_strlenW((short*)deviceString));

							if SUCCEEDED(pDevice->GetId((LPWSTR*)&mCaptureDrivers[0].id))
							{
								mNumCaptureDrivers++;
							}
							else
								fResult = FMOD_ERR_OUTPUT_INIT;
						}
						else
							fResult = FMOD_ERR_MEMORY;
					}
					else
						fResult = FMOD_ERR_OUTPUT_INIT;
				}
				else
					fResult = FMOD_ERR_OUTPUT_INIT;
			}
			else
				fResult = FMOD_ERR_OUTPUT_INIT;
		}
		else if (hr != E_NOTFOUND)
			fResult = FMOD_ERR_OUTPUT_INIT;

	Exit:
		PropVariantClear(&propDesc);
		PropVariantClear(&propName);
		SafeRelease(pProperties);

		if (pDevice != NULL)
			pDevice->Release();

		return FMOD_OK;
	}

	// @SH_CODE: this method was rewritten to avoid labels using
	FMOD_RESULT OutputWASAPI::enumerate()
	{
		PROPVARIANT propDesc, propName;
		FMOD_RESULT result = FMOD_OK;
		memset(&propDesc, 0, sizeof(propDesc));
		memset(&propName, 0, sizeof(propName));

		Plugin::init();

		IMMDeviceEnumerator* pEnumerator = NULL;
		IMMDeviceCollection* pCollection = NULL;
		IMMDevice* pDevice = NULL;
		IPropertyStore* pProperties = NULL;
		unsigned int numDevices = 0;
		wchar_t deviceString[256];

		if (mEnumerated)
			return FMOD_OK;

		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::enumerate", "Enumerating...\n"));

		if (!mCoInitialized)
		{
			FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::enumerate", "Initialilse COM library.\n"));

			if (CoInitialize(NULL) <= S_FALSE)
				mCoInitialized = true;
		}

		if SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, IID_PPV_ARGS(&pEnumerator)))
		{
			FMOD_RESULT systemRet = enumerateDefaultDevices(pEnumerator);
			if (systemRet == FMOD_OK)
			{


				if (SUCCEEDED(pEnumerator->EnumAudioEndpoints(eAll, DEVICE_STATE_ACTIVE, &pCollection)) &&
					SUCCEEDED(pCollection->GetCount(&numDevices)))
				{
					IMMEndpoint* pEndpoint;
					LPWSTR deviceID;
					EDataFlow dataFlow;

					for (unsigned int deviceIndex = 0; deviceIndex < numDevices; deviceIndex++)
					{
						memset(deviceString, 0, sizeof(deviceString));

						deviceID = NULL;
						pEndpoint = NULL;

						dataFlow = eAll;

						if FAILED(pCollection->Item(deviceIndex, &pDevice))
						{
							result = FMOD_ERR_OUTPUT_INIT;
							break;
						}

						if FAILED(pDevice->OpenPropertyStore(STGM_READ, &pProperties))
						{
							result = FMOD_ERR_OUTPUT_INIT;
							break;
						}

						memset(&propDesc, 0, sizeof(propDesc));
						memset(&propName, 0, sizeof(propName));

						if FAILED(pProperties->GetValue(PKEY_Device_DeviceDesc, &propDesc))
						{
							result = FMOD_ERR_OUTPUT_INIT;
							break;
						}

						if FAILED(pProperties->GetValue(PKEY_DeviceInterface_FriendlyName, &propName))
						{
							result = FMOD_ERR_OUTPUT_INIT;
							break;
						}

						_snwprintf(deviceString, sizeof(deviceString), L"%s (%s)", propDesc.bstrVal, propName.bstrVal);

						pDevice->QueryInterface(IID_PPV_ARGS(&pEndpoint));
						pEndpoint->GetDataFlow(&dataFlow);

						if FAILED(pDevice->GetId(&deviceID))
						{
							result = FMOD_ERR_OUTPUT_INIT;
							break;
						}

						// output
						if ((dataFlow == eRender || dataFlow == eAll) && mNumRenderDrivers < FMOD_OUTPUT_MAXDRIVERS)
						{
							// skip default
							if (mRenderDrivers[0].id == NULL || FMOD_strcmpW((short*)deviceID, (short*)mRenderDrivers[0].id))
							{
								mRenderDrivers[mNumRenderDrivers].desc = (short*)FMOD_Memory_Calloc((FMOD_strlenW((short*)deviceString) + 1) * sizeof(OLECHAR));

								if (mRenderDrivers[mNumRenderDrivers].desc == NULL)
								{
									result = FMOD_ERR_MEMORY;
									break;
								}

								FMOD_strncpyW(mRenderDrivers[mNumRenderDrivers].desc, (short*)deviceString, FMOD_strlenW((short*)deviceString));

								if FAILED(pDevice->GetId((LPWSTR*)&mRenderDrivers[mNumRenderDrivers].id))
								{
									result = FMOD_ERR_OUTPUT_INIT;
									break;
								}

								mNumRenderDrivers++;
							}
						}

						// record

						if ((dataFlow == eCapture || dataFlow == eAll) && mNumCaptureDrivers < FMOD_OUTPUT_MAXDRIVERS)
						{
							if (mCaptureDrivers[0].id == NULL || FMOD_strcmpW((short*)deviceID, (short*)mCaptureDrivers[0].id))
							{
								mCaptureDrivers[mNumCaptureDrivers].desc = (short*)FMOD_Memory_Calloc((FMOD_strlenW((short*)deviceString) + 1) * sizeof(OLECHAR));

								if (mCaptureDrivers[mNumCaptureDrivers].desc == NULL)
								{
									result = FMOD_ERR_MEMORY;
									break;
								}

								FMOD_strncpyW(mCaptureDrivers[mNumCaptureDrivers].desc, (short*)deviceString, FMOD_strlenW((short*)deviceString));

								if FAILED(pDevice->GetId((LPWSTR*)&mCaptureDrivers[mNumCaptureDrivers].id))
								{
									result = FMOD_ERR_OUTPUT_INIT;
									break;
								}

								mNumCaptureDrivers++;
							}
						}

						// ascii variant for debug messages
						short driverName[256];
						memset(driverName, 0, sizeof(driverName));
						FMOD_strncpyW(driverName, (short*)deviceString, sizeof(driverName) - 1);
						FMOD_wtoa(driverName);

						FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::enumerate", "Found Driver: \"%s\".\n", driverName));

						CoTaskMemFree(deviceID);
						PropVariantClear(&propDesc);
						PropVariantClear(&propName);

						SafeRelease(pEndpoint);
						SafeRelease(pProperties);
						SafeRelease(pDevice);

					}

					if (result == FMOD_OK)
					{
						SafeRelease(pCollection);
						SafeRelease(pEnumerator);

						mEnumerated = true;
						FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::enumerate", "Done.\n"));

						return result;
					}
				}
				else
					result = FMOD_ERR_OUTPUT_INIT;
			}
			else
				result = systemRet;
		}
		else
			result = FMOD_ERR_COM;

			
		FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputWASAPI::enumerate", "Enumeration Failed!\n"));

	Exit:

		PropVariantClear(&propName);
		PropVariantClear(&propDesc);

		SafeRelease(pProperties);
		SafeRelease(pDevice);
		SafeRelease(pCollection);
		if (pEnumerator != NULL)
			pEnumerator->Release();

		return result;
	}

	FMOD_RESULT OutputWASAPI::parseUUIDString(wchar_t* srcString, FMOD_GUID* destGUID)
	{
		wchar_t dataChunk[9];

		memset(&dataChunk[1], 0, 8 * sizeof(wchar_t));

		for (int i = 0; i < 8; i++)
			dataChunk[i] = srcString[i + 18];

		destGUID->Data1 = wcstoul(dataChunk, 0, 16);

		memset(dataChunk, 0, 4 * sizeof(wchar_t) + 1);

		for (int i = 0; i < 4; i++)
			dataChunk[i] = srcString[i + 27];

		destGUID->Data2 = (unsigned short)wcstoul(dataChunk, 0, 16);

		memset(dataChunk, 0, 4 * sizeof(wchar_t) + 1);

		for (int i = 0; i < 4; i++)
			dataChunk[i] = srcString[i + 32];

		destGUID->Data3 = (unsigned short)wcstoul(dataChunk, 0, 16);

		dataChunk[0] = srcString[37];
		dataChunk[1] = srcString[38];
		dataChunk[2] = dataChunk[3] = dataChunk[4] = 0;

		destGUID->Data4[0] = (byte)wcstoul(dataChunk, 0, 16);

		dataChunk[0] = srcString[39];
		dataChunk[1] = srcString[40];
		dataChunk[2] = dataChunk[3] = dataChunk[4] = 0;

		destGUID->Data4[1] = (byte)wcstoul(dataChunk, 0, 16);

		for (int i = 2; i < 8; i++)
		{
			memset(dataChunk, 0, 4 * sizeof(wchar_t) + 1);
			dataChunk[0] = srcString[i * 2 + 42];
			dataChunk[1] = srcString[i * 2 + 43];
			destGUID->Data4[i] = (byte)wcstoul(dataChunk, 0, 16);
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::feederUpdate()
	{
		unsigned int numFramesPadding = 0;
		byte* pLockedBuffer = NULL;

		if (!mFeederThreadElevated)
		{
			FMOD_OS_LIBRARY* avrtHandle;

			if (FMOD_OS_Library_Load("avrt.dll", &avrtHandle) == FMOD_OK)
			{
				HANDLE(WINAPI*pfn)(LPCSTR, LPDWORD);

				if (FMOD_OS_Library_GetProcAddress(avrtHandle, "AvSetMmThreadCharacteristicsA", (void**)&pfn) == FMOD_OK)
				{
					DWORD taskIndex = 0;

					pfn(mExclusiveMode ? "Pro Audio" : "Audio", &taskIndex);

					FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::feederUpdate", "WASAPI feeder thread set to '%s' characteristic\n", mExclusiveMode ? "Pro Audio" : "Audio"));
				}
			}

			mFeederThreadElevated = true;
		}

		DWORD status = WaitForSingleObject(mFeederEventHandle, mFeederTimeout);

		if (status == WAIT_FAILED || (status == WAIT_TIMEOUT && mFeederTimeout != 3))
		{
			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputWASAPI::feederUpdate", "WASAPI feeder event timer failed or is not responding...\n"));
			return FMOD_ERR_OUTPUT_DRIVERCALL;
		}

		if FAILED(mRenderAudioClient->GetCurrentPadding(&numFramesPadding))
		{
			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputWASAPI::feederUpdate", "Cannot determine buffer usage, aborting mix.\n"));
			return FMOD_ERR_OUTPUT_DRIVERCALL;
		}

		unsigned int pureSize = mRenderBufferLength - numFramesPadding;

		if (numFramesPadding == 0)
			FLOG((FMOD_DEBUG_LEVEL_WARNING, __FILE__, __LINE__, "OutputWASAPI::feederUpdate", "Starvation detected in WASAPI output buffer!\n"));

		if (pureSize > unsigned(mMixerBufferLength))
		{
			pureSize = (unsigned)mMixerBufferLength;
			mFeederTimeout = 3;
			FLOG((FMOD_DEBUG_LEVEL_WARNING, __FILE__, __LINE__, "OutputWASAPI::feederUpdate", "DSP buffer not large enough to satisfy requested read!\n"));
		}
		else
		{
			mFeederTimeout = 500;
		}

		if FAILED(mRenderClient->GetBuffer(pureSize, &pLockedBuffer))
		{
			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputWASAPI::feederUpdate", "Cannot lock the buffer to write data, aborting mix.\n"));
			return FMOD_ERR_OUTPUT_DRIVERCALL;
		}

		int current = mRenderBlockAlign * mMixerReadPosition;
		int total = mRenderBlockAlign * mMixerBufferLength;
		int pure = mRenderBlockAlign * pureSize;

		if (current + pure > total)
		{
			int sizeBytes = total - current;
			memcpy(pLockedBuffer, &mMixerBuffer[current], sizeBytes);
			memcpy(&pLockedBuffer[sizeBytes], mMixerBuffer, pure - sizeBytes);
		}
		else
			memcpy(pLockedBuffer, &mMixerBuffer[current], pure);

		mMixerReadPosition = int(pureSize + mMixerReadPosition) % mMixerBufferLength;

		if FAILED(mRenderClient->ReleaseBuffer(pureSize, 0))
		{
			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputWASAPI::feederUpdate", "Cannot release the write buffer, aborting mix.\n"));
			return FMOD_ERR_OUTPUT_DRIVERCALL;
		}

		mMixerThread.wakeupThread();

		return FMOD_OK;
	}

	// fuckin' mixing method
	FMOD_RESULT OutputWASAPI::mixerUpdate()
	{
		int writeBlock = mMixerWritePosition / mMixerBufferBlockSize;
		int numChannels = 0;
		int readBlock = mMixerReadPosition / mMixerBufferBlockSize;

		mSystem->mDSPTimeStamp.stampIn();

		// unenumerated speakermode
		if (mSystem->mSpeakerMode > FMOD_SPEAKERMODE_MYEARS)
		{
			if (mSystem->mSpeakerMode != FMOD_SPEAKERMODE_STEREO_LINEAR)
				numChannels = mSystem->mMaxOutputChannels;
			else
				numChannels = 2;
		}
		else if (mSystem->mSpeakerMode >= FMOD_SPEAKERMODE_SRS5_1_MATRIX)
		{
			// stereo-compatible
			numChannels = 2;
		}
		else if (mSystem->mSpeakerMode != FMOD_SPEAKERMODE_STEREO)
		{
			numChannels = mSystem->mMaxOutputChannels;
		}
		else
		{
			numChannels = 2;
		}

		FMOD_RESULT systemRet = FMOD_OK;

		for (; writeBlock != readBlock; writeBlock = (writeBlock + 1) % mMixerBufferNumBlocks)
		{
			void* mixLocation = &mMixerBuffer[writeBlock * mMixerBufferBlockSize * mRenderBlockAlign];

			if (mMixerResamplerDSP == NULL)
			{
				//

				if (mMixerChannelConversionBuffer != NULL)
				{
					if (mMixerFormatConversionBuffer != NULL)
					{
						systemRet = mix(mMixerChannelConversionBuffer, mMixerBufferBlockSize);
						if (systemRet != FMOD_OK)
						{
							FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::mixerUpdate", "Mix failed!\n"));
							return systemRet;
						}

						systemRet = channelConvert((float*)mMixerFormatConversionBuffer, (float*)mMixerChannelConversionBuffer, mRenderChannels, numChannels, mMixerBufferBlockSize);
						if (systemRet != FMOD_OK)
							return systemRet;

						systemRet = DSPI::convert(mixLocation, mMixerFormatConversionBuffer, mRenderFormat, FMOD_SOUND_FORMAT_PCMFLOAT, mMixerBufferBlockSize * mRenderChannels, 1, 1, 1.0f);

					}
					else
					{
						systemRet = mix(mMixerChannelConversionBuffer, mMixerBufferBlockSize);
						if (systemRet != FMOD_OK)
						{
							FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::mixerUpdate", "Mix failed!\n"));
							return systemRet;
						}

						systemRet = channelConvert((float*)mixLocation, (float*)mMixerChannelConversionBuffer, mRenderChannels, numChannels, mMixerBufferBlockSize);
					}

					if (systemRet != FMOD_OK)
						return systemRet;

				}
				else
				{
					if (mMixerFormatConversionBuffer != NULL)
					{
						systemRet = mix(mMixerFormatConversionBuffer, mMixerBufferBlockSize);
						if (systemRet != FMOD_OK)
						{
							FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::mixerUpdate", "Mix failed!\n"));
							return systemRet;
						}

						CHECK_RESULT(DSPI::convert(mixLocation, mMixerFormatConversionBuffer, mRenderFormat, FMOD_SOUND_FORMAT_PCMFLOAT, mMixerBufferBlockSize * mRenderChannels, 1, 1, 1.0f));
					}
					else
					{
						systemRet = mix(mMixerFormatConversionBuffer, mMixerBufferBlockSize);

						if (systemRet != FMOD_OK)
						{
							FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::mixerUpdate", "Mix failed!\n"));
							return systemRet;
						}
					}
				}
			}
			else
			{
				if (mMixerChannelConversionBuffer != NULL)
				{
					mMixerResamplerDSP->mBuffer = (float*)mMixerChannelConversionBuffer;

					if (mMixerFormatConversionBuffer == NULL)
					{
						systemRet = mMixerResamplerDSP->read((float**)&mMixerChannelConversionBuffer, &numChannels, &mMixerBufferBlockSize, FMOD_SPEAKERMODE_RAW, numChannels, mDSPTick);

						if (systemRet != FMOD_OK)
							return systemRet;

						systemRet = channelConvert((float*)mixLocation, (float*)mMixerChannelConversionBuffer, mRenderChannels, numChannels, mMixerBufferBlockSize);
					}
					else
					{
						systemRet = mMixerResamplerDSP->read((float**)&mMixerChannelConversionBuffer, &numChannels, &mMixerBufferBlockSize, FMOD_SPEAKERMODE_RAW, numChannels, mDSPTick);

						if (systemRet != FMOD_OK)
							return systemRet;

						systemRet = channelConvert((float*)mMixerFormatConversionBuffer, (float*)mMixerChannelConversionBuffer, mRenderChannels, numChannels, mMixerBufferBlockSize);

						if (systemRet != FMOD_OK)
							return systemRet;

						systemRet = DSPI::convert(mixLocation, mMixerFormatConversionBuffer, mRenderFormat, FMOD_SOUND_FORMAT_PCMFLOAT, mMixerBufferBlockSize* mRenderChannels, 1, 1, 1.0f);
					}
				}
				else
				{
					if (mMixerFormatConversionBuffer == NULL)
					{
						mMixerResamplerDSP->mBuffer = (float*)mixLocation;

						systemRet = mMixerResamplerDSP->read((float**)&mixLocation, &numChannels, &mMixerBufferBlockSize, FMOD_SPEAKERMODE_RAW, numChannels, mDSPTick);

					}
					else
					{
						mMixerResamplerDSP->mBuffer = (float*)mMixerFormatConversionBuffer;

						systemRet = mMixerResamplerDSP->read((float**)&mMixerFormatConversionBuffer, &numChannels, &mMixerBufferBlockSize, FMOD_SPEAKERMODE_RAW, numChannels, mDSPTick);

						if (systemRet != FMOD_OK)
							return systemRet;

						systemRet = DSPI::convert(mixLocation, mMixerFormatConversionBuffer, mRenderFormat, FMOD_SOUND_FORMAT_PCMFLOAT, mMixerBufferBlockSize * mRenderChannels, 1, 1, 1.0f);
					}
				}


				if (systemRet != FMOD_OK)
					return systemRet;

				mDSPTick++;
			}
		}

		mMixerWritePosition = writeBlock * mMixerBufferBlockSize;

#ifdef FMOD_SUPPORT_SOFTWARE
		mSystem->mDSPTimeStamp.stampOut(95);
#endif

		return FMOD_OK;
	}

#ifdef FMOD_SUPPORT_RECORDING
	FMOD_RESULT OutputWASAPI::recordUpdate()
	{
		if (mRecordNumActive == 0)
			return FMOD_OK;

		if (!mRecordThreadElevated)
		{
			FMOD_OS_LIBRARY* avrtHandle;

			if (FMOD_OS_Library_Load("avrt.dll", &avrtHandle) == FMOD_OK)
			{
				HANDLE(WINAPI * pfn)(LPCSTR, LPDWORD);

				if (FMOD_OS_Library_GetProcAddress(avrtHandle, "AvSetMmThreadCharacteristicsA", (void**)&pfn) == FMOD_OK)
				{
					DWORD taskIndex = 0;

					pfn(mExclusiveMode ? "Pro Audio" : "Audio", &taskIndex);

					FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::recordUpdate", "Record thread set to '%s' characteristic\n", mExclusiveMode ? "Pro Audio" : "Audio"));
				}
			}

			mRecordThreadElevated = true;
		}

		DWORD status = WaitForSingleObject(mFeederEventHandle, 2000);

		if (status != ERROR_SUCCESS)
		{
			FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::recordUpdate", "Record event timer not responding...\n"));
			return FMOD_ERR_OUTPUT_DRIVERCALL;
		}

		FMOD_OS_CriticalSection_Enter(mRecordInfoCrit);

		FMOD_RECORDING_INFO* pHead = &mRecordInfoHead;
		FMOD_RECORDING_INFO* pNode = SAFE_CAST(FMOD_RECORDING_INFO, mRecordInfoHead.getNext());

		HRESULT hr;
		unsigned int hasBuffers;
		FMOD_WASAPIRecordMembers* pRecorder;
		char* pDest;
		byte* pLockedBuffer;
		unsigned int numFrames;
		DWORD flags;
		unsigned int buffersLeft, buffersOverride;

		for (; pHead != pNode; pNode = SAFE_CAST(FMOD_RECORDING_INFO, pNode->getNext()))
		{
			hasBuffers = 0;

			if (pNode->mRecordFinished)
				continue;

			pRecorder = (FMOD_WASAPIRecordMembers*)pNode->mRecordPlatformSpecific;

			hr = pRecorder->pCaptureClient->GetNextPacketSize(&hasBuffers);

			if (hr == AUDCLNT_E_DEVICE_INVALIDATED)
			{
				FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::recordUpdate", "Record device has been unplugged, aborting capture.\n"));

				pNode->mRecordFinished = true;
				continue;
			}

			if FAILED(hr)
			{
				FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::recordUpdate", "Cannot determine buffer usage, aborting capture.\n"));
				
				FMOD_OS_CriticalSection_Leave(mRecordInfoCrit);
				return FMOD_ERR_OUTPUT_DRIVERCALL;
			}

			if (hasBuffers == pRecorder->bufferSize)
				FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::recordUpdate", "Overrun detected in WASAPI input buffer!\n"));
			
			while (hasBuffers != 0)
			{
				numFrames = 0;
				pLockedBuffer = NULL;
				flags = 0;

				pDest = &pRecorder->buffer[pRecorder->currentBlock * pRecorder->blockAlign];

				if FAILED(pRecorder->pCaptureClient->GetBuffer(&pLockedBuffer, &numFrames, &flags, NULL, NULL))
				{
					FMOD_OS_CriticalSection_Leave(mRecordInfoCrit);
					return FMOD_ERR_OUTPUT_DRIVERCALL;
				}

				if (pRecorder->fallback)
				{
					for (unsigned int i = 0; i < numFrames; i++)
					{
						memcpy(pDest, &pLockedBuffer[i * 2 * pRecorder->blockAlign], pRecorder->blockAlign);

						pDest += pRecorder->blockAlign;

						// handle overflow
						if (pDest == &pRecorder->buffer[pRecorder->blockAlign * pNode->mRecordBufferLength])
							pDest = pRecorder->buffer;
					}
				}
				else
				{
					if (pRecorder->currentBlock + numFrames > pNode->mRecordBufferLength)
					{
						buffersLeft = pNode->mRecordBufferLength - pRecorder->currentBlock;
						buffersOverride = numFrames - buffersLeft;

						memcpy(pDest, pLockedBuffer, buffersLeft * pRecorder->blockAlign);
						memcpy(pRecorder->buffer, &pLockedBuffer[buffersLeft * pRecorder->blockAlign], buffersOverride * pRecorder->blockAlign);
					}
					else
					{
						memcpy(pDest, pLockedBuffer, numFrames * pRecorder->blockAlign);
					}
				}

				if (FAILED(pRecorder->pCaptureClient->ReleaseBuffer(numFrames)) ||
					FAILED(pRecorder->pCaptureClient->GetNextPacketSize(&hasBuffers)))
				{
					FMOD_OS_CriticalSection_Leave(mRecordInfoCrit);
					return FMOD_ERR_OUTPUT_DRIVERCALL;
				}

				pRecorder->currentBlock = (pRecorder->currentBlock + numFrames) % pNode->mRecordBufferLength;
			}


		}

		FMOD_OS_CriticalSection_Leave(mRecordInfoCrit);


		return FMOD_OK;
	}
#endif

	FMOD_RESULT OutputWASAPI::getNumDrivers(int* numDrivers)
	{
		if (numDrivers == NULL)
			return FMOD_ERR_INVALID_PARAM;

		if (!mEnumerated)
		{
			FMOD_RESULT systemRet = enumerate();
			if (systemRet != FMOD_OK)
				return systemRet;
		}

		*numDrivers = mNumRenderDrivers;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::getDriverInfo(int id, char* name, int nameLen, FMOD_GUID* guid)
	{
		if (!mEnumerated)
		{
			FMOD_RESULT systemRet = enumerate();
			if (systemRet != FMOD_OK)
				return systemRet;
		}

		if (id < 0 || id >= mNumRenderDrivers)
			return FMOD_ERR_INVALID_PARAM;

		if (name != NULL && nameLen >= 1)
		{
			wchar_t driverName[256];

			memset(driverName, 0, sizeof(driverName));

			FMOD_strncpyW((short*)driverName, mRenderDrivers[id].desc, sizeof(driverName) - 1);
			FMOD_wtoa((short*)driverName);
			FMOD_strncpy(name, (char*)driverName, nameLen - 1);
			name[nameLen - 1] = 0;
		}

		if (guid != NULL)
			parseUUIDString(mRenderDrivers[id].id, guid);

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::getDriverInfoW(int id, short* name, int nameLen, FMOD_GUID* guid)
	{
		if (!mEnumerated)
		{
			FMOD_RESULT systemRet = enumerate();
			if (systemRet != FMOD_OK)
				return systemRet;
		}

		if (id < 0 || id >= mNumRenderDrivers)
			return FMOD_ERR_INVALID_PARAM;

		if (name != NULL && nameLen >= 1)
		{
			FMOD_strncpyW((short*)name, mRenderDrivers[id].desc, nameLen - 1);
			name[nameLen - 1] = 0;
		}

		if (guid != NULL)
			parseUUIDString(mRenderDrivers[id].id, guid);

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::getDriverCapsEx(int id, FMOD_CAPS* caps, int* controlPanelOutputRate, FMOD_SPEAKERMODE* controlPanelSpeakerMode)
	{
		IMMDeviceEnumerator* pEnumerator = NULL;
		IMMDevice* pDevice = NULL;
		IAudioClient* pAudioClient = NULL;
		WAVE_FORMATEXTENSIBLE *pWindowsMixFormat = NULL;
		FMOD_RESULT result = FMOD_OK;

		if (!mEnumerated)
			CHECK_RESULT(enumerate());

		if SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, IID_PPV_ARGS(&pEnumerator)))
		{
			if SUCCEEDED(pEnumerator->GetDevice((LPCWSTR)mRenderDrivers[id].id, &pDevice))
			{
				if SUCCEEDED(pDevice->Activate(__uuidof(IAudioClient), CLSCTX_ALL, NULL, (void**)&pAudioClient))
				{
					if SUCCEEDED(pAudioClient->GetMixFormat((PWAVEFORMATEX*)&pWindowsMixFormat))
					{
						switch (pWindowsMixFormat->Format.nChannels)
						{
						case 4:
							*controlPanelSpeakerMode = FMOD_SPEAKERMODE_QUAD;
							break;
						case 6:
							*controlPanelSpeakerMode = FMOD_SPEAKERMODE_5POINT1;
							break;
						case 8:
							*controlPanelSpeakerMode = FMOD_SPEAKERMODE_7POINT1;
							break;
						default:
							*controlPanelSpeakerMode = FMOD_SPEAKERMODE_STEREO;
							break;
						}

						*controlPanelOutputRate = pWindowsMixFormat->Format.nSamplesPerSec;

						*caps = FMOD_CAPS_OUTPUT_FORMAT_PCM8 | FMOD_CAPS_OUTPUT_FORMAT_PCM16 | FMOD_CAPS_OUTPUT_FORMAT_PCM24 | FMOD_CAPS_OUTPUT_FORMAT_PCM32 | FMOD_CAPS_OUTPUT_FORMAT_PCMFLOAT;

						if (pWindowsMixFormat->Format.nChannels > 2)
							*caps |= FMOD_CAPS_OUTPUT_MULTICHANNEL;

					}
					else
						result = FMOD_ERR_OUTPUT_INIT;
				}
				else
					result = FMOD_ERR_OUTPUT_INIT;
			}
			else
				result = FMOD_ERR_OUTPUT_INIT;
		}
		else
			result = FMOD_ERR_OUTPUT_INIT;

		CoTaskMemFree(pWindowsMixFormat);
		SafeRelease(pAudioClient);
		SafeRelease(pDevice);
		
		if (pEnumerator != NULL)
			pEnumerator->Release();

		return result;
	}

	// @SH_CODE: this method was rewritten to avoid labels using
	FMOD_RESULT OutputWASAPI::initEx(int selecteddriver, FMOD_INITFLAGS flags, int* outputrate, int outputchannels, FMOD_SOUND_FORMAT* outputformat, FMOD_SPEAKERMODE* speakermode, int dspbufferlength, int dspnumbuffers, int* hwchannels, void* extradriverdata)
	{
		if (!mEnumerated)
		{
			FMOD_RESULT systemRet = enumerate();
			if (systemRet != FMOD_OK)
				return systemRet;
		}

		FMOD_RESULT fResult = FMOD_OK;
		IMMDeviceEnumerator* pEnumerator = NULL;
		IMMDevice* pDevice = NULL;
		WAVE_FORMATEXTENSIBLE* pWindowsMixFormat = NULL, waveFormat;
		WAVEFORMATEX* pSimilarWaveFormat = NULL;
		byte* pLockedBuffer = NULL;

		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::initEx", "Initialising...\n"));

		if (!mNumRenderDrivers)
		{
			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputWASAPI::initEx", "No output devices found\n"));
			return FMOD_ERR_OUTPUT_INIT;
		}

		if (flags & FMOD_INIT_WASAPI_EXCLUSIVE)
			mExclusiveMode = true;

		if SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, IID_PPV_ARGS(&pEnumerator)))
		{
			parseUUIDString(mRenderDrivers[selecteddriver].id, &mRenderDriverSelected);

			if SUCCEEDED(pEnumerator->GetDevice((LPCWSTR)mRenderDrivers[selecteddriver].id, &pDevice))
			{
				if SUCCEEDED(pDevice->Activate(__uuidof(IAudioClient), CLSCTX_ALL, NULL, (void**)&mRenderAudioClient))
				{
					memset(&waveFormat, 0, sizeof(waveFormat));

					if SUCCEEDED(mRenderAudioClient->GetMixFormat((PWAVEFORMATEX*)&pWindowsMixFormat))
					{
						int bits;

						fResult = SoundI::getBitsFromFormat(*outputformat, &bits);
						if (fResult == FMOD_OK)
						{
							if (outputchannels != pWindowsMixFormat->Format.nChannels && (outputchannels != 1 && outputchannels != 2 || outputchannels >= pWindowsMixFormat->Format.nChannels))
							{
								outputchannels = pWindowsMixFormat->Format.nChannels;
								FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::initEx", "Forcing output channels to match Windows mix format: %d channel(s)\n", outputchannels));
							}

							if (speakermode != NULL)
							{
								switch (outputchannels)
								{
								case 1:
									*speakermode = FMOD_SPEAKERMODE_MONO;
									break;
								case 2:
									// stereo-compatible formats
									if (*speakermode != FMOD_SPEAKERMODE_SRS5_1_MATRIX && *speakermode != FMOD_SPEAKERMODE_DOLBY5_1_MATRIX)
										*speakermode = FMOD_SPEAKERMODE_STEREO;
									break;
								case 4:
									*speakermode = FMOD_SPEAKERMODE_QUAD;
									break;
								case 5:
									*speakermode = FMOD_SPEAKERMODE_SURROUND;
									break;
								case 6:
									*speakermode = FMOD_SPEAKERMODE_5POINT1;
									break;
								case 8:
									*speakermode = FMOD_SPEAKERMODE_7POINT1;
									break;
								default:
									break;
								}
							}

							waveFormat.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
							waveFormat.Format.nChannels = pWindowsMixFormat->Format.nChannels;
							waveFormat.Format.nBlockAlign = waveFormat.Format.nChannels * bits / 8;
							waveFormat.Format.nSamplesPerSec = *outputrate;
							waveFormat.Format.wBitsPerSample = bits;
							waveFormat.Format.nAvgBytesPerSec = *outputrate * waveFormat.Format.nBlockAlign;
							waveFormat.Samples.wValidBitsPerSample = bits;
							waveFormat.Format.cbSize = sizeof(waveFormat.Format) + sizeof(int);
							waveFormat.dwChannelMask = pWindowsMixFormat->dwChannelMask;
							waveFormat.SubFormat = *outputformat == FMOD_SOUND_FORMAT_PCMFLOAT ? FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : FMOD_KSDATAFORMAT_SUBTYPE_PCM;

							bool nonExclusive = !mExclusiveMode;

							HRESULT hr = mRenderAudioClient->IsFormatSupported(!nonExclusive ? AUDCLNT_SHAREMODE_EXCLUSIVE : AUDCLNT_SHAREMODE_SHARED, (const WAVEFORMATEX*)&waveFormat, &pSimilarWaveFormat);

							// fallback to compatible
							if (hr == AUDCLNT_E_UNSUPPORTED_FORMAT || hr == S_FALSE)
							{
								if (mExclusiveMode)
								{
									FMOD_SOUND_FORMAT fallbackFormats[6] = { FMOD_SOUND_FORMAT_PCMFLOAT, FMOD_SOUND_FORMAT_PCM32, FMOD_SOUND_FORMAT_PCM32, FMOD_SOUND_FORMAT_PCM24, FMOD_SOUND_FORMAT_PCM16, FMOD_SOUND_FORMAT_PCM8 };
									int fallbackBits[6] = { 32, 32, 24, 24, 16, 8 };
									int fallbackRates[4] = { *outputrate, (int)pWindowsMixFormat->Format.nSamplesPerSec, 48000, 44100 };
									bool foundCompatible = false;

									for (int i = 0; i < 6; i++)
									{
										if (foundCompatible)
											break;

										bits = 0;
										SoundI::getBitsFromFormat(fallbackFormats[i], &bits);

										*outputformat = fallbackFormats[i];

										waveFormat.Format.wBitsPerSample = bits;
										waveFormat.Format.nBlockAlign = waveFormat.Format.nChannels * bits / 8;
										waveFormat.Samples.wValidBitsPerSample = fallbackBits[i];
										waveFormat.SubFormat = *outputformat == FMOD_SOUND_FORMAT_PCMFLOAT ? FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : FMOD_KSDATAFORMAT_SUBTYPE_PCM;

										for (int j = 0; j < 4; j++)
										{
											if (foundCompatible)
												break;

											waveFormat.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
											waveFormat.Format.nSamplesPerSec = fallbackRates[j];
											waveFormat.Format.cbSize = sizeof(waveFormat.Format) + sizeof(int);
											waveFormat.Format.nAvgBytesPerSec = fallbackRates[j] * waveFormat.Format.nBlockAlign;

											if FAILED(mRenderAudioClient->IsFormatSupported(AUDCLNT_SHAREMODE_EXCLUSIVE, (const WAVEFORMATEX*)&waveFormat.Format, &pSimilarWaveFormat))
											{
												if (*outputformat != FMOD_SOUND_FORMAT_PCM8 && *outputformat != FMOD_SOUND_FORMAT_PCM16)
													continue;

												if (waveFormat.Format.nChannels != 1 && waveFormat.Format.nChannels != 2)
													continue;

												// cbSize=0 for non-ex waveformat
												waveFormat.Format.cbSize = 0;
												waveFormat.Format.wFormatTag = WAVE_FORMAT_PCM;

												if FAILED(mRenderAudioClient->IsFormatSupported(AUDCLNT_SHAREMODE_EXCLUSIVE, (const WAVEFORMATEX*)&waveFormat.Format, &pSimilarWaveFormat))
													continue;
											}

											foundCompatible = true;
										}
									}

								}
								else
								{
									waveFormat.Format.nSamplesPerSec = pWindowsMixFormat->Format.nSamplesPerSec;
									waveFormat.Format.nAvgBytesPerSec = waveFormat.Format.nSamplesPerSec * waveFormat.Format.nBlockAlign;
								}
							}

							mMixerResamplerDSP = false;

							int finalBufferLength;

							if (*outputrate == waveFormat.Format.nSamplesPerSec)
							{
								finalBufferLength = dspbufferlength;
							}
							else
							{
								// resample after fallback op
								FMOD_DSP_DESCRIPTION_EX description;
								memset(&description, 0, sizeof(description));

								description.channels = outputchannels;
								description.mFormat = FMOD_SOUND_FORMAT_PCMFLOAT;
								description.userdata = this;
								description.read = mixerResampleReadCallback;
								description.mResamplerBlockLength = dspbufferlength & ~15; // align to 16

								mMixerResamplerDSP = FMOD_Object_Calloc(DSPResampler);
								// @SH_CODE: possible memory leak
								if (mMixerResamplerDSP == NULL)
									return FMOD_ERR_MEMORY;

								mMixerResamplerDSP->mSystem = mSystem;
								if (outputchannels > 6)
									mSystem->setSoftwareFormat(mSystem->mOutputRate, mSystem->mOutputFormat, 0, outputchannels, mSystem->mResampleMethod);

								if ((fResult = mMixerResamplerDSP->alloc(&description)) != FMOD_OK)
								{
									CoTaskMemFree(pSimilarWaveFormat);
									CoTaskMemFree(pWindowsMixFormat);
									SafeRelease(pDevice);

									if (pEnumerator != NULL)
										pEnumerator->Release();

									return fResult;
								}

								mMixerResamplerDSP->mTargetFrequency = waveFormat.Format.nSamplesPerSec;
								mMixerResamplerDSP->mLength = (unsigned int)-1; // infinite
								mMixerResamplerDSP->mLoopCount = 0;

								if ((fResult = mMixerResamplerDSP->setFrequency((float)*outputrate)) != FMOD_OK || (fResult = mMixerResamplerDSP->setFinished(false)) != FMOD_OK)
								{
									CoTaskMemFree(pSimilarWaveFormat);
									CoTaskMemFree(pWindowsMixFormat);
									SafeRelease(pDevice);

									if (pEnumerator != NULL)
										pEnumerator->Release();

									return fResult;
								}

								finalBufferLength = int(float(dspbufferlength) / float(*outputrate) * float(waveFormat.Format.nSamplesPerSec)); // recompute size
								dspbufferlength = finalBufferLength;
							}

							mMixerChannelConversionBuffer = NULL;
							mRenderChannels = pWindowsMixFormat->Format.nChannels;

							if (outputchannels != waveFormat.Format.nChannels)
							{
								// allocate resample buffer
								mMixerChannelConversionBufferSizeBytes = sizeof(float) * finalBufferLength * outputchannels; 
								mMixerChannelConversionBuffer = (float*)FMOD_Memory_Calloc(mMixerChannelConversionBufferSizeBytes);
							}

							if (outputchannels == waveFormat.Format.nChannels || mMixerChannelConversionBuffer != NULL)
							{
								mMixerFormatConversionBuffer = NULL;

								mRenderFormat = *outputformat;

								if (mRenderFormat != FMOD_SOUND_FORMAT_PCMFLOAT)
								{
									mMixerFormatConversionBufferSizeBytes = sizeof(float) * finalBufferLength * mRenderChannels;
									mMixerFormatConversionBuffer = (float*)FMOD_Memory_Calloc(mMixerFormatConversionBufferSizeBytes);

									if (mMixerFormatConversionBuffer == NULL)
									{
										CoTaskMemFree(pSimilarWaveFormat);
										CoTaskMemFree(pWindowsMixFormat);
										SafeRelease(pDevice);

										if (pEnumerator != NULL)
											pEnumerator->Release();

										return FMOD_ERR_OUTPUT_INIT;
									}

									*outputformat = FMOD_SOUND_FORMAT_PCMFLOAT;
								}

								REFERENCE_TIME hnsRequestedDuration = 0;
								REFERENCE_TIME tmPeriodic;

								if (mExclusiveMode)
								{
									if FAILED(mRenderAudioClient->GetDevicePeriod(NULL, &hnsRequestedDuration))
									{
										CoTaskMemFree(pSimilarWaveFormat);
										CoTaskMemFree(pWindowsMixFormat);
										SafeRelease(pDevice);

										if (pEnumerator != NULL)
											pEnumerator->Release();

										return FMOD_ERR_OUTPUT_INIT;
									}

									tmPeriodic = hnsRequestedDuration;
								}
								else
								{
									if FAILED(mRenderAudioClient->GetDevicePeriod(&hnsRequestedDuration, NULL))
									{
										CoTaskMemFree(pSimilarWaveFormat);
										CoTaskMemFree(pWindowsMixFormat);
										SafeRelease(pDevice);

										if (pEnumerator != NULL)
											pEnumerator->Release();

										return FMOD_ERR_OUTPUT_INIT;
									}

									tmPeriodic = hnsRequestedDuration;
									hnsRequestedDuration *= dspnumbuffers;
								}

								hr = mRenderAudioClient->Initialize(mExclusiveMode ? AUDCLNT_SHAREMODE_EXCLUSIVE : AUDCLNT_SHAREMODE_SHARED, 0, hnsRequestedDuration, tmPeriodic, (const WAVEFORMATEX*)&waveFormat, NULL);

								if (hr == AUDCLNT_E_UNSUPPORTED_FORMAT)
								{
									fResult = FMOD_ERR_OUTPUT_FORMAT;
								}
								else if SUCCEEDED(hr)
								{
									LARGE_INTEGER eventStartTime;

									mRenderBlockAlign = waveFormat.Format.nBlockAlign;
									mMixerBufferBlockSize = dspbufferlength;
									mMixerBufferNumBlocks = dspnumbuffers;
									mFeederTimeout = 500;

									// Negative values indicate relative time
									eventStartTime.QuadPart = -10000;


									mFeederEventHandle = CreateWaitableTimerA(NULL, FALSE, NULL);

									if (mFeederEventHandle != NULL)
									{
										if (SetWaitableTimer(mFeederEventHandle, &eventStartTime, LONG(tmPeriodic / 10000), NULL, NULL, FALSE) != FALSE)
										{
											if SUCCEEDED(mRenderAudioClient->GetBufferSize(&mRenderBufferLength))
											{
												if SUCCEEDED(mRenderAudioClient->GetService(IID_PPV_ARGS(&mRenderClient)))
												{
													if SUCCEEDED(mRenderClient->GetBuffer(mRenderBufferLength, &pLockedBuffer))
													{
														if SUCCEEDED(mRenderClient->ReleaseBuffer(mRenderBufferLength, 0))
														{
															mMixerReadPosition = 0;
															mMixerWritePosition = 0;
															mMixerBufferLength = mMixerBufferNumBlocks * mMixerBufferBlockSize;
															mMixerBuffer = (char*)FMOD_Memory_Calloc(mMixerBufferLength * mRenderBlockAlign);

															if (mMixerBuffer != NULL)
															{
																mInitialised = true;
																mNeedsReset = false;

																FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::initEx", "Done.\n"));
															}
															else
																fResult = FMOD_ERR_MEMORY;
														}
														else
															fResult = FMOD_ERR_OUTPUT_INIT;
													}
													else
														fResult = FMOD_ERR_OUTPUT_INIT;
												}
												else
													fResult = FMOD_ERR_OUTPUT_INIT;
											}
											else
												fResult = FMOD_ERR_OUTPUT_INIT;
										}
										else
											fResult = FMOD_ERR_OUTPUT_INIT;
									}
									else
										fResult = FMOD_ERR_OUTPUT_INIT;
								}
								else
									fResult = FMOD_ERR_OUTPUT_INIT;
							}
							else
								fResult = FMOD_ERR_MEMORY;

						}
						else
							fResult = FMOD_ERR_FORMAT;
					}
					else
						fResult = FMOD_ERR_OUTPUT_INIT;
				}
				else
					fResult = FMOD_ERR_OUTPUT_INIT;
			}
			else
				fResult = FMOD_ERR_OUTPUT_INIT;
		}
		else
			fResult = FMOD_ERR_OUTPUT_INIT;

		Exit:
		CoTaskMemFree(pSimilarWaveFormat);
		CoTaskMemFree(pWindowsMixFormat);
		SafeRelease(pDevice);

		if (pEnumerator != NULL)
			pEnumerator->Release();

		return fResult;
	}

	FMOD_RESULT OutputWASAPI::close()
	{
		Plugin::init();

		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::close", "Closing...\n"));

		SafeRelease(mRenderClient);
		SafeRelease(mRenderAudioClient);

		cleanUpEnumeration();

		if (mMixerResamplerDSP != NULL)
		{
			mMixerResamplerDSP->release();
			mMixerResamplerDSP = NULL;
		}

		FreeBuffer(mMixerChannelConversionBuffer);
		FreeBuffer(mMixerFormatConversionBuffer);
		FreeBuffer(mMixerBuffer);

		if (mFeederEventHandle != NULL)
		{
			CloseHandle(mFeederEventHandle);
			mFeederEventHandle = NULL;
		}

		if (mCoInitialized)
		{
			CoUninitialize();
			mCoInitialized = false;
		}
		
		mInitialised = false;

		mEnumerated = false;

		FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::close", "Done.\n"));

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::start()
	{
		mFeederThreadElevated = false;

		CHECK_RESULT(mFeederThread.initThread("FMOD (WASAPI) feeder thread", (void(*)(void*))feederThreadCallback, this, Thread::PRIORITY_NORMAL, NULL, 0, false, 0, mSystem));

		FMOD_RESULT inited = mMixerThread.initThread("FMOD mixer thread", (void(*)(void*))mixerThreadCallback, this, Thread::PRIORITY_VERYHIGH, NULL, mSystem->mAdvancedSettings.stackSizeMixer, true, 0, mSystem);

		if (inited != FMOD_OK)
		{
			mFeederThread.closeThread();
			return inited;
		}

		if FAILED(mRenderAudioClient->Start())
		{
			mFeederThread.closeThread();
			mMixerThread.closeThread();

			return FMOD_ERR_OUTPUT_DRIVERCALL;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::stop()
	{
		if (!mInitialised)
			return FMOD_OK;

		CHECK_RESULT(mFeederThread.closeThread());

		mFeederThreadElevated = false;

		CHECK_RESULT(mMixerThread.closeThread());

		if FAILED(mRenderAudioClient->Stop())
			return FMOD_ERR_OUTPUT_DRIVERCALL;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::getHandle(void** handle)
	{
		if (handle == NULL)
			return FMOD_ERR_INVALID_PARAM;

		*handle = mRenderClient;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::update()
	{
		if (!mNeedsReset)
			return FMOD_OK;

		FMOD_GUID driverGUID;
		int driver = 0;
		unsigned int bufferLength = 0;
		int numBuffers = 0;

		memset(&driverGUID, 0, sizeof(driverGUID));

		mSystem->getDriver(&driver);

		FMOD_SPEAKERMODE speakerMode = mSystem->mSpeakerMode;
		int sampleRate = mSystem->mOutputRate;
		FMOD_SOUND_FORMAT outputFormat = mSystem->mOutputFormat;

		mSystem->getDSPBufferSize(&bufferLength, &numBuffers);

		int outputChannels;

		if (mSystem->mSpeakerMode > FMOD_SPEAKERMODE_MYEARS)
		{
			if (mSystem->mSpeakerMode != FMOD_SPEAKERMODE_STEREO_LINEAR)
				outputChannels = mSystem->mMaxOutputChannels;
			else
				outputChannels = 2;
		}
		else if (mSystem->mSpeakerMode >= FMOD_SPEAKERMODE_SRS5_1_MATRIX)
		{
			// stereo-compatible
			outputChannels = 2;
		}
		else if (mSystem->mSpeakerMode != FMOD_SPEAKERMODE_STEREO)
		{
			outputChannels = mSystem->mMaxOutputChannels;
		}
		else
		{
			outputChannels = 2;
		}

		stop();
		mSystem->checkDriverList(false);
		enumerate();

		if (driver < mNumRenderDrivers)
			parseUUIDString(mRenderDrivers[driver].id, &driverGUID);

		// handle driver change
		if (!FMOD_memcmp(&driverGUID, &mRenderDriverSelected, sizeof(FMOD_GUID)))
		{
			close();

			FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::update", "Attempting to restart playback after external parameter change.\n"));

			if (initEx(driver, FMOD_INIT_NORMAL, &sampleRate, outputChannels, &outputFormat, &speakerMode, bufferLength, numBuffers, NULL, NULL) == FMOD_OK &&
				mSystem->mOutputRate == sampleRate && mSystem->mOutputFormat == outputFormat && mSystem->mSpeakerMode == speakerMode)
			{
				start();
			}
			else
			{
				if (mSystem->mCallback != NULL)
					mSystem->mCallback((FMOD_SYSTEM*)mSystem, FMOD_SYSTEM_CALLBACKTYPE_DEVICELOST, NULL, NULL);
			}

		}

		mNeedsReset = false;

		return FMOD_OK;
	}

#ifdef FMOD_SUPPORT_RECORDING
	FMOD_RESULT OutputWASAPI::recordGetNumDrivers(int* numdrivers)
	{
		if (numdrivers == NULL)
			return FMOD_ERR_INVALID_PARAM;

		if (!mEnumerated)
			CHECK_RESULT(enumerate());

		*numdrivers = mNumCaptureDrivers;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::recordGetDriverInfo(int id, char* name, int namelen, FMOD_GUID* guid)
	{
		if (!mEnumerated)
			CHECK_RESULT(enumerate());

		if (id < 0 || id >= mNumCaptureDrivers)
			return FMOD_ERR_INVALID_PARAM;

		if (name != NULL && namelen >= 1)
		{
			short driverName[256];

			FMOD_strncpyW(driverName, mCaptureDrivers[id].desc, sizeof(driverName) - 1);
			FMOD_wtoa(driverName);
			FMOD_strncpy(name, (char*)driverName, namelen - 1);
			name[namelen - 1] = 0;
		}

		if (guid != NULL)
			parseUUIDString(mCaptureDrivers[id].id, guid);

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::recordGetDriverInfoW(int id, short* name, int namelen, FMOD_GUID* guid)
	{
		if (!mEnumerated)
			CHECK_RESULT(enumerate());

		if (id < 0 || id >= mNumCaptureDrivers)
			return FMOD_ERR_INVALID_PARAM;

		if (name != NULL && namelen >= 1)
		{
			FMOD_strncpyW(name, mCaptureDrivers[id].desc, namelen - 1);
			name[namelen - 1] = 0;
		}

		if (guid != NULL)
			parseUUIDString(mCaptureDrivers[id].id, guid);

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::recordGetDriverCaps(int id, FMOD_CAPS* caps, int* minfrequency, int* maxfrequency)
	{
		FMOD_RESULT result = FMOD_OK;
		IMMDeviceEnumerator* pEnumerator = NULL;
		IMMDevice* pDevice = NULL;
		IAudioClient* pClient = NULL;
		WAVE_FORMATEXTENSIBLE* pwfx = NULL;


		if (!mEnumerated)
			CHECK_RESULT(enumerate());

		if SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, IID_PPV_ARGS(&pEnumerator)))
		{
			if SUCCEEDED(pEnumerator->GetDevice((LPCWSTR)mCaptureDrivers[id].id, &pDevice))
			{
				if SUCCEEDED(pDevice->Activate(__uuidof(IAudioClient), CLSCTX_ALL, 0, (void**)&pClient))
				{
					if SUCCEEDED(pClient->GetMixFormat((WAVEFORMATEX**)&pwfx))
					{
						*minfrequency = pwfx->Format.nSamplesPerSec;
						*maxfrequency = pwfx->Format.nSamplesPerSec;

						*caps = FMOD_CAPS_OUTPUT_FORMAT_PCM8 | FMOD_CAPS_OUTPUT_FORMAT_PCM16 | FMOD_CAPS_OUTPUT_FORMAT_PCM24 | FMOD_CAPS_OUTPUT_FORMAT_PCM32 | FMOD_CAPS_OUTPUT_FORMAT_PCMFLOAT;

						if (pwfx->Format.nChannels > 2)
							*caps |= FMOD_CAPS_OUTPUT_MULTICHANNEL;
					}
					else
						result = FMOD_ERR_OUTPUT_INIT;
				}
				else
					result = FMOD_ERR_OUTPUT_INIT;
			}
			else
				result = FMOD_ERR_OUTPUT_INIT;
		}
		else
			result = FMOD_ERR_OUTPUT_INIT;

		CoTaskMemFree(pwfx);
		SafeRelease(pClient);
		SafeRelease(pDevice);

		if (pEnumerator != NULL)
			pEnumerator->Release();

		return result;
	}

	FMOD_RESULT OutputWASAPI::recordStart(FMOD_RECORDING_INFO* recordinfo, Sound* sound, int loop)
	{
		FMOD_RESULT result;
		IMMDeviceEnumerator* pEnumerator = NULL;
		IMMDevice* pDevice = NULL;
		WAVE_FORMATEXTENSIBLE* pwfx = NULL;
		WAVEFORMATEX* pwfxclosest = NULL;
		WAVE_FORMATEXTENSIBLE wfx;

		memset(&wfx, 0, sizeof(wfx));

		SoundI* soundi = (SoundI*)sound;

		if (soundi == NULL || soundi->mLength == 0)
			return FMOD_ERR_INVALID_PARAM;

		if (!mEnumerated)
			CHECK_RESULT(enumerate());

		if (mNumCaptureDrivers != 0)
		{
			FMOD_WASAPIRecordMembers* pRecorder = (FMOD_WASAPIRecordMembers *)FMOD_Object_Alloc(FMOD_WASAPIRecordMembers);
			recordinfo->mRecordPlatformSpecific = pRecorder;

			if (pRecorder != NULL)
			{
				if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, IID_PPV_ARGS(&pEnumerator))) &&
					SUCCEEDED(pEnumerator->GetDevice((LPCWSTR)mCaptureDrivers[recordinfo->mRecordId].id, &pDevice)))
				{
					if (SUCCEEDED(pDevice->Activate(__uuidof(IAudioClient), CLSCTX_ALL, NULL, (void**)&pRecorder->pClient)) &&
						SUCCEEDED(pRecorder->pClient->GetMixFormat((WAVEFORMATEX**)&pwfx)))
					{
						int bits;
						result = SoundI::getBitsFromFormat(soundi->mFormat, &bits);

						if (result == FMOD_OK)
						{

							wfx.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
							wfx.Format.nChannels = soundi->mChannels;
							wfx.Format.nBlockAlign = wfx.Format.nChannels * bits / 8;
							wfx.Format.nSamplesPerSec = (int)soundi->mDefaultFrequency;
							wfx.Format.wBitsPerSample = bits;
							wfx.Samples.wValidBitsPerSample = bits;
							wfx.Format.cbSize = sizeof(wfx.Format) + sizeof(int);
							wfx.Format.nAvgBytesPerSec = wfx.Format.nSamplesPerSec * wfx.Format.nBlockAlign;
							wfx.SubFormat = (soundi->mFormat == FMOD_SOUND_FORMAT_PCMFLOAT) ? FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : FMOD_KSDATAFORMAT_SUBTYPE_PCM;

							bool nonExclusive = !mExclusiveMode;

							HRESULT hr = pRecorder->pClient->IsFormatSupported(!nonExclusive ? AUDCLNT_SHAREMODE_EXCLUSIVE : AUDCLNT_SHAREMODE_SHARED, (WAVEFORMATEX*)&wfx, &pwfxclosest);

							if (hr == AUDCLNT_E_UNSUPPORTED_FORMAT || hr == S_FALSE)
							{
								if (soundi->mChannels == 1 && pwfx->Format.nChannels == 2)
								{
									FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::recordStart", "Cannot use requested number of channels natively, FMOD will remix\n"));

									wfx.Format.nChannels = 2;
									wfx.Format.nBlockAlign = wfx.Format.nChannels * wfx.Format.wBitsPerSample / 8;
									wfx.Format.nAvgBytesPerSec = wfx.Format.nSamplesPerSec * wfx.Format.nBlockAlign;
									pRecorder->fallback = true;
								}

								if (soundi->mDefaultFrequency != (float)pwfx->Format.nSamplesPerSec)
								{
									FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "OutputWASAPI::recordStart", "Cannot use requested record frequency natively, FMOD will resample\n"));

									wfx.Format.nSamplesPerSec = pwfx->Format.nSamplesPerSec;
									wfx.Format.nAvgBytesPerSec = pwfx->Format.nSamplesPerSec * wfx.Format.nBlockAlign;
								}
							}

							REFERENCE_TIME duration, period;
							if (mExclusiveMode)
							{
								period = 0;

								if FAILED(pRecorder->pClient->GetDevicePeriod(NULL, &period))
								{
									CoTaskMemFree(pwfxclosest);
									CoTaskMemFree(pwfx);

									SafeRelease(pDevice);

									if (pEnumerator != NULL)
										pEnumerator->Release();

									return FMOD_ERR_OUTPUT_INIT;
								}

								// hnsPeriodicity must be nonzero and equal to hnsBufferDuration
								duration = period;
							}
							else
							{
								// If this parameter is 0, the method sets the device period to its default value
								period = 0;

								if FAILED(pRecorder->pClient->GetDevicePeriod(&period, NULL))
								{
									CoTaskMemFree(pwfxclosest);
									CoTaskMemFree(pwfx);

									SafeRelease(pDevice);

									if (pEnumerator != NULL)
										pEnumerator->Release();

									return FMOD_ERR_OUTPUT_INIT;
								}

								duration = 1000000; // = 1 ms
							}

							hr = pRecorder->pClient->Initialize(mExclusiveMode ? AUDCLNT_SHAREMODE_EXCLUSIVE : AUDCLNT_SHAREMODE_SHARED, 0, duration, period, (WAVEFORMATEX*)&wfx, NULL);

							if (hr == AUDCLNT_E_UNSUPPORTED_FORMAT)
							{
								result = FMOD_ERR_FORMAT;
							}
							else if FAILED(hr)
							{
								result = FMOD_ERR_OUTPUT_INIT;
							}
							else
							{
								recordinfo->mRecordRate = wfx.Format.nSamplesPerSec;
								recordinfo->mRecordFormat = soundi->mFormat;

								if (SUCCEEDED(pRecorder->pClient->GetBufferSize(&pRecorder->bufferSize)) &&
									SUCCEEDED(pRecorder->pClient->GetService(IID_PPV_ARGS(&pRecorder->pCaptureClient))))
								{
									recordinfo->mRecordBufferLength = 100 * recordinfo->mRecordRate / 1000;
									pRecorder->currentBlock = 0;
									pRecorder->blockAlign = soundi->mChannels * wfx.Format.wBitsPerSample / 8;
									pRecorder->buffer = (char*)FMOD_Memory_Calloc(pRecorder->blockAlign * recordinfo->mRecordBufferLength);

									if (pRecorder->buffer != NULL)
									{
										if (!mRecordInitialised)
										{
											LARGE_INTEGER waitTime;

											waitTime.QuadPart = -10000;

											mRecordEventHandle = CreateWaitableTimerA(NULL, FALSE, NULL);

											if (mRecordEventHandle != NULL && SetWaitableTimer(mRecordEventHandle, &waitTime, LONG(period / 10000), NULL, NULL, FALSE) != FALSE)
											{
												result = mRecordThread.initThread("FMOD record thread", (void(*)(void*))recordThreadCallback, this, Thread::PRIORITY_NORMAL, NULL, 0, false, 0, mSystem);

												if (result == FMOD_OK)
												{
													mRecordInitialised = true;

													if FAILED(pRecorder->pClient->Start())
														result = FMOD_ERR_OUTPUT_INIT;
												}
											}
											else
												result = FMOD_ERR_OUTPUT_INIT;
										}
										else
										{
											result = FMOD_OK;

											if FAILED(pRecorder->pClient->Start())
												result = FMOD_ERR_OUTPUT_INIT;
										}
									}
									else
										result = FMOD_ERR_MEMORY;
								}
								else
									result = FMOD_ERR_OUTPUT_INIT;
							}
						}
					}
					else
						result = FMOD_ERR_OUTPUT_INIT;
				}
				else
					result = FMOD_ERR_OUTPUT_INIT;
			}
			else
				result = FMOD_ERR_MEMORY;
		}
		else
		{
			FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "OutputWASAPI::recordStart", "No input sound devices found\n"));

			result = FMOD_ERR_OUTPUT_INIT;
		}

		CoTaskMemFree(pwfxclosest);
		CoTaskMemFree(pwfx);

		SafeRelease(pDevice);

		if (pEnumerator != NULL)
			pEnumerator->Release();

		return result;
	}

	FMOD_RESULT OutputWASAPI::recordStop(FMOD_RECORDING_INFO* recordinfo)
	{
		if (recordinfo != NULL)
		{
			FMOD_WASAPIRecordMembers* pRecorder = (FMOD_WASAPIRecordMembers*)recordinfo->mRecordPlatformSpecific;

			if FAILED(pRecorder->pClient->Stop())
				return FMOD_ERR_OUTPUT_DRIVERCALL;

			SafeRelease(pRecorder->pCaptureClient);
			SafeRelease(pRecorder->pClient);

			FMOD_Memory_Free(pRecorder->buffer);
			FMOD_Memory_Free(pRecorder);
		}

		if (mRecordNumActive)
		{
			CHECK_RESULT(mRecordThread.closeThread());
			
			CloseHandle(mRecordEventHandle);
			
			mRecordEventHandle = NULL;
			mRecordThreadElevated = false;
			mRecordInitialised = false;
		}

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::recordGetPosition(FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm)
	{
		*pcm = ((FMOD_WASAPIRecordMembers*)recordinfo->mRecordPlatformSpecific)->currentBlock;

		return FMOD_OK;
	}

	FMOD_RESULT OutputWASAPI::recordLock(FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		FMOD_WASAPIRecordMembers* pRecorder = (FMOD_WASAPIRecordMembers*)recordinfo->mRecordPlatformSpecific;

		unsigned int bufferSize = bufferSize = (unsigned)pRecorder->blockAlign * recordinfo->mRecordBufferLength;

		unsigned int maxLength = min(length, bufferSize);

		if (offset >= bufferSize)
		{
			*ptr1 = NULL;
			*ptr2 = NULL;
			*len1 = 0;
			*len2 = 0;

			return FMOD_ERR_INVALID_PARAM;
		}

		*ptr1 = &pRecorder->buffer[offset];

		if (offset + maxLength > bufferSize)
		{
			*len1 = bufferSize - offset;
			*ptr2 = pRecorder->buffer;
			*len2 = maxLength + offset - bufferSize;
		}
		else
		{
			*len1 = maxLength;
			*ptr2 = NULL;
			*len2 = 0;
		}

		return FMOD_OK;
	}
#endif


#ifdef FMOD_SUPPORT_MEMORYTRACKER
	/*
	[
	[DESCRIPTION]
	Describe any memory allocations made by this class

	[REMARKS]
	]
	*/
	FMOD_RESULT OutputWASAPI::getMemoryUsedImpl(MemoryTracker* tracker)
	{
		tracker->add(false, FMOD_MEMBITS_OUTPUT, sizeof(*this));

		for (int i = 0; i < mNumRenderDrivers; i++)
		{
			if (mRenderDrivers[i].desc != NULL)
				tracker->add(false, FMOD_MEMBITS_STRING, (FMOD_strlenW(mRenderDrivers[i].desc) + 1) * sizeof(short));
		}

		for (int i = 0; i < mNumCaptureDrivers; i++)
		{
			if (mCaptureDrivers[i].desc != NULL)
				tracker->add(false, FMOD_MEMBITS_STRING, (FMOD_strlenW(mCaptureDrivers[i].desc) + 1) * sizeof(short));
		}

		if (mMixerResamplerDSP == NULL || mMixerResamplerDSP->getMemoryUsed(tracker))
		{
			if (mMixerChannelConversionBuffer != NULL)
				tracker->add(false, FMOD_MEMBITS_OUTPUT, mMixerChannelConversionBufferSizeBytes);

			if (mMixerFormatConversionBuffer != NULL)
				tracker->add(false, FMOD_MEMBITS_OUTPUT, mMixerFormatConversionBufferSizeBytes);

			if (mMixerBuffer != NULL)
				tracker->add(false, FMOD_MEMBITS_OUTPUT, mRenderBlockAlign * mMixerBufferLength);
		}

		return Output::getMemoryUsedImpl(tracker);
	}
#endif


	FMOD_RESULT F_CALLBACK OutputWASAPI::mixerResampleReadCallback(FMOD_DSP_STATE* dsp_state, float* inbuffer, float* outbuffer, unsigned int length, int inchannels, int outchannels)
	{
		DSPI* dspi = (DSPI*)dsp_state;
		OutputWASAPI* output;

		dspi->getUserData((void**)&output);

		return output->mix(outbuffer, length);
	}

	void OutputWASAPI::feederThreadCallback(OutputWASAPI* data)
	{
		// indicates driver change
		if (data->feederUpdate() == FMOD_ERR_OUTPUT_DRIVERCALL)
			data->mNeedsReset = true;
	}

	void OutputWASAPI::mixerThreadCallback(OutputWASAPI* data)
	{
		data->mixerUpdate();
	}

#ifdef FMOD_SUPPORT_RECORDING
	void OutputWASAPI::recordThreadCallback(OutputWASAPI* data)
	{
		data->recordUpdate();
	}
#endif

	FMOD_RESULT OutputWASAPI::channelConvert(float* outbuffer, float* inbuffer, int outchannels, int inchannels, int length)
	{
		if (inchannels > 2)
			return FMOD_ERR_INVALID_PARAM;

		if (outchannels < inchannels)
			return FMOD_ERR_INVALID_PARAM;

		const int multiplier = sizeof(float); 
		memset(outbuffer, 0, multiplier * length * outchannels);

		int ceilBufferLen = 0;

		if (length >= multiplier)
		{
			unsigned int ceilBuffers = (unsigned(length - multiplier) / multiplier) + 1;
			ceilBufferLen = ceilBuffers * multiplier;

			for (unsigned int i = 0; i < ceilBuffers; i++)
			{
				if (inchannels == 1)
				{
					outbuffer[i * (outchannels * 4) + (outchannels * 0) + 0] = inbuffer[i * 4 + 0] * 0.707f;
					outbuffer[i * (outchannels * 4) + (outchannels * 0) + 1] = inbuffer[i * 4 + 0] * 0.707f;
					outbuffer[i * (outchannels * 4) + (outchannels * 1) + 0] = inbuffer[i * 4 + 1] * 0.707f;
					outbuffer[i * (outchannels * 4) + (outchannels * 1) + 1] = inbuffer[i * 4 + 1] * 0.707f;
					outbuffer[i * (outchannels * 4) + (outchannels * 2) + 0] = inbuffer[i * 4 + 2] * 0.707f;
					outbuffer[i * (outchannels * 4) + (outchannels * 2) + 1] = inbuffer[i * 4 + 2] * 0.707f;
					outbuffer[i * (outchannels * 4) + (outchannels * 3) + 0] = inbuffer[i * 4 + 3] * 0.707f;
					outbuffer[i * (outchannels * 4) + (outchannels * 3) + 1] = inbuffer[i * 4 + 3] * 0.707f;

				}
				else if (inchannels == 2)
				{
					outbuffer[i * (outchannels * 4) + (outchannels * 0) + 0] = inbuffer[i * 8 + 0];
					outbuffer[i * (outchannels * 4) + (outchannels * 0) + 1] = inbuffer[i * 8 + 1];
					outbuffer[i * (outchannels * 4) + (outchannels * 1) + 0] = inbuffer[i * 8 + 2];
					outbuffer[i * (outchannels * 4) + (outchannels * 1) + 1] = inbuffer[i * 8 + 3];
					outbuffer[i * (outchannels * 4) + (outchannels * 2) + 0] = inbuffer[i * 8 + 4];
					outbuffer[i * (outchannels * 4) + (outchannels * 2) + 1] = inbuffer[i * 8 + 5];
					outbuffer[i * (outchannels * 4) + (outchannels * 3) + 0] = inbuffer[i * 8 + 6];
					outbuffer[i * (outchannels * 4) + (outchannels * 3) + 1] = inbuffer[i * 8 + 7];
				}
			}
		}

		if (ceilBufferLen < length)
		{
			for (int i = ceilBufferLen; i < length; i++)
			{
				if (inchannels == 1)
				{
					outbuffer[i * outchannels + 0] = inbuffer[i * 2] * 0.707f;
					outbuffer[i * outchannels + 1] = inbuffer[i * 2] * 0.707f;
				}
				else if (inchannels == 2)
				{
					outbuffer[i * outchannels + 0] = inbuffer[i * 2];
					outbuffer[i * outchannels + 1] = inbuffer[i * 2 + 1];
				}
			}
		}

		return FMOD_OK;
	}


	FMOD_OUTPUT_DESCRIPTION_EX* OutputWASAPI::getDescriptionEx()
	{
		memset(&wasapioutput, 0, sizeof(wasapioutput));
		wasapioutput.name = "FMOD WASAPI Output";
		wasapioutput.version = 0x00010100;
		wasapioutput.mType = FMOD_OUTPUTTYPE_WASAPI;
		wasapioutput.mSize = sizeof(OutputWASAPI);
		wasapioutput.polling = false;
		wasapioutput.getnumdrivers = getNumDriversCallback;
		wasapioutput.getdriverinfo = getDriverInfoCallback;
		wasapioutput.getdriverinfow = getDriverInfoWCallback;
		wasapioutput.getdrivercapsex = getDriverCapsExCallback;
		wasapioutput.initex = initExCallback;
		wasapioutput.close = closeCallback;
		wasapioutput.start = startCallback;
		wasapioutput.stop = stopCallback;
		wasapioutput.gethandle = getHandleCallback;
		wasapioutput.update = updateCallback;

#ifdef FMOD_SUPPORT_RECORDING
		wasapioutput.record_getnumdrivers = recordGetNumDriversCallback;
		wasapioutput.record_getdriverinfo = recordGetDriverInfoCallback;
		wasapioutput.record_getdriverinfow = recordGetDriverInfoWCallback;
		wasapioutput.record_getdrivercaps = recordGetDriverCapsCallback;
		wasapioutput.record_start = (FMOD_OUTPUT_RECORDSTARTCALLBACK)recordStartCallback;
		wasapioutput.record_stop = recordStopCallback;
		wasapioutput.record_getposition = recordGetPositionCallback;
		wasapioutput.record_lock = recordLockCallback;
#endif

#ifdef FMOD_SUPPORT_MEMORYTRACKER
		wasapioutput.getmemoryused = getMemoryUsedCallback;
#endif

		return &wasapioutput;
	}

	

	FMOD_RESULT F_CALLBACK OutputWASAPI::getNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numDrivers)
	{
		return ((OutputWASAPI*)output)->getNumDrivers(numDrivers);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::getDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int nameLen, FMOD_GUID* guid)
	{
		return ((OutputWASAPI*)output)->getDriverInfo(id, name, nameLen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::getDriverInfoWCallback(FMOD_OUTPUT_STATE* output, int id, short* name, int nameLen, FMOD_GUID* guid)
	{
		return ((OutputWASAPI*)output)->getDriverInfoW(id, name, nameLen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::getDriverCapsExCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_CAPS* caps, int* controlPanelOutputRate, FMOD_SPEAKERMODE* controlPanelspeakerMode)
	{
		return ((OutputWASAPI*)output)->getDriverCapsEx(id, caps, controlPanelOutputRate, controlPanelspeakerMode);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::initExCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_INITFLAGS flags, int* outputRate, int outputChannels, FMOD_SOUND_FORMAT* outputFormat, FMOD_SPEAKERMODE* speakermode, int dspBufferLength, int dspNumBuffers, int* hwchannels, void* extraDriverData)
	{
		return ((OutputWASAPI*)output)->initEx(id, flags, outputRate, outputChannels, outputFormat, speakermode, dspBufferLength, dspNumBuffers, hwchannels, extraDriverData);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::closeCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputWASAPI*)output)->close();
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::stopCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputWASAPI*)output)->stop();
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::startCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputWASAPI*)output)->start();
	}
	FMOD_RESULT F_CALLBACK OutputWASAPI::getHandleCallback(FMOD_OUTPUT_STATE* output, void** handle)
	{
		return ((OutputWASAPI*)output)->getHandle(handle);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::updateCallback(FMOD_OUTPUT_STATE* output)
	{
		return ((OutputWASAPI*)output)->update();
	}

#ifdef FMOD_SUPPORT_MEMORYTRACKER
	FMOD_RESULT F_CALLBACK OutputWASAPI::getMemoryUsedCallback(FMOD_OUTPUT_STATE* output, MemoryTracker* tracker)
	{
		return ((OutputWASAPI*)output)->getMemoryUsed(tracker);
	}
#endif
#ifdef FMOD_SUPPORT_RECORDING
	FMOD_RESULT F_CALLBACK OutputWASAPI::recordGetNumDriversCallback(FMOD_OUTPUT_STATE* output, int* numdrivers)
	{
		return ((OutputWASAPI*)output)->recordGetNumDrivers(numdrivers);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::recordGetDriverInfoCallback(FMOD_OUTPUT_STATE* output, int id, char* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputWASAPI*)output)->recordGetDriverInfo(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::recordGetDriverInfoWCallback(FMOD_OUTPUT_STATE* output, int id, short* name, int namelen, FMOD_GUID* guid)
	{
		return ((OutputWASAPI*)output)->recordGetDriverInfoW(id, name, namelen, guid);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::recordGetDriverCapsCallback(FMOD_OUTPUT_STATE* output, int id, FMOD_CAPS* caps, int* minfrequency, int* maxfrequency)
	{
		return ((OutputWASAPI*)output)->recordGetDriverCaps(id, caps, minfrequency, maxfrequency);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::recordStartCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, Sound* sound, int loop)
	{
		return ((OutputWASAPI*)output)->recordStart(recordinfo, sound, loop != 0);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::recordStopCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo)
	{
		return ((OutputWASAPI*)output)->recordStop(recordinfo);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::recordGetPositionCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int* pcm)
	{
		return ((OutputWASAPI*)output)->recordGetPosition(recordinfo, pcm);
	}

	FMOD_RESULT F_CALLBACK OutputWASAPI::recordLockCallback(FMOD_OUTPUT_STATE* output, FMOD_RECORDING_INFO* recordinfo, unsigned int offset, unsigned int length, void** ptr1, void** ptr2, unsigned int* len1, unsigned int* len2)
	{
		return ((OutputWASAPI*)output)->recordLock(recordinfo, offset, length, ptr1, ptr2, len1, len2);
	}
#endif

};

#endif /* FMOD_SUPPORT_WASAPI */
