#ifndef _FMOD_CODEC_ASF_H
#define _FMOD_CODEC_ASF_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_ASF

#include "fmod_codeci.h"

#include <wmsdk.h>

namespace FMOD
{
    typedef HRESULT(STDMETHODCALLTYPE* PFN_WMCREATESYNCREADER)(IUnknown* pUnkCert, DWORD dwRights, IWMSyncReader** ppSyncReader);

    class CROStream : public IStream
    {
        File* mFile;
        int m_cRefs;
    public:
        CROStream();
        ~CROStream();
        HRESULT Open(File* ptszURL);

        virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** ppvObject);
        virtual ULONG STDMETHODCALLTYPE AddRef(void);
        virtual ULONG STDMETHODCALLTYPE Release(void);

        // ISequentialStream 
        virtual HRESULT STDMETHODCALLTYPE Read(void* pv, ULONG cb, ULONG* pcbRead);
        virtual HRESULT STDMETHODCALLTYPE Write(void const* pv, ULONG cb, ULONG* pcbWritten);

        // IStream
        virtual HRESULT STDMETHODCALLTYPE SetSize(ULARGE_INTEGER);
        virtual HRESULT STDMETHODCALLTYPE CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*);
        virtual HRESULT STDMETHODCALLTYPE Commit(DWORD);
        virtual HRESULT STDMETHODCALLTYPE Revert(void);
        virtual HRESULT STDMETHODCALLTYPE LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD);
        virtual HRESULT STDMETHODCALLTYPE UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD);
        virtual HRESULT STDMETHODCALLTYPE Clone(IStream**);
        virtual HRESULT STDMETHODCALLTYPE Seek(LARGE_INTEGER liDistanceToMove, DWORD dwOrigin, ULARGE_INTEGER* lpNewFilePointer);
        virtual HRESULT STDMETHODCALLTYPE Stat(STATSTG* pStatstg, DWORD grfStatFlag);
    };

    class CodecASF : public Codec
    {
      private:
                
        bool mCoInitialized;
        IWMSyncReader *mReader;
        CROStream *mStream;
        unsigned short mAudioStreamNum;
        unsigned short mVideoStreamNum;
        unsigned long long mSampleTime;
        bool mSeekable;
        int mNumSyncPoints;
        SyncPointNamed *mSyncPoint;
        unsigned int mExcessBytes;

        static HMODULE gDLLHandle;
        static PFN_WMCREATESYNCREADER gWMCreateSyncReader;

        FMOD_RESULT getStreamNumbers(IWMProfile* pProfile);

        FMOD_RESULT openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
        FMOD_RESULT closeInternal();
        FMOD_RESULT readInternal(void *buffer, unsigned int size, unsigned int *read);
        FMOD_RESULT setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype);
        FMOD_RESULT soundCreateInternal(int subsound, SoundI* sound);
        
      public:
        static FMOD_RESULT F_CALLBACK openCallback(FMOD_CODEC_STATE *codec, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
        static FMOD_RESULT F_CALLBACK closeCallback(FMOD_CODEC_STATE *codec);
        static FMOD_RESULT F_CALLBACK readCallback(FMOD_CODEC_STATE *codec, void *buffer, unsigned int sizebytes, unsigned int *bytesread);
        static FMOD_RESULT F_CALLBACK setPositionCallback(FMOD_CODEC_STATE *codec, int subsound, unsigned int position, FMOD_TIMEUNIT postype);
        static FMOD_RESULT F_CALLBACK soundCreateCallback(FMOD_CODEC_STATE *codec, int subsound, FMOD_SOUND* sound);

        static FMOD_CODEC_DESCRIPTION_EX *getDescriptionEx();
    };
}

#endif  /* FMOD_SUPPORT_ASF */

#endif

