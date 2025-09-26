#ifndef _FSBANK_MISC_H
#define _FSBANK_MISC_H

#include "fsbank.h"
#include "fmod.h"

#ifdef FMOD_DEBUG
#   include "fmod_errors.h"
#   include "fsbank_errors.h"
#   define FMOD_ERROR_TRACE     debugOutputTrace("%s(%d) : FMOD error (%d) : %s\n", __FILE__, __LINE__, _result, FMOD_ErrorString(_result));
#   define FSBANK_ERROR_TRACE   debugOutputTrace("%s(%d) : FSBank error (%d) : %s\n", __FILE__, __LINE__, _result, FSBank_ErrorString(_result));
#else
#   define FMOD_ERROR_TRACE
#   define FSBANK_ERROR_TRACE
#endif

#define FMOD_ERRCHECK(expr)             \
    {                                   \
        FMOD_RESULT _result = (expr);   \
        if (_result != FMOD_OK)         \
        {                               \
            FMOD_ERROR_TRACE;           \
            return FSBANK_ERR_FMOD;     \
        }                               \
    }

#define FSBANK_ERRCHECK(expr)           \
    {                                   \
        FSBANK_RESULT _result = (expr); \
        if (_result != FSBANK_OK)       \
        {                               \
            FSBANK_ERROR_TRACE;         \
            return _result;             \
        }                               \
    }

namespace FSBANK
{
    FSBANK_RESULT extractBaseName(const char *srcName, char *destName, unsigned int destNameLength, bool unicode);
    FSBANK_RESULT extractMergedBaseName(const char * const *srcNames, unsigned int srcNamesCount, char *destName, unsigned int destNameLength, bool unicode);
    FSBANK_RESULT createHexHashString(const char * const *srcNames, unsigned int srcNamesCount, char *destName, unsigned int destNameLength, bool unicode);    
    FSBANK_RESULT debugOutputTrace(const char *format, ...);
    const char *soundFormatToString(FMOD_SOUND_FORMAT format);
};

#endif // _FSBANK_MISC_H
