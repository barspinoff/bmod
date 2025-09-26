#include "fmod_settings.h"

#ifndef FMOD_SUPPORT_MYEARS

#include "fmod_myears.h"

#ifdef __cplusplus
extern "C" {
#endif

    /*
        Must be declared with F_API to make it export as stdcall.
    */
    F_DECLSPEC F_DLLEXPORT MYEARS_ERROR_CODE F_API FMOD_MyEars_GetError()
    {
        return MYEARS_ERR_NOTSUPPORTED;
    }

#ifdef __cplusplus
}
#endif

#else

#include "fmod_downmix_myears.h"
#include "fmod_memory.h"
#include "fmod_rsafile.h"
#include "fmod_string.h"
#include <memory.h>
#include <time.h>

//#define MYEARS_SUPPORT_EXTERNALISE_FILTERS
//#define MYEARS_LOW_SAMPLERATE
//#define MYEARS_5POINT1

#define MYEARS_STRING_LENGTH            256
#define MYEARS_FILTER_ORDER             14
#define MYEARS_LFE_ORDER                2
#define MYEARS_VIRTUALSPEAKERS          14

#define MYEARS_FILE_VERSION             0x00000001
#define MYEARS_FILE_PROFILE_VERSION     0x00000001
#define MYEARS_FILE_FILTER_VERSION      0x00000001

#define MYEARS_CHUNKTAG_RIFF            FMOD_SWAPENDIAN_DWORD('RIFF')
#define MYEARS_CHUNKTAG_LIST            FMOD_SWAPENDIAN_DWORD('LIST')
#define MYEARS_CHUNKTAG_MAIN            FMOD_SWAPENDIAN_DWORD('MYRS')
#define MYEARS_CHUNKTAG_FORMAT          FMOD_SWAPENDIAN_DWORD('FRMT')
#define MYEARS_CHUNKTAG_PROFILE         FMOD_SWAPENDIAN_DWORD('PRFL')
#define MYEARS_CHUNKTAG_FILTER_LIST     FMOD_SWAPENDIAN_DWORD('SPKL')
#define MYEARS_CHUNKTAG_FILTER_HEADER   FMOD_SWAPENDIAN_DWORD('SPKH')
#define MYEARS_CHUNKTAG_FILTER          FMOD_SWAPENDIAN_DWORD('SPKR')

#if defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWS64)
    #define MYEARS_SETTINGS_REGISTRY   
#elif defined(PLATFORM_MAC)
    #error "Not Supported Yet"
#elif defined(PLATFORM_IPHONE)
    #include <CoreFoundation/CoreFoundation.h>

    #define MYEARS_SETTINGS_FILE
    #define MYEARS_LOW_SAMPLERATE
#endif

#ifdef MYEARS_SETTINGS_REGISTRY
    #include <windows.h>

    #define REG_KEY_MYEARS_ROOT         "SOFTWARE\\PersonalAudio\\MyEars"
    #define REG_VALUE_ENABLED           "enabled"
    #define REG_VALUE_CURRENT_PROFILE   "activeCalibrationId"
    #define REG_VALUE_PROFILE_NAME      "name"
    #define REG_VALUE_PROFILE_EXPIRY    "expiry"

    #define REG_QUERY_VALUE(_hkey, _name, _type, _value, _size) \
    { \
        if (RegQueryValueEx(_hkey, _name, 0, _type, _value, _size) != ERROR_SUCCESS) \
        { \
            RegCloseKey(_hkey); \
            return MYEARS_ERR_SETTINGS_INVALID; \
        } \
    }
#endif

#ifdef MYEARS_SETTINGS_FILE
    #define CHECK_ISTAG(_lineBuffer, _tag) (FMOD_strncmp(FMOD_eatwhite(_lineBuffer), _tag, sizeof(_tag) - 1) == 0)
#endif

#ifdef MYEARS_LOW_SAMPLERATE
    #define MYEARS_SAMPLE_RATE      24000
#else
    #define MYEARS_SAMPLE_RATE      48000
#endif

#define MYEARS_CHECK_RESULT(_x) { MYEARS_ERROR_CODE _result = (_x); if (_result != MYEARS_OK) { return _result; } }
#define MYEARS_CHECK_FILE_RESULT(_x) { if (_x != 0) { return MYEARS_ERR_FILE_FORMAT; } }

