#ifndef _FSBANK_DSP_CONVERT_H
#define _FSBANK_DSP_CONVERT_H

#include "fsbank_misc.h"
#include "fmod_types.h"

namespace FSBANK
{
    class DSPConvert
    {
      public:
        
        DSPConvert();

        FSBANK_RESULT       init(FMOD_SOUND_FORMAT srcFormat, FMOD_SOUND_FORMAT destFormat, unsigned int numChannels);
        FSBANK_RESULT       execute(const void *srcData, void *destData, unsigned int lengthSamples);

    private:

        FMOD_SOUND_FORMAT   mSrcFormat;
        FMOD_SOUND_FORMAT   mDestFormat;
        unsigned int        mNumChannels;
        bool                mInitialised;

        FMOD_INLINE void    floatToInt(int &_i, float _f);
        FMOD_RESULT         convert(void *outbuffer, void *inbuffer, FMOD_SOUND_FORMAT outformat, FMOD_SOUND_FORMAT informat, unsigned int length, int destchannelstep, int srcchannelstep, float volume);
    };
};

#endif // _FSBANK_DSP_CONVERT_H
