#include "fsbank_file_disk.h"
#include "fsbank_misc.h"
#include "fsbank_platform_compat.h"
#include "fmod_string.h"
#include "fmod_stringw.h"
#include <stdio.h>

namespace FSBANK
{

FileDisk::FileDisk()
    : File()
{
    mFileHandle = 0;
}

FSBANK_RESULT FileDisk::open(const char *filePath, bool readOnly, bool unicode)
{
    if (filePath == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    FSBANK_RESULT fbResult = openFile(filePath, readOnly, unicode, &mFileHandle);
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}


FSBANK_RESULT FileDisk::close()
{
    int errResult = 0;
    
    if (mFileHandle)
    {
        errResult = fclose((FILE *)mFileHandle);
        FSBANK_ERRCHECK(errResult != 0 ? FSBANK_ERR_FILE_OS : FSBANK_OK);
    }

    return FSBANK_OK;
}


FSBANK_RESULT FileDisk::read(void *data, unsigned int length)
{
    unsigned int objectsRead = 0;

    if (data == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    objectsRead = (unsigned int)fread(data, sizeof(char), length, (FILE *)mFileHandle);
    FSBANK_ERRCHECK(objectsRead != length ? FSBANK_ERR_FILE_OS : FSBANK_OK);

    return FSBANK_OK;
}


FSBANK_RESULT FileDisk::write(const void *data, unsigned int length)
{
    unsigned int objectsWritten = 0;

    if (data == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    objectsWritten = (unsigned int)fwrite(data, sizeof(char), length, (FILE *)mFileHandle);
    FSBANK_ERRCHECK(objectsWritten != length ? FSBANK_ERR_FILE_OS : FSBANK_OK);

    return FSBANK_OK;
}


FSBANK_RESULT FileDisk::seek(int offset, int origin)
{
    int errResult = 0;
    
    errResult = fseek((FILE *)mFileHandle, offset, origin);
    FSBANK_ERRCHECK(errResult != 0 ? FSBANK_ERR_FILE_OS : FSBANK_OK);    
    
    return FSBANK_OK;
}


FSBANK_RESULT FileDisk::tell(unsigned int *position)
{
    if (position == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_FILE_OS);
    }

    *position = ftell((FILE *)mFileHandle);
    return FSBANK_OK;
}

};