namespace FMOD
{

#ifdef __cplusplus
extern "C" {
#endif

    /*
        Must be declared with F_API to make it export as stdcall.
    */
    MYEARS_ERROR_CODE F_API FMOD_MyEars_GetError()
    {
        return FMOD::DownmixMyEars::getError();
    }

#ifdef __cplusplus
}
#endif

FMOD_RESULT MAP_FROM_MYEARS_ERROR(MYEARS_ERROR_CODE code)
{
    switch(code)
    {
    case MYEARS_OK:                 return FMOD_OK;
    case MYEARS_ERR_MEMORY:         return FMOD_ERR_MEMORY;
    case MYEARS_ERR_FILE_NOTFOUND:  return FMOD_ERR_FILE_NOTFOUND;
    case MYEARS_ERR_FILE_FORMAT:    return FMOD_ERR_FORMAT;
    case MYEARS_ERR_UNINITIALIZED:  return FMOD_ERR_UNINITIALIZED;
    default:                        return FMOD_ERR_INTERNAL;
    }
}

MYEARS_ERROR_CODE MAP_TO_MYEARS_ERROR(FMOD_RESULT code)
{
    switch(code)
    {
    case FMOD_OK:                   return MYEARS_OK;
    case FMOD_ERR_MEMORY:           return MYEARS_ERR_MEMORY;
    case FMOD_ERR_FILE_NOTFOUND:    return MYEARS_ERR_FILE_NOTFOUND;
    case FMOD_ERR_FORMAT:           return MYEARS_ERR_FILE_FORMAT;
    case FMOD_ERR_FILE_EOF:         return MYEARS_ERR_FILE_FORMAT;
    case FMOD_ERR_UNINITIALIZED:    return MYEARS_ERR_UNINITIALIZED;
    default:                        return MYEARS_ERR_FMOD_INTERNAL;
    }
}


MYEARS_ERROR_CODE readRiffData(void *data, int bytes, int count, RSAFileDecryptor* filedecryptor)
{
    if (filedecryptor->read(data, bytes, count) != count)
    {
        return MYEARS_ERR_FILE_FORMAT;
    }

#ifdef PLATFORM_ENDIAN_BIG
    switch(bytes)
    {
    case 1:
        break;

    case 2:
        {
            unsigned short* swap = (unsigned short*)data;
            while(count--)
            {
                *swap = FMOD_SWAPENDIAN_WORD(*swap);
                ++swap;
            }
        }
        break;

    case 4:
        {
            unsigned int* swap = (unsigned int*)data;
            while(count--)
            {
                *swap = FMOD_SWAPENDIAN_DWORD(*swap);
                ++swap;
            }
        }
        break;

    case 8:
        {
            FMOD_UINT64* swap = (FMOD_UINT64*)data;
            while(count--)
            {
                *swap = FMOD_SWAPENDIAN_QWORD(*swap);
                ++swap;
            }
        }
        break;

    default:
        {
            while(count--)
            {
                int halfbytes = bytes / 2;
                char* left = (char*)data;
                char* right = left + bytes - 1;
                for(int i = 0; i < halfbytes; ++i)
                {
                    char temp = *left;
                    *left = *right;
                    *right = temp;
                    left++;
                    right--;
                }

                data = (char*)data + bytes;
            }
        }
    }
#endif

    return MYEARS_OK;
}


MYEARS_ERROR_CODE RiffChunkReader::readChunkHeader(RiffChunkHeader* header, RSAFileDecryptor* filedecryptor)
{
	MYEARS_CHECK_RESULT(readRiffData(&header->tag, 4, 1, filedecryptor));
	MYEARS_CHECK_RESULT(readRiffData(&header->size, 4, 1, filedecryptor));

    header->chunkendpos = filedecryptor->tell() + header->getDataSize();

	return MYEARS_OK;
}


MYEARS_ERROR_CODE RiffChunkReader::skipChunk(const RiffChunkHeader& header, RSAFileDecryptor* filedecryptor)
{
    MYEARS_CHECK_FILE_RESULT(filedecryptor->seek(header.chunkendpos));

    return MYEARS_OK;
}


bool RiffChunkReader::isPastChunk(const RiffChunkHeader& header, RSAFileDecryptor* filedecryptor)
{
    return (filedecryptor->tell() >= header.chunkendpos);
}


MYEARS_ERROR_CODE RiffChunkReader::readChunk(const RiffChunkHeader& header, RSAFileDecryptor* filedecryptor)
{
    bool readsuccess = false;

    MYEARS_CHECK_RESULT(readChunkInternal(header, filedecryptor, &readsuccess));

    if (readsuccess)
    {
        if (filedecryptor->tell() != header.chunkendpos)
        {
            return MYEARS_ERR_FILE_FORMAT;
        }
    }
    else
    {
        MYEARS_CHECK_FILE_RESULT(filedecryptor->seek(header.chunkendpos));
    }

    return MYEARS_OK;
}


const int    DownmixMyEars::MYEARS_EXTERNALISE_DELAY    = 1056;         // 22ms @ 48kHz
const float  DownmixMyEars::MYEARS_EXTERNALISE_GAIN     = 0.031622f;    // -30dB
const float  DownmixMyEars::MYEARS_LFE_CUTOFF           = 400.0f;       // cutoff is very low: 400Hz -> -3dB @ ~100Hz
const float  DownmixMyEars::MYEARS_LFE_GAIN             = 1.0f;

MYEARS_ERROR_CODE DownmixMyEars::mLastError = MYEARS_ERR_UNINITIALIZED;


int DownmixMyEars::getSampleRate()
{
    return MYEARS_SAMPLE_RATE;
}

FMOD_SINT64 ato64i(const char* str)
{
    FMOD_SINT64 val = 0;
    bool negative = false;
    bool first = true;
    
    while(*str)
    {
        if (*str == '-' && first)
        {
            negative = true;
        }
        else if (*str >= '0' && *str <= '9')
        {
            val *= 10;
            val += (FMOD_SINT64)(*str - '0');
        }
        else
        {
            return 0;
        }
        first = false;
        ++str;
    }

    return negative ? -val : val;
}

MYEARS_ERROR_CODE DownmixMyEars::checkProfileAvailability(char* path, unsigned int len, VerificationData* verify)
{
#if defined(MYEARS_SETTINGS_FILE)
    FILE       *settingsFile        = NULL;
    FILE       *profileFile         = NULL;
    char        lineBuffer[1024]    = {0};
    int         generalEnabled      = -1;
    FMOD_SINT64 generalActiveID     = -1;
    FMOD_SINT64 profileID           = -1;
    FMOD_SINT64 profileExpiry       = -1;
    int         profileVersion      = -1;
    char        basePath[MYEARS_STRING_LENGTH]          = {0};
    char        profilePath[MYEARS_STRING_LENGTH]       = {0};
    char        settingsFilePath[MYEARS_STRING_LENGTH]  = {0};
    char        profileFilePath[MYEARS_STRING_LENGTH]   = {0};

#if defined(PLATFORM_IPHONE)
    CFBundleRef bundle      = CFBundleGetMainBundle();
    CFURLRef    bundleURL   = CFBundleCopyBundleURL(bundle);
	CFStringRef bundleStr   = (CFStringRef)CFURLCopyFileSystemPath(bundleURL, kCFURLPOSIXPathStyle);
    
	CFRelease(bundleURL);
	CFStringGetCString(bundleStr, basePath, MYEARS_STRING_LENGTH, kCFStringEncodingASCII);
	CFRelease(bundleStr);
    
    FMOD_strcat(basePath, "/../Documents");
#elif defined(PLATFORM_WINDOWS)
    FMOD_strncpy(basePath, "D:\\Downloads", MYEARS_STRING_LENGTH);
#else
    #error Please define a base file search path
#endif

    FMOD_snprintf(settingsFilePath, MYEARS_STRING_LENGTH, "%s/myears.config", basePath);
    settingsFile = fopen(settingsFilePath, "r");
    if (settingsFile == NULL)
    {
        return MYEARS_ERR_SETTINGS_INVALID;
    }

    /*
        Read general settings
    */
    while ((fgets(lineBuffer, sizeof(lineBuffer), settingsFile)) && (generalEnabled == -1))
    {
        if (CHECK_ISTAG(lineBuffer, "<general>"))
        {            
            while (fgets(lineBuffer, sizeof(lineBuffer), settingsFile) && !CHECK_ISTAG(lineBuffer, "</general>"))
            {
                if (CHECK_ISTAG(lineBuffer, "<enabled>"))
                {
                    sscanf(lineBuffer, " <enabled>%d", &generalEnabled);
                }
                else if (CHECK_ISTAG(lineBuffer, "<activeId>"))
                {
                    sscanf(lineBuffer, " <activeId>%lld", &generalActiveID);
                }
            }
        }
    }

    if (generalEnabled == -1 || generalActiveID == -1)
    {
        fclose(settingsFile);
        return MYEARS_ERR_SETTINGS_INVALID;        
    }

    if (generalEnabled != 1)
    {
        fclose(settingsFile);
        return MYEARS_ERR_DISABLED;
    }

    fseek(settingsFile, 0, SEEK_SET);

    /*
        Read profile settings
    */
    while ((fgets(lineBuffer, sizeof(lineBuffer), settingsFile)) && (generalActiveID != profileID))
    {
        if (CHECK_ISTAG(lineBuffer, "<profile>"))
        {
            profileID       = -1;
            profileExpiry   = -1;
            profileVersion  = -1;
            FMOD_memset(profilePath, 0, MYEARS_STRING_LENGTH);

            while (fgets(lineBuffer, sizeof(lineBuffer), settingsFile) && !CHECK_ISTAG(lineBuffer, "</profile>"))
            {
                if (CHECK_ISTAG(lineBuffer, "<id>"))
                {
                    sscanf(lineBuffer, " <id>%lld", &profileID);
                }
                else if (CHECK_ISTAG(lineBuffer, "<expiry>"))
                {
                    sscanf(lineBuffer, " <expiry>%lld", &profileExpiry);
                }
                else if (CHECK_ISTAG(lineBuffer, "<file>") && profileVersion != MYEARS_FILE_VERSION)
                {
                    profileVersion = -1;
                    FMOD_memset(profilePath, 0, MYEARS_STRING_LENGTH);

                    while (fgets(lineBuffer, sizeof(lineBuffer), settingsFile) && !CHECK_ISTAG(lineBuffer, "</file>"))
                    {
                        if (CHECK_ISTAG(lineBuffer, "<version>"))
                        {
                            sscanf(lineBuffer, " <version>%d", &profileVersion);
                        }
                        else if (CHECK_ISTAG(lineBuffer, "<path>"))
                        {
                            sscanf(lineBuffer, " <path>%255[^<]", profilePath);
                        }
                    }
                }
            }
        }
    }

    fclose(settingsFile);

    if (profileID == -1 || profileExpiry == -1 || profileVersion == -1 || FMOD_strlen(profilePath) == 0)
    {
        return MYEARS_ERR_SETTINGS_INVALID;        
    }

    FMOD_snprintf(profileFilePath, MYEARS_STRING_LENGTH, "%s/%s", basePath, profilePath);

    if (profileID != generalActiveID || profileVersion != MYEARS_FILE_VERSION || (profileFile = fopen(profileFilePath, "rb")) == NULL)
    {
        return MYEARS_ERR_FILE_NOTFOUND; 
    }

    fclose(profileFile);

    time_t currentTime = time(NULL);
    if (time(NULL) > profileExpiry / 1000)
    {
        return MYEARS_ERR_EXPIRED;
    }

    if (path && len > (unsigned int)FMOD_strlen(profileFilePath))
    {
        FMOD_strcpy(path, profileFilePath);
    }

    if (verify)
    {
        verify->profileID       = profileID;
        verify->profileexpiry   = profileExpiry;
        verify->fileversion     = profileVersion;
    }

    return MYEARS_OK;
#elif defined(MYEARS_SETTINGS_REGISTRY)
    HKEY hkey;

    int intvalue;
    char strvalue[MYEARS_STRING_LENGTH];
    DWORD datasize;
    DWORD valuetype;

    // Step 1. check whether the current profile is enabled in the registry
    if (RegOpenKeyEx(HKEY_CURRENT_USER, REG_KEY_MYEARS_ROOT, 0, KEY_QUERY_VALUE, &hkey) != ERROR_SUCCESS)
    {
        return MYEARS_ERR_SETTINGS_INVALID;
    }
    datasize = sizeof(intvalue);
    REG_QUERY_VALUE(hkey, REG_VALUE_ENABLED, &valuetype, (LPBYTE)&intvalue, &datasize);
    if (valuetype != REG_DWORD)
    {
        RegCloseKey(hkey);
        return MYEARS_ERR_SETTINGS_INVALID;
    }
    if (!intvalue)
    {
        RegCloseKey(hkey);
        return MYEARS_ERR_DISABLED;
    }
    REG_QUERY_VALUE(hkey, REG_VALUE_CURRENT_PROFILE, &valuetype, 0, &datasize);
    if (valuetype != REG_SZ || datasize > MYEARS_STRING_LENGTH)
    {
        RegCloseKey(hkey);
        return MYEARS_ERR_SETTINGS_INVALID;
    }
    REG_QUERY_VALUE(hkey, REG_VALUE_CURRENT_PROFILE, &valuetype, (LPBYTE)&strvalue, &datasize);
    RegCloseKey(hkey);
    if (verify)
    {
        verify->profileID = ato64i(strvalue);
    }

    // Step 2. check that the profile key exists
    char profilekey[MYEARS_STRING_LENGTH];
    if (strlen(REG_KEY_MYEARS_ROOT"\\") + strlen(strvalue) + 1 > MYEARS_STRING_LENGTH)
    {
        return MYEARS_ERR_SETTINGS_INVALID;
    }
    strcpy(profilekey, REG_KEY_MYEARS_ROOT"\\");
    strcat(profilekey, strvalue);
    if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, profilekey, 0, KEY_QUERY_VALUE, &hkey) != ERROR_SUCCESS)
    {
        return MYEARS_ERR_SETTINGS_INVALID;
    }

    // Step 3. check profile expiry date
    REG_QUERY_VALUE(hkey, REG_VALUE_PROFILE_EXPIRY, &valuetype, 0, &datasize);
    if (valuetype != REG_SZ || datasize > MYEARS_STRING_LENGTH)
    {
        RegCloseKey(hkey);
        return MYEARS_ERR_SETTINGS_INVALID;
    }
    REG_QUERY_VALUE(hkey, REG_VALUE_PROFILE_EXPIRY, &valuetype, (LPBYTE)&strvalue, &datasize);
    __int64 expiry = ato64i(strvalue);
    if (verify)
    {
        verify->profileexpiry = expiry;
    }
    time_t currenttime;
    time(&currenttime);
    if (currenttime > expiry / 1000)
    {
        RegCloseKey(hkey);
        return MYEARS_ERR_EXPIRED;
    }

    // Step 4. attempt to open profile data file
    int version = MYEARS_FILE_VERSION;
    do
    {
        char verstr[MYEARS_STRING_LENGTH];
        _itoa(version, verstr, 10);
        if (RegQueryValueEx(hkey, verstr, 0, &valuetype, 0, &datasize) == ERROR_SUCCESS)
        {
            if (valuetype != REG_SZ || datasize > MYEARS_STRING_LENGTH)
            {
                RegCloseKey(hkey);
                return MYEARS_ERR_SETTINGS_INVALID;
            }
            REG_QUERY_VALUE(hkey, verstr, &valuetype, (LPBYTE)&strvalue, &datasize);
	        FILE* file = fopen(strvalue, "rb");
            if (file)
            {
                fclose(file);
                if (path && (len > strlen(strvalue)))
                {
                    strcpy(path, strvalue);
                }
                if (verify)
                {
                    verify->fileversion = version;
                }
                RegCloseKey(hkey);
                return MYEARS_OK;
            }
        }
    } while(--version > 0);

    RegCloseKey(hkey);
    return MYEARS_ERR_FILE_NOTFOUND;
