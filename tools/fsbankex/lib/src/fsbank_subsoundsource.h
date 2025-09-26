#ifndef _FSBANK_SUBSOUNDSOURCE_H
#define _FSBANK_SUBSOUNDSOURCE_H

namespace FSBANK
{
    struct SubSoundSource
    {
        FSBANK_FORMAT       format;
        FSBANK_BUILDFLAGS   buildFlags;
        FSBANK_SPEAKERMAP   speakerMap;
        unsigned int        subSoundIndex;
        const char* const  *fileNames;
        unsigned int        numFileNames;
        unsigned int        quality;
        float               desiredSampleRate;
        float               percentOptimizedRate;
    };
};

#endif // _FSBANK_SUBSOUNDSOURCE_H
