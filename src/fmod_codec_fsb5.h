#ifndef _FMOD_CODEC_FSB5_H
#define _FMOD_CODEC_FSB5_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_FSB5

#include "fmod_codec_fsb_base.h"

struct tremor_codec_setup_info;

namespace FMOD
{
    static const unsigned int FSB_SUBVERSION = 1;
    
    static const unsigned int FSB_BIGENDIANPCM   = 0x00000001;
    static const unsigned int FSB_NOTINTERLEAVED = 0x00000002;

    static const unsigned int FSB_MPEG_MP2_VERSION = 2 << 16;
    static const unsigned int FSB_MPEG_MP3_VERSION = 3 << 16;

    static const unsigned int FSB_VORBIS_VERSION = 1;
    
    static const unsigned int FSB_AT9_VERSION = 1;
	
	class CodecVorbis;
    class CodecAT9;
    class CodecXWMA;


    enum FSB_SPEAKERMAP
    {
        FSB_SPEAKERMAP_ALLMONO,
        FSB_SPEAKERMAP_ALLSTEREO,
        FSB_SPEAKERMAP_PROTOOLS,

        FSB_SPEAKERMAP_MAX,
        FSB_SPEAKERMAP_FORCEINT = 65536
    };

    enum FSB_METADATA
    {
        FSB_METADATA_LENGTH,
        FSB_METADATA_CHANNELS,
        FSB_METADATA_FREQUENCY,
        FSB_METADATA_LOOPPOINTS,
        FSB_METADATA_SYNCPOINTS,
        FSB_METADATA_SYNCPOINTSNONAMES,
        FSB_METADATA_XMASEEKTABLE,
        FSB_METADATA_GCADPCMCONTEXT,
        FSB_METADATA_SPEAKERMAP,
        FSB_METADATA_AT9CONFIGDATA,
        FSB_METADATA_XWMAFORMATDATA,
        FSB_METADATA_VORBISCODECSETUPDATA,
        FSB_METADATA_VORBISFORMATDATA,

        FSB_METADATA_MAX,
        FSB_METADATA_FORCEINT = 65536,
    };

#ifdef FMOD_SUPPORT_PRAGMAPACK
    #pragma pack(1)
#endif
    typedef struct  // Version 1
    {
        char                id[4];                  // 'FSB5'
        unsigned int        subVersion;             // Extended FSB version
        int                 numSubSounds;           // Number of subsounds in the file
        unsigned int        headerChunkSizeBytes;   // Size in bytes of all of the sub-sound headers including metadata
        unsigned int        namesChunkSizeBytes;    // Size in bytes of all the original source file names
        unsigned int        dataChunkSizeBytes;     // Size in bytes of compressed sample data
        FMOD_SOUND_FORMAT   dataFormat;             // Compression format
        unsigned int        dataFormatVersion;      // Version number of compression format
        unsigned int        mode;                   // Flags that apply to all subsounds in the FSB
        FMOD_UINT64         compatibilityHash;      // Truncated MD5 hash generated using only information which would break FEV/FSB combatibility
        FMOD_GUID           guid;                   // MD5 hash based unique identifier using all header information
    } FMOD_PACKED FSB5_HEADER;

    typedef struct  // Version 0 (deprecated 03/11/2011)
    {
        char                id[4];                  // 'FSB5'
        unsigned int        subVersion;             // Extended FSB version
        int                 numSubSounds;           // Number of subsounds in the file
        unsigned int        headerChunkSizeBytes;   // Size in bytes of all of the sub-sound headers including metadata
        unsigned int        namesChunkSizeBytes;    // Size in bytes of all the original source file names
        unsigned int        dataChunkSizeBytes;     // Size in bytes of compressed sample data
        FMOD_SOUND_FORMAT   dataFormat;             // Compression format
        unsigned int        dataFormatVersion;      // Version number of compression format
        unsigned int        mode;                   // Flags that apply to all subsounds in the FSB
        unsigned int        pad;                    // Padding, not used
        FMOD_UINT64         compatibilityHash;      // Truncated MD5 hash generated using only information which would break FEV/FSB combatibility
        FMOD_GUID           guid;                   // MD5 hash based unique identifier using all header information
    } FMOD_PACKED FSB5_HEADER_0;