#else
    #error Please define a settings storage format.
#endif
}


// ================================================
// DownmixMyEars::MyEarsProfile
// ================================================
class MyEarsProfile : public RiffChunkReader
{
public:
    MyEarsProfile() : mVersion(0), mID(0), mExpiry(0) {}

    FMOD_SINT64 getExpiry() { return mExpiry; }
    FMOD_SINT64 getID() { return mID; }

    // RiffChunkReader
    unsigned int getSupportedTag() const { return (unsigned int)MYEARS_CHUNKTAG_PROFILE; }

protected:
    // RiffChunkReader
    MYEARS_ERROR_CODE readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* file, bool* readsuccess);

private:
    unsigned int mVersion;
    FMOD_SINT64 mID;
    FMOD_SINT64 mExpiry;
};

MYEARS_ERROR_CODE MyEarsProfile::readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* file, bool* readsuccess)
{
	MYEARS_CHECK_RESULT(readRiffData(&mVersion, 4, 1, file));
    switch(mVersion)
    {
    case 0x00000001:
	    MYEARS_CHECK_RESULT(readRiffData(&mID, 8, 1, file));
	    MYEARS_CHECK_RESULT(readRiffData(&mExpiry, 8, 1, file));
        break;

    default:
        return MYEARS_OK;
    }

    *readsuccess = true;
    return MYEARS_OK;
}

