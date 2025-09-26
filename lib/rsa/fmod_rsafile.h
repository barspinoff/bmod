#ifndef _RSAFILE_H
#define _RSAFILE_H

#include <stdio.h>
#include "mpuint.h"

#define RSA_BLOCK_SIZE 8 // max setting: 64 (512-bit)

namespace FMOD
{
    typedef struct
    {
        unsigned char e[RSA_BLOCK_SIZE];
        unsigned char n[RSA_BLOCK_SIZE];
        unsigned char iv[RSA_BLOCK_SIZE];
    } RSAKey;

    class RSAFileEncryptor
    {
    public:
        RSAFileEncryptor() : mEncrypt(false), mFile(0), mBufferPos(0) {}
        ~RSAFileEncryptor();

        FMOD_RESULT init();
        FMOD_RESULT release();

        FMOD_RESULT beginEncryption(const RSAKey* key);

        FMOD_RESULT open(const char* filename);
        size_t write(const void* buffer, size_t size, size_t count);
        FMOD_RESULT close();

    private:
        FMOD_RESULT endEncryption();

        FILE* mFile;

        mpuint mKeyE;
        mpuint mKeyN;
        mpuint mCipher;
        mpuint mTempBlock;

        bool mEncrypt;
        unsigned char mBuffer[RSA_BLOCK_SIZE];
        unsigned int mBufferPos;
    };

    class RSAFileDecryptor
    {
    public:
        RSAFileDecryptor() : mDecrypt(false), mFile(0), mFilePos(0), mMessageSize(0), mBufferPos(0) {}
        ~RSAFileDecryptor();

        FMOD_RESULT init();
        FMOD_RESULT release();

        FMOD_RESULT beginDecryption(const RSAKey* key);

        FMOD_RESULT open(const char* filename);
        size_t read(void* buffer, size_t size, size_t count);
        FMOD_RESULT seek(unsigned int pos);
        unsigned int tell() { return mFilePos; }
        FMOD_RESULT close();

    private:
        FMOD_RESULT endDecryption();
        FMOD_RESULT readEncrypted(void* buffer, int totalsize);

        FILE* mFile;
        unsigned int mFilePos;

        mpuint mKeyD;
        mpuint mKeyN;
        mpuint mCipher;
        mpuint mOldCipher;
        mpuint mTempBlock;

        bool mDecrypt;
        unsigned char mBuffer[RSA_BLOCK_SIZE];
        int mMessageSize;
        unsigned int mBufferPos;
    };
}

#endif // !_RSAFILE_H
