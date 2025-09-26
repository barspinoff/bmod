#include "fsbank_misc.h"
#include "fsbank_md5hash.h"
#include "fmod_string.h"
#include "fmod_stringw.h"
#include "fmod_os_misc.h"
#include "fmod_types.h"
#include <string.h>
#include <wchar.h>

namespace FSBANK
{

FSBANK_RESULT extractBaseName(const char *srcName, char *destName, unsigned int destNameLength, bool unicode)
{
    unsigned int baseNameStart = 0;
    unsigned int baseNameEnd = 0;
    const short *srcNameWide = (const short *)srcName;
    short *destNameWide = (short *)destName;    
    
    if (srcName == NULL || destName == NULL || destNameLength == 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }
    
    if (unicode)
    {       
        unsigned int srcNameLength = FMOD_strlenW(srcNameWide);
        for (unsigned int i = 0; i < srcNameLength; i++)
        {
            if (srcNameWide[i] == L'\\' || srcNameWide[i] == L'/')
            {
                baseNameStart = i + 1;
            }
            else if (srcNameWide[i] == L'.')
            {
                baseNameEnd = i;
            }
        }
    }
    else
    {
        unsigned int srcNameLength = FMOD_strlen(srcName);
        for (unsigned int i = 0; i < srcNameLength; i++)
        {
            if (srcName[i] == '\\' || srcName[i] == '/')
            {
                baseNameStart = i + 1;
            }
            else if (srcName[i] == '.')
            {
                baseNameEnd = i;
            }
        }
    }
        
    unsigned int copyLength = destNameLength - 1;
    if (baseNameEnd > baseNameStart)
    {
        copyLength = FMOD_MIN(copyLength, baseNameEnd - baseNameStart);
    }
        
    if (unicode)
    {    
        FMOD_strncpyW(destNameWide, srcNameWide + baseNameStart, copyLength);
        destNameWide[copyLength] = L'\0';
    }
    else
    {
        FMOD_strncpy(destName, srcName + baseNameStart, copyLength);
        destName[copyLength] = '\0';
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT extractMergedBaseName(const char* const *srcNames, unsigned int srcNamesCount, char *destName, unsigned int destNameLength, bool unicode)
{
    if (srcNames == NULL || destName == NULL || destNameLength == 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }
    
    FSBANK_RESULT fbResult = extractBaseName(srcNames[0], destName, destNameLength, unicode);
    FSBANK_ERRCHECK(fbResult);
    
    if (srcNamesCount > 1)
    {
        if (unicode)
        {
            FMOD_strcat(destName, "_et_al");
        }
        else
        {
            FMOD_strcatW((short *)destName, (const short *)L"_et_al");
        }
    }
    
    return FSBANK_OK;
}


FSBANK_RESULT createHexHashString(const char* const *srcNames, unsigned int srcNamesCount, char *destName, unsigned int destNameLength, bool unicode)
{
    if (srcNames == NULL || srcNamesCount > 16 || destName == NULL || destNameLength == 0)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }
    
    MD5Hash pathHash;
    for (unsigned int i = 0; i < srcNamesCount; i++)
    {
        pathHash.update(srcNames[i], unicode ? (FMOD_strlenW((const short *)srcNames[i]) * sizeof(short)) : (FMOD_strlen(srcNames[i])));
    }
    
    unsigned char hashDigest[16] = {0};
    pathHash.final(hashDigest);
    
    if (unicode)
    {
        swprintf((wchar_t *)destName, destNameLength, L"%X%X%X%X%X%X%X%X%X%X%X%X%X%X%X%X",
            hashDigest[0],  hashDigest[1],  hashDigest[2],  hashDigest[3],
            hashDigest[4],  hashDigest[5],  hashDigest[6],  hashDigest[7],
            hashDigest[8],  hashDigest[9],  hashDigest[10], hashDigest[11],
            hashDigest[12], hashDigest[13], hashDigest[14], hashDigest[15]);
    }
    else
    {
        FMOD_snprintf(destName, destNameLength, "%X%X%X%X%X%X%X%X%X%X%X%X%X%X%X%X",
            hashDigest[0],  hashDigest[1],  hashDigest[2],  hashDigest[3],
            hashDigest[4],  hashDigest[5],  hashDigest[6],  hashDigest[7],
            hashDigest[8],  hashDigest[9],  hashDigest[10], hashDigest[11],
            hashDigest[12], hashDigest[13], hashDigest[14], hashDigest[15]);
    }
    
    return FSBANK_OK;
}    

    
FSBANK_RESULT debugOutputTrace(const char *format, ...)
{
    char    debugString[256] = {0};
    va_list argList;

    va_start(argList, format);
    FMOD_vsnprintf(debugString, sizeof(debugString), format, argList);
    va_end(argList);

    FMOD_OS_Debug_OutputStr(debugString);
    return FSBANK_OK;    
}


const char *soundFormatToString(FMOD_SOUND_FORMAT format)
{
    switch (format)
    {
        case FMOD_SOUND_FORMAT_PCM8:        return "PCM 8bit";
        case FMOD_SOUND_FORMAT_PCM16:       return "PCM 16bit";
        case FMOD_SOUND_FORMAT_PCM24:       return "PCM 24bit";
        case FMOD_SOUND_FORMAT_PCM32:       return "PCM 32bit";
        case FMOD_SOUND_FORMAT_PCMFLOAT:    return "PCM Float";
        default:                            return "Unknown";
    };
}

};