// ================================================
// DownmixMyEars::BinauralFilter
// ================================================
typedef struct MyEarsIIR
{
    float   a[MYEARS_FILTER_ORDER + 1];
    float   b[MYEARS_FILTER_ORDER + 1];
    float   state[MYEARS_FILTER_ORDER];
    int     delay;
    float  *buffer;
    float  *bufferend;
    float  *bufferpos;

    MyEarsIIR()
    {
        delay = 0;
        buffer = 0;
    }

    MYEARS_ERROR_CODE close()
    {
        if (buffer)
        {
            FMOD_Memory_Free(buffer);
            buffer = 0;
        }

        return MYEARS_OK;
    }

    MYEARS_ERROR_CODE load(RSAFileDecryptor *file);
    MYEARS_ERROR_CODE init();
    FMOD_INLINE float apply(float sample);
}MyEarsIIR;

class BinauralFilter
{
public:
    MYEARS_ERROR_CODE release()
    {
        mLeftFilter.close();
        mRightFilter.close();

        FMOD_Memory_Free(this);

        return MYEARS_OK;
    }

    void apply(float sample, float* left, float* right) { *left = mLeftFilter.apply(sample); *right = mRightFilter.apply(sample); }
    void applyAndSum(float sample, float* left, float* right) { *left += mLeftFilter.apply(sample); *right += mRightFilter.apply(sample); }

    MyEarsIIR* left() { return &mLeftFilter; }
    MyEarsIIR* right() { return &mRightFilter; }

private:
    MyEarsIIR mLeftFilter;
    MyEarsIIR mRightFilter;
};

class BinauralFilterChunkReader : public RiffChunkReader
{
public:
    BinauralFilterChunkReader(BinauralFilter* filter) : mBinauralFilter(filter), mIndex(-1) {}

    int getChannelIndex() { return mIndex; }
    bool isReflectionFilter() { return mIsReflection; }

    // RiffChunkReader
    unsigned int getSupportedTag() const { return (unsigned int)MYEARS_CHUNKTAG_FILTER; }

protected:
    // RiffChunkReader
    MYEARS_ERROR_CODE readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* file, bool* readsuccess);

private:
    static const int speakerIndexTable[MYEARS_VIRTUALSPEAKERS];
    BinauralFilter* mBinauralFilter;
    int mIndex;
    bool mIsReflection;
};

const int BinauralFilterChunkReader::speakerIndexTable[] = 
{
    FMOD_SPEAKER_BACK_LEFT,
    FMOD_SPEAKER_BACK_LEFT,
    FMOD_SPEAKER_FRONT_LEFT,
    FMOD_SPEAKER_FRONT_LEFT,
    FMOD_SPEAKER_FRONT_RIGHT,
    FMOD_SPEAKER_FRONT_RIGHT,
    FMOD_SPEAKER_BACK_RIGHT,
    FMOD_SPEAKER_BACK_RIGHT,
    FMOD_SPEAKER_FRONT_CENTER,
    FMOD_SPEAKER_FRONT_CENTER,
    FMOD_SPEAKER_SIDE_LEFT,
    FMOD_SPEAKER_SIDE_LEFT,
    FMOD_SPEAKER_SIDE_RIGHT,
    FMOD_SPEAKER_SIDE_RIGHT,
};

