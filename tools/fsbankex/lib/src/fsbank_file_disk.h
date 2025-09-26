#ifndef _FSBANK_FILE_DISK
#define _FSBANK_FILE_DISK

#include "fsbank_file.h"

namespace FSBANK
{
    class FileDisk : public File
    {
        friend class File;

      public:

        FSBANK_RESULT   read(void *data, unsigned int length);
        FSBANK_RESULT   write(const void *data, unsigned int length);
        FSBANK_RESULT   seek(int offset, int origin = SEEK_SET);
        FSBANK_RESULT   tell(unsigned int *position);

      private:

        FileDisk();

        FSBANK_RESULT   open(const char *filePath, bool readOnly, bool unicode);
        FSBANK_RESULT   close();

        void           *mFileHandle;
    };
};

#endif  // _FSBANK_FILE_DISK
