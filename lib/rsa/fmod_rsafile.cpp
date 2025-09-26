#include "fmod_rsafile.h"
#include "fmod_memory.h"

#include <memory.h>
#include <stdlib.h>


#define RSA_FOOTER_SIZE 1
#define RSA_MIN_PAD_SIZE 1

#define RSA_NUM_WORDS (RSA_BLOCK_SIZE >> 1)
#define RSA_MAX_MESSAGE_SIZE (RSA_BLOCK_SIZE - RSA_FOOTER_SIZE - RSA_MIN_PAD_SIZE)

// TODO: Add error checking when calling EncryptDecrypt()

namespace FMOD
{

FMOD_INLINE FMOD_RESULT EncryptDecrypt(mpuint &result, const mpuint &source, const mpuint &e, const mpuint &n)
{
    mpuint::Power(source, e, n, result);

    return mpuint::getLastError();
}


void trimCipher(mpuint& cipher)
{
    cipher.value[RSA_NUM_WORDS - 1] &= 0x3FFF;
}


FMOD_RESULT RSAFileEncryptor::init()
{
    FMOD_RESULT result;

    if((result = mKeyE.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }
    if((result = mKeyN.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }
    if((result = mCipher.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }
    if((result = mTempBlock.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }

    return FMOD_OK;
}


FMOD_RESULT RSAFileEncryptor::release()
{
    FMOD_RESULT fmodresult = FMOD_OK;

    if(mFile)
    {
        fmodresult = close();
    }

    FMOD_Memory_Free(this);

    return fmodresult;
}


FMOD_RESULT RSAFileEncryptor::beginEncryption(const RSAKey* key)
{
    if(!mFile || mEncrypt)
    {
        return FMOD_ERR_INTERNAL;
    }

    mKeyE.read(key->e);
    mKeyN.read(key->n);
    mCipher.read(key->iv);

    mEncrypt = true;

    return FMOD_OK;
}


FMOD_RESULT RSAFileEncryptor::endEncryption()
{
    FMOD_RESULT fmodresult = FMOD_OK;

    if(!mEncrypt)
    {
        return FMOD_ERR_INTERNAL;
    }

    if(mBufferPos > 0)
    {
        // pad last block
        int messagesize = mBufferPos;
        int padlength = RSA_BLOCK_SIZE - RSA_FOOTER_SIZE - messagesize;
        while(padlength--)
        {
            mBuffer[mBufferPos] = (unsigned char)(rand() & 0xFF);
            ++mBufferPos;
        }

        // write footer
        mBuffer[mBufferPos] = (unsigned char)messagesize;

        // encrypt block with CBC
        mTempBlock.read(mBuffer);
        trimCipher(mCipher);
        mTempBlock ^= mCipher;
        EncryptDecrypt(mCipher, mTempBlock, mKeyE, mKeyN);

        // write to file
        fmodresult = mCipher.write(mFile);
    }

    mEncrypt = false;
    mBufferPos = 0;

    return fmodresult;
}


FMOD_RESULT RSAFileEncryptor::open(const char* filename)
{
    mFile = fopen(filename, "wb");

    return (mFile != 0) ? FMOD_OK : FMOD_ERR_FILE_NOTFOUND;
}


size_t RSAFileEncryptor::write(const void* buffer, size_t size, size_t count)
{
    if(!mFile || !buffer)
    {
        return 0;
    }

    if(mEncrypt)
    {
        int available = (mBufferPos != 0) ? RSA_MAX_MESSAGE_SIZE - mBufferPos : 0;
        int totalsize = (int)(size * count);

        const unsigned char* charbuffer = (unsigned char*)buffer;

        while(totalsize > 0)
        {
            int writesize;

            if(available == 0)
            {
                // start new block
                writesize = totalsize > RSA_MAX_MESSAGE_SIZE ? RSA_MAX_MESSAGE_SIZE : totalsize;
                available = RSA_MAX_MESSAGE_SIZE;
            }
            else
            {
                writesize = totalsize > available ? available : totalsize;
            }

            // write data
            memcpy(&mBuffer[mBufferPos], charbuffer, writesize);
            mBufferPos += writesize;
            charbuffer += writesize;

            available -= writesize;
            if(available == 0)
            {
                // pad block
                int padlength = RSA_MIN_PAD_SIZE;
                while(padlength--)
                {
                    mBuffer[mBufferPos] = (unsigned char)(rand() & 0xFF);
                    ++mBufferPos;
                }

                // write footer
                mBuffer[mBufferPos] = (unsigned char)RSA_MAX_MESSAGE_SIZE;

                // encrypt block with CBC
                mTempBlock.read(mBuffer);
                trimCipher(mCipher);
                mTempBlock ^= mCipher;
                EncryptDecrypt(mCipher, mTempBlock, mKeyE, mKeyN);

                // write to file
                if(mCipher.write(mFile) != FMOD_OK)
                {
                    return 0;
                }

                mBufferPos = 0;
            }

            totalsize -= writesize;
        }
        return count;
    }
    else
    {
        return fwrite(buffer, size, count, mFile);
    }
}


FMOD_RESULT RSAFileEncryptor::close()
{
    FMOD_RESULT fmodresult = FMOD_OK;

    if(mEncrypt)
    {
        fmodresult = endEncryption();
    }

    if(mFile)
    {
        fclose(mFile);
        mFile = 0;
    }

    return fmodresult;
}


RSAFileEncryptor::~RSAFileEncryptor()
{
    if(mFile)
    {
        close();
    }
}



FMOD_RESULT RSAFileDecryptor::init()
{
    FMOD_RESULT result;

    if((result = mKeyD.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }
    if((result = mKeyN.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }
    if((result = mCipher.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }
    if((result = mOldCipher.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }
    if((result = mTempBlock.init(RSA_NUM_WORDS)) != FMOD_OK)
    {
        return result;
    }

    return FMOD_OK;
}


FMOD_RESULT RSAFileDecryptor::release()
{
    FMOD_RESULT fmodresult = FMOD_OK;

    if(mFile)
    {
        fmodresult = close();
    }

    FMOD_Memory_Free(this);

    return fmodresult;
}


FMOD_RESULT RSAFileDecryptor::beginDecryption(const RSAKey* key)
{
    if(!mFile || mDecrypt)
    {
        return FMOD_ERR_INTERNAL;
    }

    mKeyD.read(key->e);
    mKeyN.read(key->n);
    mOldCipher.read(key->iv);

    mDecrypt = true;

    return FMOD_OK;
}


FMOD_RESULT RSAFileDecryptor::endDecryption()
{
    mDecrypt = false;

    return FMOD_OK;
}


FMOD_RESULT RSAFileDecryptor::open(const char* filename)
{
    mFile = fopen(filename, "rb");
    mFilePos = 0;

    return (mFile != 0) ? FMOD_OK : FMOD_ERR_FILE_NOTFOUND;
}


FMOD_RESULT RSAFileDecryptor::readEncrypted(void* buffer, int totalsize)
{
    FMOD_RESULT fmodresult;

    int available = (mMessageSize != 0) ? mMessageSize - mBufferPos : 0;
    unsigned char* charbuffer = (unsigned char*)buffer;

    while(totalsize > 0)
    {
        int readsize;

        if(available == 0)
        {
            // read new block
            if((fmodresult = mCipher.read(mFile)) != FMOD_OK)
            {
                return fmodresult;
            }

            // decrypt block with CBC
            EncryptDecrypt(mTempBlock, mCipher, mKeyD, mKeyN);
            trimCipher(mOldCipher);
            mTempBlock ^= mOldCipher;
            mOldCipher = mCipher;

            // store block
            mTempBlock.write(mBuffer);
            mMessageSize = (int)mBuffer[RSA_BLOCK_SIZE - 1];
            readsize = totalsize > mMessageSize ? mMessageSize : totalsize;
            available = mMessageSize;
        }
        else
        {
            readsize = totalsize > available ? available : totalsize;
        }

        // read data
        if(buffer)
        {
            memcpy(charbuffer, &mBuffer[mBufferPos], readsize);
            charbuffer += readsize;
        }
        mBufferPos += readsize;
        mFilePos += readsize;

        available -= readsize;
        if(available == 0)
        {
            mMessageSize = 0;
            mBufferPos = 0;
        }

        totalsize -= readsize;
    }

    return FMOD_OK;
}


size_t RSAFileDecryptor::read(void* buffer, size_t size, size_t count)
{
    if(!mFile)
    {
        return 0;
    }

    if(mDecrypt)
    {
        return (readEncrypted(buffer, (int)(size * count)) == FMOD_OK) ? count : 0;
    }
    else
    {
        size_t result = fread(buffer, size, count, mFile);
        mFilePos = ftell(mFile);
        return result;
    }
}


FMOD_RESULT RSAFileDecryptor::seek(unsigned int pos)
{
    if(!mFile)
    {
        return FMOD_ERR_INTERNAL;
    }

    if(mDecrypt)
    {
        if(pos < mFilePos)
        {
            return FMOD_ERR_INVALID_PARAM;
        }
        return readEncrypted(0, (int)(pos - mFilePos));
    }
    else
    {
        if(fseek(mFile, pos, SEEK_SET) == 0)
        {
            mFilePos = pos;
            return FMOD_OK;
        }
        return FMOD_ERR_FILE_COULDNOTSEEK;
    }
}


FMOD_RESULT RSAFileDecryptor::close()
{
    FMOD_RESULT fmodresult = FMOD_OK;

    if(mDecrypt)
    {
        fmodresult = endDecryption();
    }

    if(mFile)
    {
        fclose(mFile);
        mFile = 0;
    }

    return fmodresult;
}


RSAFileDecryptor::~RSAFileDecryptor()
{
    if(mFile)
    {
        close();
    }
}

}