MYEARS_ERROR_CODE BinauralFilterChunkReader::readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* file, bool* readsuccess)
{
    int index;

    MYEARS_CHECK_RESULT(readRiffData(&index, 4, 1, file));
    if (index < 0 || index >= MYEARS_VIRTUALSPEAKERS)
    {
        return MYEARS_ERR_FILE_FORMAT;
    }

    mIndex = speakerIndexTable[index];
    mIsReflection = (index % 2 == 1);

    MYEARS_CHECK_RESULT(mBinauralFilter->left()->load(file));
    MYEARS_CHECK_RESULT(mBinauralFilter->right()->load(file));

    MYEARS_CHECK_RESULT(mBinauralFilter->left()->init());
    MYEARS_CHECK_RESULT(mBinauralFilter->right()->init());

    *readsuccess = true;
    return MYEARS_OK;
}

MYEARS_ERROR_CODE MyEarsIIR::load(RSAFileDecryptor *file)
{
    MYEARS_CHECK_RESULT(readRiffData(&delay, 4, 1, file));
    MYEARS_CHECK_RESULT(readRiffData(b, 4, MYEARS_FILTER_ORDER + 1, file));
    MYEARS_CHECK_RESULT(readRiffData(a, 4, MYEARS_FILTER_ORDER + 1, file));

    if (buffer)
    {
        FMOD_Memory_Free(buffer);
        buffer = 0;
    }

    if (delay)
    {
        buffer = (float*)FMOD_Memory_Alloc(delay * sizeof(float));
        if (!buffer)
        {
            return MYEARS_ERR_MEMORY;
        }
        bufferend = buffer + delay;
    }

    return MYEARS_OK;
}

MYEARS_ERROR_CODE MyEarsIIR::init()
{
    if (buffer)
    {
        FMOD_memset(buffer, 0, delay * sizeof(float));
        bufferpos = buffer;
    }
    FMOD_memset(state, 0, MYEARS_FILTER_ORDER * sizeof(float));

    return MYEARS_OK;
}

float MyEarsIIR::apply(float sample)
{
    // apply tiny dc offset to prevent float denorm values

    sample += 1.0e-20f;

    // apply ITD delay

    if (buffer)
    {
        *bufferpos = sample;
        if (++bufferpos >= bufferend)
        {
            bufferpos = buffer;
        }
        sample = *bufferpos;
    }

    float *currstate = state;
    float *nextstate = currstate + 1;
    float *curra = a + 1;
    float *currb = b;

    // apply filter in transposed Direct Form II

    float y = *(currb++) * sample + *currstate;                                 //  0
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  1
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  2
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  3
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  4
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  5
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  6
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  7
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  8
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     //  9
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     // 10
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     // 11
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *(nextstate++);     // 12
    *(currstate++) = *(currb++) * sample - *(curra++) * y + *nextstate;         // 13
    *currstate = *currb * sample - *curra * y;                                  // 14

    return y;
}

// ================================================
// DownmixMyEars::LFEFilter
// ================================================
typedef struct LFEIIR
{
    float a[MYEARS_LFE_ORDER + 1];
    float b[MYEARS_LFE_ORDER + 1];
    float state[MYEARS_LFE_ORDER];

    MYEARS_ERROR_CODE init(float cutoff);
    FMOD_INLINE float apply(float sample);
}LFEIIR;

class LFEFilter
{
public:
    MYEARS_ERROR_CODE init(float gain, float cutoff);
    MYEARS_ERROR_CODE release() { FMOD_Memory_Free(this); return MYEARS_OK; }

    float apply(float sample) { return mFilter[1].apply(mFilter[0].apply(sample)) * mGain; }

    float getGain() { return mGain; }
    void setGain(float gain) { mGain = gain; }

private:

    float mGain;
    float mCutoff;
    LFEIIR mFilter[2];
};


MYEARS_ERROR_CODE LFEFilter::init(float gain, float cutoff)
{
    mGain = gain;
    mCutoff = cutoff;

    MYEARS_CHECK_RESULT(mFilter[0].init(mCutoff));
    MYEARS_CHECK_RESULT(mFilter[1].init(mCutoff));

    return MYEARS_OK;
}

MYEARS_ERROR_CODE LFEIIR::init(float cutoff)
{
    float damp = sqrtf(0.5f);
    float c = 1.0f / FMOD_TAN(FMOD_PI * cutoff / ((float)MYEARS_SAMPLE_RATE));
    float cc = c * c;

    b[0] = 1.0f / (1.0f + 2.0f*damp*c + cc);
    b[1] = 2.0f * b[0];
    b[2] = b[0];

    a[0] = 1.0f;
    a[1] = 2.0f * b[0] * (1.0f - cc);
    a[2] = b[0] * (1.0f - 2.0f * damp*c + cc);

    state[0] = 0.0f;
    state[1] = 0.0f;

    return MYEARS_OK;
}

float LFEIIR::apply(float sample)
{
    // apply tiny dc offset to prevent float denorm values

    sample += 1.0e-20f;

    // apply filter in transposed Direct Form II

    float y  = b[0] * sample            + state[0]; //  0
    state[0] = b[1] * sample - a[1] * y + state[1]; //  1
    state[1] = b[2] * sample - a[2] * y;            //  2

    return y;
}


// ================================================
// DownmixMyEars
// ================================================

/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]

	[SEE_ALSO]
]
*/

FMOD_RESULT DownmixMyEars::init(unsigned int dspbuffersize, unsigned int rate, FMOD_SPEAKERMODE outputspeakermode, void *extradata)
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "DownmixMyEars::init", "dspbuffersize: %d  rate: %d.\n", dspbuffersize, rate));

    {
        mFileVersion = 0;
        for(int i = 0; i < MYEARS_MAX_INPUT_CHANNELS; ++i)
        {
            mFilter[i] = 0;
            mReflectionFilter[i] = 0;
        }
        mLFEFilter = 0;
        mUseReflectionFilters = false;
    }

    if (rate != MYEARS_SAMPLE_RATE)
    {
        mLastError = MYEARS_ERR_SAMPLERATE;

        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "DownmixMyEars::init", "rate must be %d\n", MYEARS_SAMPLE_RATE));

        return MAP_FROM_MYEARS_ERROR(mLastError);
    }

