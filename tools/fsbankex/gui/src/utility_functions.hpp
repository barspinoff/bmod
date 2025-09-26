#ifndef UTILITY_FUNCTIONS_HPP
#define UTILITY_FUNCTIONS_HPP

#include "fsbank.h"
#include "fmod.h" //for FMOD_SOUND_FORMAT


#ifdef PURE
# error preprocessor PURE already defined!
#endif
#define PURE =0

#include <QString>



/*
    COMPILE_TIME_ASSERT, used to produce compile errors for assertions which can be
    resolved at compile time. All compile time assertions must be defined inside a
    function because the implmentation uses a switch statement.
    
    In VS2005 this will produce "error C2196: case value '0' already used" when
    'cond' is resolved to zero (false).
*/
#define COMPILE_TIME_ASSERT(cond) switch(0){case 0:case cond:;}
    
/*
    Q_CONNECT, wrap connect calls in a Q_ASSERT so that it is known when a connect
    operation fails.
*/
#define Q_CONNECT(obj1, signal, obj2, slot)                     \
        do{                                                     \
            bool connected = connect(obj1, signal, obj2, slot); \
            Q_ASSERT(connected);                                \
        }while(false)

#define Q_DISCONNECT(obj1, signal, obj2, slot)                          \
        do{                                                             \
            bool disconnected = disconnect(obj1, signal, obj2, slot);   \
            Q_ASSERT(disconnected);                                     \
        }while(false)


#define BREAK_ON_FALSE 0

#if BREAK_ON_FALSE
# define CHECK_BOOL( cond )  if(cond);else { Q_ASSERT(false); return false; }
#else
# define CHECK_BOOL( cond )  if(cond);else {                  return false; }
#endif


namespace FSBANK
{    
    typedef enum FSBANK_FORMATTYPE
    {
        FSBANK_FORMATTYPE_BITRATE,
        FSBANK_FORMATTYPE_SAMPLERATE,
        FSBANK_FORMATTYPE_QUALITY,

        FSBANK_FORMATTYPE_MAX
    }FSBANK_FORMATTYPE;

    inline int roundNearest(float value) { return static_cast<int>(value + 0.5f); }


    /*
        enum/string conversions
    */
    const char*        fileFormatToString(FMOD_SOUND_FORMAT format);

    FSBANK_FORMAT      stringToFormat(const QString& str, bool *success = 0);
    const char*        formatToString(FSBANK_FORMAT format);
    FSBANK_FORMATTYPE  getFormatType(FSBANK_FORMAT format);

    FSBANK_BUILDFLAGS  stringToBuildFlag(const QString& str);
    char*              buildFlagToString(FSBANK_BUILDFLAGS flag);

    FSBANK_SPEAKERMAP  stringToModeFlag(const QString& str);
    char*              modeFlagToString(FSBANK_SPEAKERMAP map);



} //FSBANK

#endif //UTILITY_FUNCTIONS_HPP