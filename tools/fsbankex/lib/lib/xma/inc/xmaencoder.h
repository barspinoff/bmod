/*++

Copyright (C) Microsoft Corporation.  All rights reserved.

Module Name:

    XMAEncoder.h

Abstract:

    XMA encoder public interfaces, functions and data types

--*/

#ifndef _XMAENCODER_H_
#define _XMAENCODER_H_

#if defined (_MSC_VER) && (_MSC_VER >= 1020)
#   pragma once
#endif // #if defined (_MSC_VER) && (_MSC_VER >= 1020)

//------------------------------------------------------------------------------
// Include
//------------------------------------------------------------------------------

#ifdef WIN32
  #include <basetyps.h>   // For COM interface macros
  #include <unknwn.h>     // For IUnknown
  #include <mmreg.h>      // For WAVEFORMATEXTENSIBLE
#else
  #include "wincompat.h"
#endif

//------------------------------------------------------------------------------
// Flags
//------------------------------------------------------------------------------

#define XMAENCODER_LOOP          0x00000001
#define XMAENCODER_NOFILTER      0x00000002
#define XMAENCODER_DECODEFROMXMA 0x00000004 // Not supported for in-memory encoder

#define XMAENCODER_MASK          0x00000007

//------------------------------------------------------------------------------
// Speaker assignments
//------------------------------------------------------------------------------

#define XMA_SPEAKER_LEFT            0x01
#define XMA_SPEAKER_RIGHT           0x02
#define XMA_SPEAKER_CENTER          0x04
#define XMA_SPEAKER_LFE             0x08
#define XMA_SPEAKER_LEFT_SURROUND   0x10
#define XMA_SPEAKER_RIGHT_SURROUND  0x20
#define XMA_SPEAKER_LEFT_BACK       0x40
#define XMA_SPEAKER_RIGHT_BACK      0x80

//------------------------------------------------------------------------------
// Other defines
//------------------------------------------------------------------------------

#define XMA_MAXINPUTCHANNELCOUNT    2

#define XMA_MAXLOOPCOUNT            255
#define XMA_INFINITELOOPCOUNT       XMA_MAXLOOPCOUNT

#ifndef WAVE_FORMAT_XMA
#define  WAVE_FORMAT_XMA 0x0165

//
//  New wave format development should be based on the
//  WAVEFORMATEXTENSIBLE structure. WAVEFORMATEXTENSIBLE allows you to
//  avoid having to register a new format tag with Microsoft. Simply
//  define a new GUID value for the WAVEFORMATEXTENSIBLE.SubFormat field
//  and use WAVE_FORMAT_EXTENSIBLE in the
//  WAVEFORMATEXTENSIBLE.Format.wFormatTag field.
//
#if !defined(_WAVEFORMATEXTENSIBLE_) && !defined(__MINGW32__)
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

typedef struct XMASTREAMFORMAT
{
    DWORD   PsuedoBytesPerSec;  // Used by encoder
    DWORD   SampleRate;         // Sample rate for the stream.
    DWORD   LoopStart;          // Loop start offset (in bits).
    DWORD   LoopEnd;            // Loop end offset (in bits).

    // Format for SubframeData: eeee ssss.
    // e: Subframe number of loop end point [0,3].
    // s: Number of subframes to skip before decoding and outputting at the loop start point [1,4].

    BYTE    SubframeData;       // Data for decoding subframes.  See above.
    BYTE    Channels;           // Number of channels in the stream (1 or 2).
    WORD    ChannelMask;        // Channel assignments for the channels in the stream (same as
                                // lower 16 bits of dwChannelMask in WAVEFORMATEXTENSIBLE).
} XMASTREAMFORMAT, *PXMASTREAMFORMAT, *NPXMASTREAMFORMAT, *LPXMASTREAMFORMAT;
typedef const XMASTREAMFORMAT *LPCXMASTREAMFORMAT;