    typedef struct
    {
        unsigned short  formatTag;
        unsigned short  blockAlign;
        unsigned int    avgBytesPerSecond;
        unsigned int    decodedBytesTableLength;
        unsigned int    decodedBytesTable[1];       // Array with decodedBytesTableLength elements
    } FMOD_PACKED FSB_XWMA_FORMAT;
#ifdef FMOD_SUPPORT_PRAGMAPACK
    #pragma pack()
#endif

    
    // Version 0
    typedef struct
    {
        unsigned char   version;
        unsigned char   shortBlockSize;     // log2 of short block size
        unsigned char   longBlockSize;      // log2 of long block size
        unsigned char   pad0;
        unsigned int    hash;               // hash of the data
        unsigned int    seekLength;         // length in bytes of seek table - directly following this structure
        unsigned int    dataLength;         // length in bytes of codec setup - follows seek table, may be zero if another
                                            // subsound in the FSB contains identical data
    } FSB_VORBIS_CODEC_SETUP;

    // Version 1
    typedef struct
    {
        unsigned int    hash;               // hash of the codec setup data
        unsigned int    seekLength;         // length in bytes of seek table - directly following this structure
    } FSB_VORBIS_CODEC_SETUP2;

    
    #if defined(FMOD_SUPPORT_ACPAT9) || defined(FMOD_SUPPORT_AT9)
    typedef struct
    {
        unsigned int superFrameSize;
        unsigned char configData[];
    } FSB_AT9_CODEC_SETUP;
    #endif
    
    
    // 64         34         7            5             1            0
    //    30bits     27bits     2bits        4bits         1bit
    // [--length--|--offset--|--channels--|--frequency--|--metadata--]
    typedef FMOD_UINT64 FSB_SUBSOUND_HEADER;

    static const unsigned int FSB_SUBSOUND_LENGTH_SHIFT     = 34;
    static const unsigned int FSB_SUBSOUND_OFFSET_SHIFT     = 7;
    static const unsigned int FSB_SUBSOUND_CHANNELS_SHIFT   = 5;
    static const unsigned int FSB_SUBSOUND_FREQUENCY_SHIFT  = 1;
    static const unsigned int FSB_SUBSOUND_METADATA_SHIFT   = 0;

    static const unsigned int FSB_SUBSOUND_LENGTH_MASK      = 0x3FFFFFFF;
    static const unsigned int FSB_SUBSOUND_OFFSET_MASK      = 0x07FFFFFF;
    static const unsigned int FSB_SUBSOUND_CHANNELS_MASK    = 0x00000003;
    static const unsigned int FSB_SUBSOUND_FREQUENCY_MASK   = 0x0000000F;
    static const unsigned int FSB_SUBSOUND_METADATA_MASK    = 0x00000001;

    // 32     25         1            0
    //    7bits  24bits     1bit
    // [--id--|--length--|--metadata--]
    typedef unsigned int FSB_METADATA_HEADER;

    static const unsigned int FSB_METADATA_ID_SHIFT         = 25;
    static const unsigned int FSB_METADATA_LENGTH_SHIFT     = 1;
    static const unsigned int FSB_METADATA_METADATA_SHIFT   = 0;

    static const unsigned int FSB_METADATA_ID_MASK          = 0x0000007F;
    static const unsigned int FSB_METADATA_LENGTH_MASK      = 0x00FFFFFF;
    static const unsigned int FSB_METADATA_METADATA_MASK    = 0x00000001;

    #define FMOD_FSB5_USEHEADERCACHE
    
#ifdef FMOD_FSB5_USEHEADERCACHE
    class CodecFSB5Cache : public LinkedListNode
    {
    public:
        FSB5_HEADER                    mHeader;             /* These should be a GUID that is stored with the FSB. */
        FSB_SUBSOUND_HEADER          **mShdr;               /* array of sample header pointers */
        char                          *mShdrData;           /* Pointer to data block */
        char                          *mNamesChunk;         /* pointer to name chunk */
        int                            mShareCount;
        bool                           mStillLoading;
    };
#endif
    
    class CodecFSB5 : public CodecFSBBase
    {        
        friend class ChannelSoftware;
        friend class DSPCodec;

        DECLARE_MEMORYTRACKER_NONVIRTUAL

