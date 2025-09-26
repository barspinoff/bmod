#include "fsbank_platform_compat.h"
#include "fsbank_misc.h"
#include "fsbank_logmanager.h"
#include "fsbank_md5hash.h"
#include "fmod_autocleanup.h"
#include "fmod_string.h"
#include "fmod_stringw.h"
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>

namespace FSBANK
{

FSBANK_RESULT openFile(const char *filePath, bool readOnly, bool unicode, void **fileHandle)
{
    // Path may be a string literal, so create an auto freed copy for native conversion
#ifdef PLATFORM_WINDOWS
    if (unicode)
    {
        short *safeFilePath = FMOD_strdupW((const short *)filePath);
        FMOD::AutoFree autoSafeFilePath(safeFilePath);

        FSBANK_RESULT fbResult = convertToNativePath((char *)safeFilePath, unicode);
        FSBANK_ERRCHECK(fbResult);

        *fileHandle = _wfopen((const wchar_t *)safeFilePath, readOnly ? L"rb" : L"wb+");
        FSBANK_ERRCHECK(*fileHandle == NULL ? FSBANK_ERR_FILE_OS : FSBANK_OK);
    }
    else
#endif
    {
        char *safeFilePath = FMOD_strdup(filePath);
        FMOD::AutoFree autoSafeFilePath(safeFilePath);

        FSBANK_RESULT fbResult = convertToNativePath(safeFilePath, unicode);
        FSBANK_ERRCHECK(fbResult);
    
        *fileHandle = fopen(safeFilePath, readOnly ? "rb" : "wb+");
        FSBANK_ERRCHECK(*fileHandle == NULL ? FSBANK_ERR_FILE_OS : FSBANK_OK);
    }

    return FSBANK_OK;
}


FSBANK_RESULT makeDirectory(const char *path, bool unicode)
{
    if (path == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }
    
    int errResult = 0;
#ifdef PLATFORM_WINDOWS
    if (unicode)
    {
        errResult = _wmkdir((const wchar_t *)path);
        if (errResult != 0 && errno != EEXIST)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_FILE_OS, "Cannot create directory '%ls', ensure parent directory exists and has valid permissions.", path);
        }
    }
    else
#endif
    {
        errResult = _mkdir(path);
        if (errResult != 0 && errno != EEXIST)
        {
            LOG_ERROR_RETURN(FSBANK_ERR_FILE_OS, "Cannot create directory '%s', ensure parent directory exists and has valid permissions.", path);
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT getModifyTime(const char *path, unsigned int *time, bool unicode)
{
    if (path == NULL || time == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }
    
    int errResult = 0;
    struct _stat fileStats = {0};
#ifdef PLATFORM_WINDOWS
    if (unicode)
    {
        errResult = _wstat((const wchar_t *)path, &fileStats);
    }
    else
#endif
    {
        errResult = _stat(path, &fileStats);
    }
    FSBANK_ERRCHECK((errResult != 0 && errno != ENOENT) ? FSBANK_ERR_FILE_OS : FSBANK_OK);
    
    *time = (unsigned int)fileStats.st_mtime;       
    return FSBANK_OK;
}

    
FSBANK_RESULT convertToNativePath(char *path, bool unicode)
{   
    if (path == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }
    
#ifdef PLATFORM_WINDOWS
    // Convert all forward slashes to backslashes
    if (unicode)
    {
        while (short *searchPos = FMOD_strchrW((const short *)path, L'/'))
        {
            *searchPos = L'\\';
        }
    }
    else
    {
        while (char *searchPos = FMOD_strchr(path, '/'))
        {
            *searchPos = '\\';
        }
    }
#endif
    
    return FSBANK_OK;
}

};