#ifdef MYEARS_5POINT1
    mNumInputChannels   = 6;
#else
    mNumInputChannels   = 8;
#endif

    mNumOutputChannels  = 2;

    if (extradata)
    {
        MyEarsExtraData *myearsdata = (MyEarsExtraData *)extradata;
        // read initialisation data here
    }

    mLFEFilter = FMOD_Object_Alloc(LFEFilter);
    if (!mLFEFilter)
    {
        mLastError = MYEARS_ERR_MEMORY;

        return MAP_FROM_MYEARS_ERROR(mLastError);
    }
    if ((mLastError = mLFEFilter->init(MYEARS_LFE_GAIN, MYEARS_LFE_CUTOFF)) != MYEARS_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "DownmixMyEars::init", "Error initialising LFEFilter\n"));

        return MAP_FROM_MYEARS_ERROR(mLastError);
    }

    char filepath[MYEARS_STRING_LENGTH];

    if ((mLastError = checkProfileAvailability(filepath, MYEARS_STRING_LENGTH, &mRegistryVerifyData)) != MYEARS_OK)
    {
        return MAP_FROM_MYEARS_ERROR(mLastError);
    }

    if ((mLastError = loadProfile(filepath)) != MYEARS_OK)
    {
        FLOG((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "DownmixMyEars::init", "Error opening MyEars file: %s\n", filepath));

        return MAP_FROM_MYEARS_ERROR(mLastError);
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "DownmixMyEars::init", "Successfully loaded MyEars file: %s\n", filepath));
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "DownmixMyEars::init", "done.\n"));

    mLastError = MYEARS_OK;
    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]

	[SEE_ALSO]
]
*/
FMOD_RESULT DownmixMyEars::shutdown()
{
    for(int i = 0; i < MYEARS_MAX_INPUT_CHANNELS; ++i)
    {
        if (mFilter[i])
        {
            mFilter[i]->release();
            mFilter[i] = 0;
        }
        if (mReflectionFilter[i])
        {
            mReflectionFilter[i]->release();
            mReflectionFilter[i] = 0;
        }
    }

    if (mLFEFilter)
    {
        mLFEFilter->release();
        mLFEFilter = 0;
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

	[SEE_ALSO]
]
*/
FMOD_RESULT DownmixMyEars::encode(float* inbuffer, float* outbuffer, unsigned int numsamples)
{
    float* in  = inbuffer;
    float* out = outbuffer;
    unsigned int i;

#ifdef MYEARS_SUPPORT_EXTERNALISE_FILTERS
    if (mUseReflectionFilters)
    {
        switch(mNumInputChannels)
        {
        case 8:
            for(i = 0; i < numsamples; ++i)
            {
                float extleft;
                float extright;
                float lfe;

                mFilter[FMOD_SPEAKER_FRONT_LEFT]->apply(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_FRONT_LEFT]->apply(*in++, &extleft, &extright);
                mFilter[FMOD_SPEAKER_FRONT_RIGHT]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_FRONT_RIGHT]->applyAndSum(*in++, &extleft, &extright);
                mFilter[FMOD_SPEAKER_FRONT_CENTER]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_FRONT_CENTER]->applyAndSum(*in++, &extleft, &extright);

                lfe     = mLFEFilter->apply(*in++);
                out[0] += lfe;
                out[1] += lfe;

                mFilter[FMOD_SPEAKER_BACK_LEFT]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_BACK_LEFT]->applyAndSum(*in++, &extleft, &extright);
                mFilter[FMOD_SPEAKER_BACK_RIGHT]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_BACK_RIGHT]->applyAndSum(*in++, &extleft, &extright);
                mFilter[FMOD_SPEAKER_SIDE_LEFT]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_SIDE_LEFT]->applyAndSum(*in++, &extleft, &extright);
                mFilter[FMOD_SPEAKER_SIDE_RIGHT]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_SIDE_RIGHT]->applyAndSum(*in++, &extleft, &extright);

                out[0] += extleft * MYEARS_EXTERNALISE_GAIN;
                out[1] += extright * MYEARS_EXTERNALISE_GAIN;

                out[0] *= 0.5f;
                out[1] *= 0.5f;

                out += 2;
            }
            break;

        case 6:
            for(i = 0; i < numsamples; ++i)
            {
                float extleft;
                float extright;
                float lfe;

                mFilter[FMOD_SPEAKER_FRONT_LEFT]->apply(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_FRONT_LEFT]->apply(*in++, &extleft, &extright);
                mFilter[FMOD_SPEAKER_FRONT_RIGHT]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_FRONT_RIGHT]->applyAndSum(*in++, &extleft, &extright);
                mFilter[FMOD_SPEAKER_FRONT_CENTER]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_FRONT_CENTER]->applyAndSum(*in++, &extleft, &extright);

                lfe     = mLFEFilter->apply(*in++);
                out[0] += lfe;
                out[1] += lfe;

                mFilter[FMOD_SPEAKER_BACK_LEFT]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_BACK_LEFT]->applyAndSum(*in++, &extleft, &extright);
                mFilter[FMOD_SPEAKER_BACK_RIGHT]->applyAndSum(*in, &out[0], &out[1]);
                mReflectionFilter[FMOD_SPEAKER_BACK_RIGHT]->applyAndSum(*in++, &extleft, &extright);

                out[0] += extleft * MYEARS_EXTERNALISE_GAIN;
                out[1] += extright * MYEARS_EXTERNALISE_GAIN;

                out[0] *= 0.5f;
                out[1] *= 0.5f;

                out += 2;
            }
            break;

        default:
            return FMOD_ERR_INTERNAL;

        }
    }
    else
