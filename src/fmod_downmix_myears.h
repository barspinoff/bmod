#ifndef _FMOD_DOWNMIX_MYEARS_H
#define _FMOD_DOWNMIX_MYEARS_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_MYEARS

#include "fmod_myears.h"
#include "fmod_downmix.h"
#include "fmod_types.h"

#include <stdio.h>

#define MYEARS_MAX_INPUT_CHANNELS   8

namespace FMOD
{
    class BinauralFilter;
    class LFEFilter;

    class DownmixMyEars : public DownMix
    {
        friend class MyEarsChunkReader;
        friend class ProfileChunkReader;

    public:
        
        typedef struct MyEarsExtraData
        {
            // data for Downmix::init()
        };

        typedef struct VerificationData
        {
            int fileversion;
            FMOD_SINT64 profileID;
            FMOD_SINT64 profileexpiry;
        };

        // Downmix
        FMOD_RESULT init(unsigned int dspbuffersize, unsigned int rate, FMOD_SPEAKERMODE outputspeakermode, void *extradata = 0);
        FMOD_RESULT shutdown();
        FMOD_RESULT encode(float *inbuffer, float *outbuffer, unsigned int numsamples);

        static int  getSampleRate();

        static MYEARS_ERROR_CODE checkProfileAvailability(char* path = 0, unsigned int len = 0, VerificationData* verify = 0);
        static MYEARS_ERROR_CODE getError() { return mLastError; }
        static void setError(MYEARS_ERROR_CODE error) { mLastError = error; }

    private:
        static const int    MYEARS_EXTERNALISE_DELAY;
        static const float  MYEARS_EXTERNALISE_GAIN;
        static const float  MYEARS_LFE_CUTOFF;
        static const float  MYEARS_LFE_GAIN;

        bool mUseReflectionFilters;
        unsigned int mFileVersion;
        FMOD_SINT64 mProfileID;
        FMOD_SINT64 mProfileExpiry;

        VerificationData mRegistryVerifyData;

        BinauralFilter *mFilter[MYEARS_MAX_INPUT_CHANNELS];
        BinauralFilter *mReflectionFilter[MYEARS_MAX_INPUT_CHANNELS];
        LFEFilter *mLFEFilter;

        MYEARS_ERROR_CODE loadProfile(const char* filename);
        MYEARS_ERROR_CODE validateProfile();

        static MYEARS_ERROR_CODE mLastError;
    };

    struct RiffChunkHeader
    {
	    unsigned int size;
	    unsigned int tag;
	    unsigned int chunkendpos;

        unsigned int getDataSize() const { return size; }
        bool hasData() const { return getDataSize() > 0; }
    };

    class RSAFileDecryptor;

    class RiffChunkReader
    {
    public:
	    virtual unsigned int getSupportedTag() const = 0;
        MYEARS_ERROR_CODE readChunk(const RiffChunkHeader& header, RSAFileDecryptor* filedecryptor);

        static MYEARS_ERROR_CODE readChunkHeader(RiffChunkHeader* header, RSAFileDecryptor* filedecryptor);
        static MYEARS_ERROR_CODE skipChunk(const RiffChunkHeader& header, RSAFileDecryptor* filedecryptor);
        static bool isPastChunk(const RiffChunkHeader& header, RSAFileDecryptor* filedecryptor);

    protected:
        virtual MYEARS_ERROR_CODE readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* filedecryptor, bool* readsuccess) = 0;
    };
}

#endif //FMOD_SUPPORT_MYEARS

#endif // _FMOD_DOWNMIX_MYEARS_H
