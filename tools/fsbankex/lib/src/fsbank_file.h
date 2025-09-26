#ifndef _FSBANK_FILE
#define _FSBANK_FILE

#include "fsbank.h"

#define SEEK_CUR 1
#define SEEK_END 2
#define SEEK_SET 0

namespace FSBANK
{
    class File
    {
      public:

        static FSBANK_RESULT    createFile(const char *filePath, bool readOnly, bool unicode, File **file);

        FSBANK_RESULT           release();
        FSBANK_RESULT           getLength(unsigned int *length);
        FSBANK_RESULT           encryptAll(const char *key);

        virtual FSBANK_RESULT   read(void *data, unsigned int length) = 0;
        virtual FSBANK_RESULT   write(const void *data, unsigned int length) = 0;
        virtual FSBANK_RESULT   seek(int offset, int origin = SEEK_SET) = 0;
        virtual FSBANK_RESULT   tell(unsigned int *position) = 0;

      protected:

        File();

        virtual FSBANK_RESULT   open(const char *filePath, bool readOnly, bool unicode) = 0;
        virtual FSBANK_RESULT   close() = 0;
    };
};

#endif  // _FSBANK_FILE
