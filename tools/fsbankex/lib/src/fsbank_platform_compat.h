#ifndef _FSBANK_PLATFORM_COMPAT_H
#define _FSBANK_PLATFORM_COMPAT_H

#include "fsbank.h"
#include "fmod_settings.h"

#ifdef PLATFORM_WINDOWS
    #define WIN32_LEAN_AND_MEAN     
    #include <windows.h>
    #include <mmreg.h>
    #include <direct.h>
#else
    #ifndef TRUE
        #define TRUE 1
    #endif

    #ifndef FALSE
        #define FALSE 0
    #endif

    #ifndef NULL
        #define NULL 0
    #endif

    #ifndef WAVE_FORMAT_PCM
        #define WAVE_FORMAT_PCM 1
    #endif

    #define min(a,b)        (((a)<(b))?(a):(b))
    #define MAKELONG(a, b)  ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
    #define LOWORD(l)       ((WORD)(l))
    #define HIWORD(l)       ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))
    #define _stat           stat
    #define _mkdir(x)       mkdir(x, S_IRWXU)

    typedef char			   CHAR;
    typedef unsigned int       UINT;
    typedef unsigned long long ULONGLONG;
    typedef unsigned short     WORD;
    typedef unsigned int       DWORD;  // Note: Don't use "unsigned long", Win x64 code expects DWORD to be 4 bytes
    typedef int                BOOL;
    typedef int                LONG;   // Note: Don't use "long", Win x64 code expects LONG to be 4 bytes
    typedef short              SHORT;
    typedef int                INT;
    typedef unsigned char      BYTE;
    typedef void              *LPVOID;
    typedef const void        *LPCVOID;
    typedef DWORD             *LPDWORD;
    typedef DWORD			  *PDWORD;
    typedef SHORT             *PSHORT;
    typedef INT               *LPINT;
    typedef BYTE              *LPBYTE;
    typedef BYTE			  *PBYTE;
    typedef float			  *PFLOAT;
    typedef const CHAR		  *LPCSTR;
    typedef void               VOID;

    typedef struct tWAVEFORMATEX
    {
        WORD    wFormatTag;         /* format type */
        WORD    nChannels;          /* number of channels (i.e. mono, stereo...) */
        DWORD   nSamplesPerSec;     /* sample rate */
        DWORD   nAvgBytesPerSec;    /* for buffer estimation */
        WORD    nBlockAlign;        /* block size of data */
        WORD    wBitsPerSample;     /* number of bits per sample of mono data */
        WORD    cbSize;             /* the count in bytes of the size of */
                                    /* extra information (after cbSize) */
    } WAVEFORMATEX, *LPWAVEFORMATEX;

    typedef struct ima_adpcmwaveformat_tag
    {
        WAVEFORMATEX    wfx;
        WORD            wSamplesPerBlock;
    } IMAADPCMWAVEFORMAT, *LPIMAADPCMWAVEFORMAT;
#endif  // PLATFORM_WINDOWS

namespace FSBANK
{
    FSBANK_RESULT openFile(const char *filePath, bool readOnly, bool unicode, void **fileHandle);
    FSBANK_RESULT makeDirectory(const char *path, bool unicode);
    FSBANK_RESULT getModifyTime(const char *path, unsigned int *time, bool unicode);
    FSBANK_RESULT convertToNativePath(char *path, bool unicode);
};

#endif  // _FSBANK_PLATFORM_COMPAT_H