#endif
    {
        switch(mNumInputChannels)
        {
        case 8:
            for(i = 0; i < numsamples; ++i)
            {
                float lfe;

                mFilter[FMOD_SPEAKER_FRONT_LEFT]->apply(*in++, &out[0], &out[1]);
                mFilter[FMOD_SPEAKER_FRONT_RIGHT]->applyAndSum(*in++, &out[0], &out[1]);
                mFilter[FMOD_SPEAKER_FRONT_CENTER]->applyAndSum(*in++, &out[0], &out[1]);

                lfe     = mLFEFilter->apply(*in++);
                out[0] += lfe;
                out[1] += lfe;

                mFilter[FMOD_SPEAKER_BACK_LEFT]->applyAndSum(*in++, &out[0], &out[1]);
                mFilter[FMOD_SPEAKER_BACK_RIGHT]->applyAndSum(*in++, &out[0], &out[1]);
                mFilter[FMOD_SPEAKER_SIDE_LEFT]->applyAndSum(*in++, &out[0], &out[1]);
                mFilter[FMOD_SPEAKER_SIDE_RIGHT]->applyAndSum(*in++, &out[0], &out[1]);

                out[0] *= 0.5f;
                out[1] *= 0.5f;

                out += 2;
            }
            break;

        case 6:
            for(i = 0; i < numsamples; ++i)
            {
                float lfe;

                mFilter[FMOD_SPEAKER_FRONT_LEFT]->apply(*in++, &out[0], &out[1]);
                mFilter[FMOD_SPEAKER_FRONT_RIGHT]->applyAndSum(*in++, &out[0], &out[1]);
                mFilter[FMOD_SPEAKER_FRONT_CENTER]->applyAndSum(*in++, &out[0], &out[1]);

                lfe     = mLFEFilter->apply(*in++);
                out[0] += lfe;
                out[1] += lfe;

                mFilter[FMOD_SPEAKER_BACK_LEFT]->applyAndSum(*in++, &out[0], &out[1]);
                mFilter[FMOD_SPEAKER_BACK_RIGHT]->applyAndSum(*in++, &out[0], &out[1]);

                out[0] *= 0.5f;
                out[1] *= 0.5f;

                out += 2;
            }
            break;

        default:
            return FMOD_ERR_INTERNAL;
        
        }
    }

    return FMOD_OK;
}


class MyEarsFormatChunkReader : public RiffChunkReader
{
public:
    MyEarsFormatChunkReader()
    {
        mVersion = 0;
    }

    unsigned int getVersion() { return mVersion; }

    // RiffChunkReader
    unsigned int getSupportedTag() const { return MYEARS_CHUNKTAG_FORMAT; }
    MYEARS_ERROR_CODE readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* file, bool *readsuccess)
    {
	    MYEARS_CHECK_RESULT(readRiffData(&mVersion, 4, 1, file));
        switch(mVersion)
        {
        case 0x00000001:
            // nothing to read
            break;

        default:
            return MYEARS_OK;
        }

        *readsuccess = true;
        return MYEARS_OK;
    }

private:
    unsigned int mVersion;
};


class MyEarsFilterHeaderChunkReader : public RiffChunkReader
{
public:
    MyEarsFilterHeaderChunkReader()
    {
        mVersion = 0;
    }

    unsigned int getVersion() { return mVersion; }

    // RiffChunkReader
    unsigned int getSupportedTag() const { return MYEARS_CHUNKTAG_FILTER_HEADER; }
    MYEARS_ERROR_CODE readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* file, bool* readsuccess)
    {
	    MYEARS_CHECK_RESULT(readRiffData(&mVersion, 4, 1, file));
        switch(mVersion)
        {
        case 0x00000001:
            // nothing to read
            break;

        default:
            return MYEARS_OK;
        }

        *readsuccess = true;
        return MYEARS_OK;
    }

private:
    unsigned int mVersion;
};


class MyEarsListChunkReader : public RiffChunkReader
{
public:
    MyEarsListChunkReader(BinauralFilter** filterset, BinauralFilter** reflectionset) : mFilterSet(filterset), mReflectionFilterSet(reflectionset) {}

    // RiffChunkReader
    unsigned int getSupportedTag() const { return MYEARS_CHUNKTAG_LIST; }
    MYEARS_ERROR_CODE readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* file, bool* readsuccess)
    {
        RiffChunkHeader chunkheader;
        unsigned int listtype;
	    MYEARS_CHECK_RESULT(readRiffData(&listtype, 4, 1, file));

        switch(listtype)
        {
        case MYEARS_CHUNKTAG_FILTER_LIST:
            {
                MyEarsFilterHeaderChunkReader filterheaderchunk;

                while(!isPastChunk(header, file))
                {
                    MYEARS_CHECK_RESULT(readChunkHeader(&chunkheader, file));
                    switch(chunkheader.tag)
                    {
                    case MYEARS_CHUNKTAG_FILTER_HEADER:
                        {
                            MYEARS_CHECK_RESULT(filterheaderchunk.readChunk(chunkheader, file));
                            if (filterheaderchunk.getVersion() > MYEARS_FILE_FILTER_VERSION)
                            {
                                MYEARS_CHECK_RESULT(skipChunk(header, file));
                                return MYEARS_OK;
                            }
                        }

                        break;

                    case MYEARS_CHUNKTAG_FILTER:
                        {
                            // error if hitting speaker chunk before header
                            if (filterheaderchunk.getVersion() == 0)
                            {
                                return MYEARS_ERR_FILE_FORMAT;
                            }

                            switch (filterheaderchunk.getVersion())
                            {
                            case 0x00000001:
                                {
                                    int channelindex;

                                    BinauralFilter* filter = FMOD_Object_Alloc(BinauralFilter);
                                    if (!filter)
                                    {
                                        return MYEARS_ERR_MEMORY;
                                    }

                                    BinauralFilterChunkReader filterreader(filter);

                                    MYEARS_CHECK_RESULT(filterreader.readChunk(chunkheader, file));
                                    channelindex = filterreader.getChannelIndex();
                                    if (channelindex < 0 || channelindex >= MYEARS_MAX_INPUT_CHANNELS)
                                    {
                                        MYEARS_CHECK_RESULT(filter->release());                           
                                        return MYEARS_ERR_FILE_FORMAT;
                                    }

                                    BinauralFilter** targetfilter = filterreader.isReflectionFilter() ? 
                                        &mReflectionFilterSet[channelindex] : &mFilterSet[channelindex];

                                    if (*targetfilter)
                                    {
                                        MYEARS_CHECK_RESULT(filter->release());                           
                                        return MYEARS_ERR_FILE_FORMAT;
                                    }

                                    *targetfilter = filter;
                                    filter = 0;
                                }

                                break;

                            default:
                                // should cover every case
                                return MYEARS_ERR_FILE_FORMAT;
                            }
                        }

                        break;

                    default:
                        MYEARS_CHECK_RESULT(skipChunk(chunkheader, file));
                    }
                }
            }

            break;

        default:
            return MYEARS_OK;
        }

        *readsuccess = true;
        return MYEARS_OK;
    }

