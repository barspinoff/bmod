#include "fsbank_misc.h"
#include "fsbank_file.h"
#include "fsbank_file_disk.h"
#include "fsbank_file_memory.h"
#include "fmod_autocleanup.h"
#include "fmod_string.h"

namespace FSBANK
{

File::File()
{

}


FSBANK_RESULT File::createFile(const char *filePath, bool readOnly, bool unicode, File **file)
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    File           *localFile   = NULL;
    FMOD::AutoRelease<File> autoLocalFile;
    
    if (file == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    localFile = (File *)FMOD_Object_Alloc(FileDisk);
    autoLocalFile = localFile;
    FSBANK_ERRCHECK(localFile == NULL ? FSBANK_ERR_MEMORY : FSBANK_OK);

    fbResult = localFile->open(filePath, readOnly, unicode);
    FSBANK_ERRCHECK(fbResult);

    *file = localFile;
    autoLocalFile.releasePtr();
    return FSBANK_OK;
}


FSBANK_RESULT File::release()
{
    close();

    FMOD_Memory_Free(this);
    return FSBANK_OK;
}


FSBANK_RESULT File::getLength(unsigned int *length)
{
    FSBANK_RESULT   fbResult            = FSBANK_OK;
    unsigned int    originalLocation    = 0;

    fbResult = tell(&originalLocation);
    FSBANK_ERRCHECK(fbResult);

    fbResult = seek(0, SEEK_END);
    FSBANK_ERRCHECK(fbResult);

    fbResult = tell(length);
    FSBANK_ERRCHECK(fbResult);

    fbResult = seek(originalLocation, SEEK_SET);
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}


FSBANK_RESULT File::encryptAll(const char *key)
{
    const unsigned int  CHUNK_SIZE                  = 1024;
    FSBANK_RESULT       fbResult                    = FSBANK_OK;
    unsigned int        originalLocation            = 0;
    unsigned int        bytesRemaining              = 0;
    char                encryptBuffer[CHUNK_SIZE]   = {0};
    unsigned int        keyLength                   = FMOD_strlen(key);
    unsigned int        keyIndex                    = 0;

    fbResult = tell(&originalLocation);
    FSBANK_ERRCHECK(fbResult);

    fbResult = seek(0, SEEK_SET);
    FSBANK_ERRCHECK(fbResult);

    fbResult = getLength(&bytesRemaining);
    FSBANK_ERRCHECK(fbResult);

    while (bytesRemaining)
    {
        unsigned int numBytes = (bytesRemaining > CHUNK_SIZE) ? CHUNK_SIZE : bytesRemaining;

        fbResult = read(encryptBuffer, numBytes);
        FSBANK_ERRCHECK(fbResult);

        for (unsigned int i = 0; i < numBytes; i++)
        {
            FMOD_ENCRYPT(encryptBuffer[i], key[keyIndex]);
            
            keyIndex++;
            if (keyIndex >= keyLength)
            {
                keyIndex = 0;
            }
        }

        fbResult = seek(-(int)numBytes, SEEK_CUR);
        FSBANK_ERRCHECK(fbResult);

        fbResult = write(encryptBuffer, numBytes);
        FSBANK_ERRCHECK(fbResult);

        // Required in-between read / write when "updating" files
        fbResult = seek(0, SEEK_CUR);
        FSBANK_ERRCHECK(fbResult);

        bytesRemaining -= numBytes;
    }

    fbResult = seek(originalLocation, SEEK_SET);
    FSBANK_ERRCHECK(fbResult);

    return FSBANK_OK;
}

};
