#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_ASF

#include "fmod.h"
#include "fmod_debug.h"
#include "fmod_file.h"
#include "fmod_soundi.h"
#include "fmod_string.h"

#include <stdio.h>
#include "fmod_codec_asf.h"

#include "..\lib\asf\wmdrmsdk.h"

namespace FMOD
{
FMOD_GUID ASF_Header_Object = {0x75B22630, 0x668E, 0x11CF, { 0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C } };

FMOD_CODEC_DESCRIPTION_EX asfcodec;

HMODULE CodecASF::gDLLHandle = NULL;
PFN_WMCREATESYNCREADER CodecASF::gWMCreateSyncReader = NULL;

#ifdef PLUGIN_EXPORTS

#ifdef __cplusplus
extern "C" {
#endif

    /*
        FMODGetCodecDescription is mandantory for every fmod plugin.  This is the symbol the registerplugin function searches for.
        Must be declared with F_API to make it export as stdcall.
    */
    F_DECLSPEC F_DLLEXPORT FMOD_CODEC_DESCRIPTION_EX * F_API FMODGetCodecDescriptionEx()
    {
        return CodecASF::getDescriptionEx();
    }

#ifdef __cplusplus
}
#endif

#endif  /* PLUGIN_EXPORTS */


CROStream::CROStream()
{
    mFile = NULL;
    m_cRefs = 0;
}

CROStream::~CROStream()
{

}

HRESULT CROStream::Open(File* ptszURL)
{
    mFile = ptszURL;

    return S_OK;
}

HRESULT STDMETHODCALLTYPE CROStream::QueryInterface(REFIID iid, void** ppvObject)
{
    if (iid == __uuidof(IUnknown)
        || iid == __uuidof(IStream))
    {
        *ppvObject = static_cast<IStream*>(this);
        AddRef();
        return S_OK;
    }
    else
        return E_NOINTERFACE;
}

ULONG STDMETHODCALLTYPE CROStream::AddRef(void)
{
    return (ULONG)InterlockedIncrement((ULONG*)&m_cRefs);
}

ULONG STDMETHODCALLTYPE CROStream::Release(void)
{
    ULONG res = (ULONG)InterlockedDecrement((ULONG*)&m_cRefs);
    if (res == 0)
    {
        FMOD_Memory_Free(this);
    }
    return 0xBAD;
}

HRESULT STDMETHODCALLTYPE CROStream::Read(void* pv, ULONG cb, ULONG* pcbRead)
{
    if (mFile->read(pv, 1, cb, (unsigned int*)pcbRead) == FMOD_OK)
        return S_OK;

    return S_FALSE;
}

HRESULT STDMETHODCALLTYPE CROStream::Write(void const* pv, ULONG cb, ULONG* pcbWritten)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE CROStream::SetSize(ULARGE_INTEGER a_liSize)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE CROStream::CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE CROStream::Commit(DWORD)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE CROStream::Revert(void)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE CROStream::LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE CROStream::UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE CROStream::Clone(IStream**)
{
    return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE CROStream::Seek(LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER* plibNewPosition)
{
    switch (dwOrigin)
    {
    case STREAM_SEEK_SET:
        mFile->seek(dlibMove.LowPart, SEEK_SET);
        break;
    case STREAM_SEEK_CUR:
        mFile->seek(dlibMove.LowPart, SEEK_CUR);
        break;
    case STREAM_SEEK_END:
        mFile->seek(dlibMove.LowPart, SEEK_END);
        break;
    default:
        return E_INVALIDARG;
    }

    if (plibNewPosition != NULL)
    {
        unsigned int pos;
        mFile->tell(&pos);

        plibNewPosition->HighPart = 0;
        plibNewPosition->LowPart = pos;
    }

    return S_OK;
}

HRESULT STDMETHODCALLTYPE CROStream::Stat(STATSTG* pStatstg, DWORD grfStatFlag)
{
    if (pStatstg == NULL || grfStatFlag != STATFLAG_NONAME)
        return E_INVALIDARG;

    unsigned int size;
    if (mFile->getSize(&size) != FMOD_OK)
        return S_FALSE;

    memset(pStatstg, 0, sizeof(STATSTG));

    pStatstg->type = STGTY_STREAM;
    pStatstg->cbSize.LowPart = size;

    return S_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_CODEC_DESCRIPTION_EX *CodecASF::getDescriptionEx()
{
    FMOD_memset(&asfcodec, 0, sizeof(FMOD_CODEC_DESCRIPTION_EX));

    asfcodec.name        = "FMOD User Reader Codec";
    asfcodec.version     = 0x00010100;
    asfcodec.timeunits   = FMOD_TIMEUNIT_PCM;
    asfcodec.open        = &CodecASF::openCallback;
    asfcodec.close       = &CodecASF::closeCallback;
    asfcodec.read        = &CodecASF::readCallback;
    asfcodec.setposition = &CodecASF::setPositionCallback;
    asfcodec.soundcreate = &CodecASF::soundCreateCallback;

    asfcodec.mType       = FMOD_SOUND_TYPE_ASF;
    asfcodec.mSize       = sizeof(CodecASF);

    return &asfcodec;
}


FMOD_RESULT CodecASF::getStreamNumbers(IWMProfile* pProfile)
{
    DWORD dwStreams;
    WORD wStreamNumber;
    IWMStreamConfig* pStream;
    HRESULT hr;
    GUID guidOther;

    if (pProfile == NULL)
        return FMOD_ERR_INVALID_PARAM;

    hr = pProfile->GetStreamCount(&dwStreams);

    if FAILED(hr)
        return FMOD_ERR_FILE_BAD;

    mAudioStreamNum = 0;
    mVideoStreamNum = 0;

    for (DWORD j = 0; j < dwStreams; j++)
    {
        hr = pProfile->GetStream(j, &pStream);

        if FAILED(hr)
            return FMOD_ERR_FILE_BAD;

        hr = pStream->GetStreamNumber(&wStreamNumber);

        if FAILED(hr)
            return FMOD_ERR_FILE_BAD;

        hr = pStream->GetStreamType(&guidOther);

        if FAILED(hr)
            return FMOD_ERR_FILE_BAD;

        if (WMMEDIATYPE_Audio == guidOther)
        {
            mAudioStreamNum = wStreamNumber;
        }
        else if (WMMEDIATYPE_Video == guidOther)
        {
            mVideoStreamNum = wStreamNumber;
        }

        if (pStream != NULL)
            pStream->Release();

    }

    return FMOD_OK;
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecASF::openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    FMOD_RESULT     result = FMOD_OK;
    WMT_STREAM_SELECTION state = WMT_ON;

    init(FMOD_SOUND_TYPE_ASF);

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "CodecASF::openInternal", "attempting to open as ASF..\n"));

	result = mFile->seek(0, SEEK_SET);
    if (result != FMOD_OK)
    {
        return result;
    }

    char Buf1[32];
    result = mFile->read(Buf1, 1, sizeof(FMOD_GUID));
    if (result != FMOD_OK)
    {
        return result;
    }

    if (memcmp(Buf1, &ASF_Header_Object, sizeof(FMOD_GUID)) != 0)
        return FMOD_ERR_FORMAT;

    mSeekable = true;
    mSyncPoint = 0;
    mNumSyncPoints = 0;

    if (gWMCreateSyncReader == NULL)
    {
        if (gDLLHandle == NULL)
        {
            gDLLHandle = LoadLibraryA("wmvcore.dll");
            if (gDLLHandle == NULL)
                return FMOD_ERR_PLUGIN_RESOURCE;
        }

        gWMCreateSyncReader = (PFN_WMCREATESYNCREADER)GetProcAddress(gDLLHandle, "WMCreateSyncReader");
        if (gWMCreateSyncReader == NULL)
            return FMOD_ERR_PLUGIN_RESOURCE;
    }

    mWaveFormatMemory = FMOD_Object_Calloc(FMOD_CODEC_WAVEFORMAT);

    if (mWaveFormatMemory == NULL)
        return FMOD_ERR_MEMORY;

    waveformat = mWaveFormatMemory;

	/*
        Get size of file in bytes
    */
	result = mFile->getSize(&waveformat[0].lengthbytes);
    if (result != FMOD_OK)
    {
        return result;
    }

    result = mFile->seek(0, SEEK_SET);
    if (result != FMOD_OK)
    {
        return result;
    }

    HRESULT hr = CoInitialize(NULL);

    if (hr <= S_FALSE)
        mCoInitialized = true;

    hr = gWMCreateSyncReader(NULL, 0, &mReader);

    if SUCCEEDED(hr)
    {
        mStream = FMOD_Object_Calloc(CROStream);

        if (mStream == NULL)
            return FMOD_ERR_MEMORY;

        if FAILED(mStream->Open(mFile))
            return FMOD_ERR_FORMAT;

        if FAILED(mReader->OpenStream(mStream))
            return FMOD_ERR_FORMAT;

        IWMProfile* pProfile;

        if (mReader->QueryInterface(IID_PPV_ARGS(&pProfile)))
            return FMOD_ERR_COM;

        CHECK_RESULT(getStreamNumbers(pProfile));

        pProfile->Release();

        hr = mReader->SetRange(0, 0);
        if FAILED(hr)
            return FMOD_ERR_FORMAT;

        WMT_STREAM_SELECTION wmtSS;

        hr = mReader->SetStreamsSelected(1, &mAudioStreamNum, &wmtSS);

        if FAILED(hr)
            return FMOD_ERR_FORMAT;

        hr = mReader->SetReadStreamSamples(mAudioStreamNum, FALSE);
        
        if FAILED(hr)
            return FMOD_ERR_FORMAT;

        DWORD numoutputs;
        hr = mReader->GetOutputCount(&numoutputs);

        mPCMBufferLengthBytes = 0;

        for (DWORD j = 0; j < numoutputs; j++)
        {
            IWMOutputMediaProps* pProps;
            WM_MEDIA_TYPE* wmMT;
            DWORD size;

            hr = mReader->GetOutputFormat(j, 0, &pProps);

            if FAILED(hr)
            {
                return FMOD_ERR_FORMAT;
            }

            hr = pProps->GetMediaType(NULL, &size);
            if FAILED(hr)
            {
                pProps->Release();
                return FMOD_ERR_FORMAT;
            }

            wmMT = (WM_MEDIA_TYPE*)FMOD_Memory_Calloc(size);

            if (wmMT == NULL)
            {
                pProps->Release();
                return FMOD_ERR_MEMORY;
            }

            hr = pProps->GetMediaType(wmMT, &size);

            if FAILED(hr)
            {
                pProps->Release();
                return FMOD_ERR_MEMORY;
            }

            if (wmMT->lSampleSize > mPCMBufferLengthBytes)
                mPCMBufferLengthBytes = wmMT->lSampleSize;

            if (!memcmp(&wmMT->formattype, &WMFORMAT_WaveFormatEx, sizeof(GUID)))
            {
                WAVEFORMATEX* pwfx = (WAVEFORMATEX*)wmMT->pbFormat;
                int bits = pwfx->wBitsPerSample;

                if (SoundI::getFormatFromBits(bits, &mWaveFormatMemory->format) != FMOD_OK)
                {
                    pProps->Release();
                    FMOD_Memory_Free(wmMT);
                    return FMOD_ERR_FORMAT;
                }

                mWaveFormatMemory->channels = pwfx->nChannels;
                mWaveFormatMemory->blockalign = pwfx->nBlockAlign;
                mWaveFormatMemory->frequency = pwfx->nSamplesPerSec;
            }

            pProps->Release();
            FMOD_Memory_Free(wmMT);
        }

        IWMHeaderInfo* headerinfo;

        hr = mReader->QueryInterface(IID_PPV_ARGS(&headerinfo));

        if FAILED(hr)
            return FMOD_ERR_FORMAT;

        WMT_ATTR_DATATYPE wmtType;
        WORD length, streamnum = 0;
        byte* pAttrib;

        hr = headerinfo->GetAttributeByName(&streamnum, L"Duration", &wmtType, 0, &length);

        if (FAILED(hr) && hr != ASF_E_NOTFOUND)
            return FMOD_ERR_FORMAT;

        if (hr == ASF_E_NOTFOUND)
            return FMOD_ERR_FORMAT;

        pAttrib = (byte*)FMOD_Memory_Calloc(length);

        if (pAttrib == NULL)
            return FMOD_ERR_MEMORY;

        hr = headerinfo->GetAttributeByName(&streamnum, L"Duration", &wmtType, pAttrib, &length);

        if FAILED(hr)
        {
            FMOD_Memory_Free(pAttrib);
            return FMOD_ERR_FORMAT;
        }

        mWaveFormatMemory->lengthpcm = mWaveFormatMemory->frequency * (*(QWORD*)pAttrib / 10000) / 1000;
        FMOD_Memory_Free(pAttrib);

        hr = headerinfo->GetAttributeByName(&streamnum, L"Seekable", &wmtType, 0, &length);

        if (FAILED(hr) && hr != ASF_E_NOTFOUND)
            return FMOD_ERR_FORMAT;

        if (hr == ASF_E_NOTFOUND)
            return FMOD_ERR_FORMAT;

        pAttrib = (byte*)FMOD_Memory_Calloc(length);

        if (pAttrib == NULL)
            return FMOD_ERR_MEMORY;

        hr = headerinfo->GetAttributeByName(&streamnum, L"Seekable", &wmtType, pAttrib, &length);

        if FAILED(hr)
        {
            FMOD_Memory_Free(pAttrib);
            return FMOD_ERR_FORMAT;
        }

        mSeekable = *(int*)pAttrib != 0;

        WORD markercount;

        hr = headerinfo->GetMarkerCount(&markercount);

        if FAILED(hr)
            return FMOD_ERR_FORMAT;

        if (markercount != 0)
        {
            mNumSyncPoints = markercount;

            mSyncPoint = (SyncPointNamed*)FMOD_Memory_Calloc(markercount * sizeof(SyncPointNamed));

            if (mSyncPoint == NULL)
                return FMOD_ERR_MEMORY;

            for (int k = 0; k < mNumSyncPoints; k++)
            {
                SyncPointNamed* pSyncPoint = &mSyncPoint[k];
                wchar_t name[256];
                WORD len = sizeof(name);
                QWORD offset;

                pSyncPoint->mName = pSyncPoint->mNameMemory;
                headerinfo->GetMarker(k, name, &len, &offset);
                wcstombs(pSyncPoint->mName, name, len);
                pSyncPoint->mOffset = mWaveFormatMemory->frequency * (offset / 10000000);
            }
        }

        headerinfo->Release();

        if (mPCMBufferLengthBytes == 0)
            mPCMBufferLengthBytes = 0x10000;

        if (mPCMBufferLengthBytes != 0)
        {
            mPCMBuffer = (unsigned char*)FMOD_Memory_Calloc(mPCMBufferLengthBytes);

            if (mPCMBuffer == NULL)
                return FMOD_ERR_MEMORY;
        }
        
        mSampleTime = 0;
        mSrcDataOffset = 0;
        numsubsounds = 0;

        return FMOD_OK;
    }
    else if (hr == E_OUTOFMEMORY)
    {
        result = FMOD_ERR_MEMORY;
    }
    else
    {
        result = FMOD_ERR_FORMAT;
    }

    return result;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecASF::closeInternal()
{       
    /*
        TODO : Close codec / cleanup
    */

    if (mReader != NULL)
    {
        mReader->Close();
        mReader->Release();
        mReader = NULL;
    }

    if (mStream != NULL)
    {
        mStream->Release();
        mStream = NULL;
    }

    if (mPCMBuffer != NULL)
    {
        FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "CodecWAV::release", "Free PCM Buffer\n"));

        FMOD_Memory_Free(mPCMBuffer);
    }

