#ifndef _FSBANK_WRITER_H
#define _FSBANK_WRITER_H

#include "fmod_types.h"

namespace FSBANK
{
    class Writer
    {
      public:

        virtual FSBANK_RESULT init() = 0;
        virtual FSBANK_RESULT release() = 0;
        virtual FSBANK_RESULT execute(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, const char *encryptKey, const char *outputFileName) = 0;
    };
};

#endif  // _FSBANK_WRITER_H