typedef struct XMAWAVEFORMAT
{
    WORD            FormatTag;     // Audio format type (always WAVE_FORMAT_XMA).
    WORD            BitsPerSample; // Bit depth (currently required to be 16).
    WORD            EncodeOptions; // Options for XMA encoder/decoder.
    WORD            LargestSkip;   // Largest skip used in interleaving streams.
    WORD            NumStreams;    // Number of interleaved audio streams.
    BYTE            LoopCount;     // Number of loop repetitions (255 == infinite).
    BYTE            Version;       // Version of the encoder that generated this.
    XMASTREAMFORMAT XmaStreams[1]; // Format info for each stream (can grow based on wNumStreams).
} XMAWAVEFORMAT, *PXMAWAVEFORMAT, *NPXMAWAVEFORMAT, *LPXMAWAVEFORMAT;
typedef XMAWAVEFORMAT *LPCXMAWAVEFORMAT;

// Additional information for file versions 3 and above:

typedef struct XMA2STREAMFORMAT
{
    BYTE        Channels;           // Number of channels in the stream (1 or 2)
    BYTE        RESERVED;
    WORD        ChannelMask;        // Channel assignments for the channels in the stream (same as
                                    // lower 16 bits of dwChannelMask in WAVEFORMATEXTENSIBLE).
                                    // Stored with big-endian byte ordering.
} XMA2STREAMFORMAT, *LPXMA2STREAMFORMAT;
typedef const XMA2STREAMFORMAT * LPCXMA2STREAMFORMAT;

// RIFF chunk ID is "XMA2"
// Data values are stored with big-endian byte ordering
typedef struct XMA2WAVEFORMAT
{
    BYTE        Version;
    BYTE        NumStreams;
    BYTE        RESERVED;

    BYTE        LoopCount;          // Loop count, 255 == infinite
    DWORD       LoopBegin;          // Loop begin point, in samples
    DWORD       LoopEnd;            // Loop end point, in samples

    DWORD       SampleRate;

    DWORD       BlockSizeInBytes;   // Size of the blocks that were encoded
    DWORD       SamplesEncoded;     // Total number of samples in the XMA file.
    DWORD       SamplesInSource;    // The number of samples in the file used to generate the XMA
    DWORD       BlockCount;         // The number of encoded blocks in the file (also the number of elements in the seek table)

    XMA2STREAMFORMAT    Streams[1]; // Format info for each stream (can grow based on NumStreams)

} XMA2WAVEFORMAT, *LPXMA2WAVEFORMAT;
typedef const XMA2WAVEFORMAT *LPCXMA2WAVEFORMAT;

#endif // #ifndef WAVE_FORMAT_XMA


//------------------------------------------------------------------------------
// Encoder parameters
//------------------------------------------------------------------------------

typedef struct XMAENCODERSTREAM
{
    WAVEFORMATEXTENSIBLE Format;
    LPCVOID              pBuffer;
    DWORD                BufferSize;
    DWORD                LoopStart;
    DWORD                LoopLength;
    BYTE                 SpeakerAssignment[XMA_MAXINPUTCHANNELCOUNT];
} XMAENCODERSTREAM, *LPXMAENCODERSTREAM;
typedef const XMAENCODERSTREAM* LPCXMAENCODERSTREAM;

//------------------------------------------------------------------------------
// XMA Encoder Functions
//------------------------------------------------------------------------------

STDAPI XMAInMemoryEncoder(DWORD InputStreamCount, 
                          const XMAENCODERSTREAM* pStreams, 
                          DWORD Compression, 
                          DWORD Flags, 
                          VOID** ppEncodedBuffer, 
                          DWORD* pEncodedBufferSize, 
                          XMAWAVEFORMAT** ppEncodedBufferFormat, 
                          DWORD* pEncodedBufferFormatSize,
                          DWORD** ppSeekTable,
                          DWORD* pSeekTableSize);

STDAPI XMA2InMemoryEncoder(DWORD InputStreamCount, 
                          const XMAENCODERSTREAM* pStreams, 
                          DWORD Compression, 
                          DWORD Flags, 
                          DWORD BlockSizeInKbytes, // Cannot be zero
                          VOID** ppEncodedBuffer, 
                          DWORD* pEncodedBufferSize, 
                          XMA2WAVEFORMAT** ppEncodedBufferFormat, 
                          DWORD* pEncodedBufferFormatSize,
                          DWORD** ppSeekTable,
                          DWORD* pSeekTableSize);

#endif // #ifndef _XMAENCODER_H_


