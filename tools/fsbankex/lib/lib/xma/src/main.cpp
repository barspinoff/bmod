#include <windows.h>


//
//  New wave format development should be based on the
//  WAVEFORMATEXTENSIBLE structure. WAVEFORMATEXTENSIBLE allows you to
//  avoid having to register a new format tag with Microsoft. Simply
//  define a new GUID value for the WAVEFORMATEXTENSIBLE.SubFormat field
//  and use WAVE_FORMAT_EXTENSIBLE in the
//  WAVEFORMATEXTENSIBLE.Format.wFormatTag field.
//
#ifndef _WAVEFORMATEXTENSIBLE_
#define _WAVEFORMATEXTENSIBLE_
typedef struct {
    WAVEFORMATEX    Format;
    union {
        WORD wValidBitsPerSample;       /* bits of precision  */
        WORD wSamplesPerBlock;          /* valid if wBitsPerSample==0 */
        WORD wReserved;                 /* If neither applies, set to zero. */
    } Samples;
    DWORD           dwChannelMask;      /* which channels are */
                                        /* present in stream  */
    GUID            SubFormat;
} WAVEFORMATEXTENSIBLE, *PWAVEFORMATEXTENSIBLE;
#endif // !_WAVEFORMATEXTENSIBLE_

#define XMA_ENABLE_OLD_FORMATS

#include "xmaencoder.h"

extern "C"
{
HRESULT __declspec(dllexport) FMOD_XMA2InMemoryEncoder(DWORD InputStreamCount, 
                          const XMAENCODERSTREAM* pStreams, 
                          DWORD Compression, 
                          DWORD Flags, 
                          DWORD BlockSizeInKbytes, // Cannot be zero
                          VOID** ppEncodedBuffer, 
                          DWORD* pEncodedBufferSize, 
                          XMA2WAVEFORMAT** ppEncodedBufferFormat, 
                          DWORD* pEncodedBufferFormatSize,
                          DWORD** ppSeekTable,
                          DWORD* pSeekTableSize)
{
    return XMA2InMemoryEncoder(InputStreamCount, pStreams, Compression, Flags, BlockSizeInKbytes, ppEncodedBuffer, pEncodedBufferSize, ppEncodedBufferFormat, pEncodedBufferFormatSize, ppSeekTable, pSeekTableSize);
}

void __declspec(dllexport) FMOD_XMA2Free(void *buff)
{
    free(buff);
}


}