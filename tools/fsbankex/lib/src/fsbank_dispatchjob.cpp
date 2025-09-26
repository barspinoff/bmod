#include "fsbank_dispatchjob.h"
#include "fsbank_cache.h"
#include "fsbank_decoder.h"
#include "fsbank_analyser.h"
#include "fsbank_encoder.h"
#include "fsbank_misc.h"
#include "fsbank_logmanager.h"
#include "fsbank_errors.h"
#include "fmod_autocleanup.h"
#include <string.h>

namespace FSBANK
{

DispatchJob::DispatchJob()
{
    mInitialised = false;
}


FSBANK_RESULT DispatchJob::init(SubSoundSource *subSoundSource)
{
    if (subSoundSource == NULL || subSoundSource->numFileNames == 0 || subSoundSource->fileNames == NULL)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_INVALID_PARAM);
    }

    mErrorResult    = FSBANK_OK;
    mSubSoundSource = subSoundSource;
    mRetryCount     = 0;
    mFinished       = false;
    mInitialised    = true;

    return FSBANK_OK;    
}


FSBANK_RESULT DispatchJob::release()
{
    FMOD_Memory_Free(this);
    return FSBANK_OK;
}


FSBANK_RESULT DispatchJob::execute()
{
    FSBANK_RESULT fbResult = FSBANK_OK;

    if (!mInitialised)
    {
        FSBANK_ERRCHECK(FSBANK_ERR_UNINITIALIZED);
    }

    fbResult = processJob();
    if (fbResult == FSBANK_OK)
    {
        LogManager::getInstance().logState(FSBANK_STATE_FINISHED);
    }
    else
    {
        LogManager::getInstance().logError(fbResult, "%s", FSBank_ErrorString(fbResult));
    }

    mErrorResult    = fbResult;
    mFinished       = true;

    return FSBANK_OK;
}


FSBANK_RESULT DispatchJob::processJob()
{
    FSBANK_RESULT   fbResult    = FSBANK_OK;
    CacheFile      *cacheFile   = NULL;
    Analyser       *analyser    = NULL;
    Encoder        *encoder     = NULL;
    RawSound       *rawSound    = NULL;
    FMOD::AutoRelease<CacheFile>    autoCacheFile;
    FMOD::AutoRelease<Analyser>     autoAnalyser;
    FMOD::AutoRelease<Encoder>      autoEncoder;
    FMOD::AutoRelease<RawSound>     autoRawSound;

    fbResult = CacheFile::aquireCache(mSubSoundSource, false, &cacheFile);
    autoCacheFile = cacheFile;
    FSBANK_ERRCHECK(fbResult);

    if (!cacheFile->isValid())
    {
        // Decode to raw sound...
        fbResult = Decoder::getInstance().decodeData(mSubSoundSource->fileNames, mSubSoundSource->numFileNames, &rawSound);
        autoRawSound = rawSound;
        FSBANK_ERRCHECK(fbResult);
        
        // Analyse raw sound...
        fbResult = Analyser::aquireAnalyser(&analyser);
        autoAnalyser = analyser;
        FSBANK_ERRCHECK(fbResult);

        fbResult = analyser->analyseData(rawSound, mSubSoundSource, cacheFile);
        FSBANK_ERRCHECK(fbResult);
        
        // Encode to cache...
        fbResult = Encoder::aquireEncoder(mSubSoundSource->format, &encoder);
        autoEncoder = encoder;
        FSBANK_ERRCHECK(fbResult);

        fbResult = encoder->encodeData(rawSound, mSubSoundSource, cacheFile);
        FSBANK_ERRCHECK(fbResult);

        fbResult = cacheFile->finalise();
        FSBANK_ERRCHECK(fbResult);
    }

    return FSBANK_OK;
}
    
    
FSBANK_RESULT DispatchJob::resetForRetry()
{
    mErrorResult    = FSBANK_OK;
    mFinished       = false;
    mRetryCount    += 1;
    
    return FSBANK_OK;
}

}; 