    mPCMBufferLengthBytes = 0;

    if (mWaveFormatMemory != NULL)
    {
        FMOD_Memory_Free(mWaveFormatMemory);
        mWaveFormatMemory = NULL;
    }

    if (mCoInitialized)
    {
        CoUninitialize();
        mCoInitialized = false;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecASF::readInternal(void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    HRESULT hr;
    QWORD cnsDuration = 0;
    DWORD dwFlags = 0;
    DWORD dwOutputNum = 0;
    WORD wStreamNum = 0;
    byte* pdwBuffer = NULL;
    DWORD dwLength = 0;
    INSSBuffer* pSample = NULL;

    *bytesread = 0;

    do
    {
        hr = mReader->GetNextSample(mAudioStreamNum, &pSample, &mSampleTime, &cnsDuration, &dwFlags, &dwOutputNum, &wStreamNum);

        if FAILED(hr)
        {
            if (hr == NS_E_NO_MORE_SAMPLES)
                return FMOD_ERR_FILE_EOF;
            else
                return FMOD_ERR_FILE_BAD;
        }

        pSample->GetBufferAndLength(&pdwBuffer, &dwLength);

        if (mExcessBytes < dwLength)
        {
            memcpy(buffer, &pdwBuffer[mExcessBytes], dwLength - mExcessBytes);
            *bytesread = dwLength - mExcessBytes;
            mExcessBytes = 0;
        }
        else
        {
            mExcessBytes -= dwLength;
        }

        pSample->Release();

    } while (*bytesread == 0);

    return FMOD_OK;	
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_RESULT CodecASF::setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    if (!mSeekable)
        return FMOD_ERR_FILE_COULDNOTSEEK;

    mExcessBytes = 0;

    int duration = int((float)waveformat->lengthpcm / (float)waveformat->frequency * 1000.0f) - 2000;

    if (position > duration)
    {
        mExcessBytes = position - duration;
        mExcessBytes = unsigned int((float)mExcessBytes / 1000.0f * (float)waveformat->frequency);

        SoundI::getBytesFromSamples(mExcessBytes, &mExcessBytes, waveformat->channels, waveformat->format);
        
        position = duration;
    }

    int retries = 0;
    HRESULT hr;
    do
    {
        hr = mReader->SetRange(position * 10000, 0);
        if FAILED(hr)
        {
            FLOG((FMOD_DEBUG_LEVEL_ALL, __FILE__, __LINE__, "CodecASF::setPositionInternal",
                "ERROR %08x subsound %d position %d postype %d.\n",
                hr, subsound, position, postype));
            position += 100;
        }
        else
            break;
    } while (retries < 100);

    if FAILED(hr)
        return FMOD_ERR_OUTPUT_DRIVERCALL;

    return FMOD_OK;
}


/*
[
    [DESCRIPTION]

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64

    [SEE_ALSO]
]
*/
FMOD_RESULT CodecASF::soundCreateInternal(int subsound, SoundI* sound)
{
    if (mSyncPoint != NULL)
    {
        for (int j = 0; j < mNumSyncPoints; j++)
        {
            sound->addSyncPointInternal(mSyncPoint[j].mOffset, FMOD_TIMEUNIT_PCM, mSyncPoint[j].mName, NULL);
        }
        FMOD_Memory_Free(mSyncPoint);
        mSyncPoint = NULL;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecASF::openCallback(FMOD_CODEC_STATE *codec, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    CodecASF*cuser = (CodecASF*)codec;

    return cuser->openInternal(usermode, userexinfo);
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecASF::closeCallback(FMOD_CODEC_STATE *codec)
{
    CodecASF*cuser = (CodecASF*)codec;

    return cuser->closeInternal();
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecASF::readCallback(FMOD_CODEC_STATE *codec, void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    CodecASF*cuser = (CodecASF*)codec;

    return cuser->readInternal(buffer, sizebytes, bytesread);
}

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64

	[SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecASF::setPositionCallback(FMOD_CODEC_STATE *codec, int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    CodecASF*cuser = (CodecASF*)codec;

    return cuser->setPositionInternal(subsound, position, postype);
}


/*
[
    [DESCRIPTION]

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64

    [SEE_ALSO]
]
*/
FMOD_RESULT F_CALLBACK CodecASF::soundCreateCallback(FMOD_CODEC_STATE* codec, int subsound, FMOD_SOUND* sound)
{
    CodecASF* cuser = (CodecASF*)codec;

    return cuser->soundCreateInternal(subsound, (SoundI*)sound);
}

}

#endif