      private:

        FSB5_HEADER                    mHeader;
        FSB_SUBSOUND_HEADER          **mShdr;
        FSB_SUBSOUND_HEADER           *mLastHeader;

        int                            mCurrentIndex;      /* current FSB index */
#ifdef FMOD_FSB5_USEHEADERCACHE
        CodecFSB5Cache                *mCacheEntry;
#endif
   
        char                         **mSyncPointData;
        char                          *mNamesChunk;
        char                          *mShdrBlock;

        int                            mChannels;
        FMOD_MODE                      mUserMode;

        unsigned int                  *mInclusionList;
        #if defined(FMOD_SUPPORT_AT9) || defined(FMOD_SUPPORT_ACPAT9)
        CodecAT9                      *mAT9;
        #endif
        #ifdef FMOD_SUPPORT_XWMA
        CodecXWMA                     *mXWMA;
        #endif
        #ifdef FMOD_SUPPORT_FSB_VORBIS
        CodecVorbis                   *mVorbis;

        #endif

        FMOD_RESULT openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
        FMOD_RESULT closeInternal();
        FMOD_RESULT readInternal(void *buffer, unsigned int size, unsigned int *read);
        FMOD_RESULT setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype);
        FMOD_RESULT getPositionInternal(unsigned int *position, FMOD_TIMEUNIT postype);
        FMOD_RESULT soundcreateInternal(int subsound, FMOD_SOUND *sound);
        FMOD_RESULT getWaveFormatInternal(int index, FMOD_CODEC_WAVEFORMAT *waveformat, bool called_from_openinternal = false);
        FMOD_RESULT resetInternal();
        FMOD_RESULT canPointInternal();
        FMOD_RESULT getNumSyncPoints(int subsound, int *numsyncpoints);
        FMOD_RESULT getSyncPointData(int subsound, int index, char **name, int *offset);
        FMOD_UINT64 getHashInternal () { return mHeader.compatibilityHash; }
        FMOD_RESULT getContextInternal(int subsound, void **context, unsigned int *contextLength = NULL);
        FMOD_RESULT headerReadCheck();

      public:

        static FMOD_RESULT F_CALLBACK openCallback(FMOD_CODEC_STATE *codec, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
        static FMOD_RESULT F_CALLBACK closeCallback(FMOD_CODEC_STATE *codec);
        static FMOD_RESULT F_CALLBACK readCallback(FMOD_CODEC_STATE *codec, void *buffer, unsigned int sizebytes, unsigned int *bytesread);
        static FMOD_RESULT F_CALLBACK setPositionCallback(FMOD_CODEC_STATE *codec, int subsound, unsigned int position, FMOD_TIMEUNIT postype);
        static FMOD_RESULT F_CALLBACK getPositionCallback(FMOD_CODEC_STATE *codec, unsigned int *position, FMOD_TIMEUNIT postype);
        static FMOD_RESULT F_CALLBACK soundcreateCallback(FMOD_CODEC_STATE *codec, int subsound, FMOD_SOUND *sound);
        static FMOD_RESULT F_CALLBACK getWaveFormatCallback(FMOD_CODEC_STATE *codec_state, int index, FMOD_CODEC_WAVEFORMAT *waveformat);
        static FMOD_RESULT F_CALLBACK resetCallback(FMOD_CODEC_STATE *codec_state);
        static FMOD_RESULT F_CALLBACK canPointCallback(FMOD_CODEC_STATE *codec_state);
#ifdef FMOD_SUPPORT_MEMORYTRACKER
        static FMOD_RESULT F_CALLBACK getMemoryUsedCallback(FMOD_CODEC_STATE *codec, MemoryTracker *tracker);
#endif
        static FMOD_UINT64 F_CALLBACK getHashCallback(FMOD_CODEC_STATE *codec);
        static FMOD_RESULT F_CALLBACK getContextCallback(FMOD_CODEC_STATE *codec, int subsound, void **context, unsigned int *contextLength);

        static FMOD_CODEC_DESCRIPTION_EX *getDescriptionEx();        

#ifdef FMOD_FSB5_USEHEADERCACHE
        static CodecFSB5Cache gCacheHead;
#endif
    };
}

#endif  /* FMOD_SUPPORT_FSB */

#endif