private:
    BinauralFilter** mFilterSet;
    BinauralFilter** mReflectionFilterSet;
};


class MyEarsChunkReader : public RiffChunkReader
{
public:
    MyEarsChunkReader(DownmixMyEars* myears) : mMyEars(myears) {}

    // RiffChunkReader
    unsigned int getSupportedTag() const { return MYEARS_CHUNKTAG_RIFF; }
    MYEARS_ERROR_CODE readChunkInternal(const RiffChunkHeader& header, RSAFileDecryptor* file, bool* readsuccess)
    {
        RiffChunkHeader chunkheader;
        unsigned int filetype;
	    MYEARS_CHECK_RESULT(readRiffData(&filetype, 4, 1, file));

        if (filetype != MYEARS_CHUNKTAG_MAIN)
        {
            return MYEARS_ERR_FILE_FORMAT;
        }

        while(!isPastChunk(header, file))
        {
            MYEARS_CHECK_RESULT(readChunkHeader(&chunkheader, file));
            switch(chunkheader.tag)
            {
            case MYEARS_CHUNKTAG_FORMAT:
                {
                    MyEarsFormatChunkReader formatchunkreader;

                    MYEARS_CHECK_RESULT(formatchunkreader.readChunk(chunkheader, file));
                    mMyEars->mFileVersion = formatchunkreader.getVersion();
                    if (mMyEars->mFileVersion > MYEARS_FILE_VERSION)
                    {
                        return MYEARS_ERR_FILE_FORMAT;
                    }
                    switch (mMyEars->mFileVersion)
                    {
                    case 0x00000001:
                        // all further chunks are encrypted
                        MYEARS_CHECK_RESULT(MAP_TO_MYEARS_ERROR(file->beginDecryption(&mDecryptionKey)));
                        break;

                    default:
                        // should cover every case
                        return MYEARS_ERR_FILE_FORMAT;
                    }
                }

                break;

            case MYEARS_CHUNKTAG_PROFILE:
                {
                    MyEarsProfile profile;

                    if (!mMyEars->mFileVersion)
                    {
                        return MYEARS_ERR_FILE_FORMAT;
                    }
                    switch (mMyEars->mFileVersion)
                    {
                    case 0x00000001:
                        MYEARS_CHECK_RESULT(profile.readChunk(chunkheader, file));
                        mMyEars->mProfileID = profile.getID();
                        mMyEars->mProfileExpiry = profile.getExpiry();
                        break;

                    default:
                        // should cover every case
                        return MYEARS_ERR_FILE_FORMAT;
                    }
                }

                break;

            case MYEARS_CHUNKTAG_LIST:
                {
                    MyEarsListChunkReader listchunkreader(mMyEars->mFilter, mMyEars->mReflectionFilter);

                    if (!mMyEars->mFileVersion)
                    {
                        return MYEARS_ERR_FILE_FORMAT;
                    }
                    switch (mMyEars->mFileVersion)
                    {
                    case 0x00000001:
                        MYEARS_CHECK_RESULT(listchunkreader.readChunk(chunkheader, file));
                        break;

                    default:
                        // should cover every case
                        return MYEARS_ERR_FILE_FORMAT;
                    }
                }

                break;

            default:
                MYEARS_CHECK_RESULT(skipChunk(chunkheader, file));
            }
        }

        *readsuccess = true;
        return MYEARS_OK;
    }

private:
    DownmixMyEars *mMyEars;

    static const RSAKey mDecryptionKey;
};

const RSAKey MyEarsChunkReader::mDecryptionKey = 
{
    { 0x53, 0x4a, 0x41, 0x77, 0x20, 0x38, 0xaf, 0x02 },
    { 0x21, 0x0f, 0x30, 0x5b, 0xa1, 0x64, 0xac, 0x89 },
    { 0xe9, 0x0e, 0x3a, 0x2c, 0x3b, 0x3d, 0x8e, 0x02 }
};


MYEARS_ERROR_CODE DownmixMyEars::loadProfile(const char *filename)
{
    MyEarsChunkReader chunkreader(this);
    RiffChunkHeader header;
    MYEARS_ERROR_CODE result;

    RSAFileDecryptor decryptor;

    if ((result = MAP_TO_MYEARS_ERROR(decryptor.init())) != MYEARS_OK)
    {
        return result;
    }

    if ((result = MAP_TO_MYEARS_ERROR(decryptor.open(filename))) != MYEARS_OK)
    {
        return result;
    }

    if ((result = chunkreader.readChunkHeader(&header, &decryptor)) != MYEARS_OK)
    {
        return result;
    }

    if (header.tag != MYEARS_CHUNKTAG_RIFF)
    {
        return MYEARS_ERR_FILE_FORMAT;
    }

    if ((result = chunkreader.readChunk(header, &decryptor)) != MYEARS_OK)
    {
        return result;
    }

    if ((result = MAP_TO_MYEARS_ERROR(decryptor.close())) != MYEARS_OK)
    {
        return result;
    }

    return validateProfile();
}


MYEARS_ERROR_CODE DownmixMyEars::validateProfile()
{
    if ( mProfileExpiry != mRegistryVerifyData.profileexpiry ||
        mProfileID     != mRegistryVerifyData.profileID     ||
        mFileVersion   != mRegistryVerifyData.fileversion      )
    {
        return MYEARS_ERR_VERIFY;
    }

    for(int i = 0; i < MYEARS_MAX_INPUT_CHANNELS; ++i)
    {
        if (i == FMOD_SPEAKER_LOW_FREQUENCY)
        {
            if (mFilter[i] || mReflectionFilter[i])
            {
                return MYEARS_ERR_FILE_FORMAT;
            }
        }
        else
        {
            if (!mFilter[i])
            {
                return MYEARS_ERR_FILE_FORMAT;
            }
#ifdef MYEARS_SUPPORT_EXTERNALISE_FILTERS
            if (!mReflectionFilter[i])
            {
                return FMOD_ERR_FORMAT;
            }
#endif
        }
    }

    return MYEARS_OK;
}

}

#endif //FMOD_SUPPORT_MYEARS
