#ifndef _FSBANK_ANALYSER_H
#define _FSBANK_ANALYSER_H

#include "fsbank.h"
#include "fsbank_rawsound.h"
#include "fsbank_subsoundsource.h"
#include "fsbank_cache.h"

namespace FSBANK
{
    class Analyser
    {
      public:

        static FSBANK_RESULT    aquireAnalyser(Analyser **analyser);
        static FSBANK_RESULT    seekOptimisedSampleRate(const RawSound *rawSound, float minimumSNR, float *optimisedRate);

        FSBANK_RESULT           analyseData(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);
        FSBANK_RESULT           release();

      private:

        Analyser();
    };
};

#endif // _FSBANK_ANALYSER_H
