#ifndef _FSBANK_DECODER_H
#define _FSBANK_DECODER_H

#include "fsbank.h"
#include "fsbank_rawsound.h"
#include "fmod_autocleanup.h"
#include "fmod.hpp"

namespace FSBANK
{
    class Decoder
    {
      public:

        static Decoder             &getInstance() { return gDecoder; };

        FSBANK_RESULT               decodeData(const char* const *fileNames, unsigned int numFileNames, RawSound **rawSound);
        FSBANK_RESULT               init();
        FSBANK_RESULT               release();

      private:

        static const unsigned int   MAX_INTERLEAVE_SOUNDS = 16;
        
        Decoder();
        
        FSBANK_RESULT               openSourceFile(const char *srcFileName, bool useFileCallbacks, FMOD::Sound* &sound, FMOD::AutoRelease<FMOD::Sound> &autoSound);

        static Decoder              gDecoder;
        FMOD::System               *mSystem;
        bool                        mInitialised;
    };
};

#endif // _FSBANK_DECODER_H
