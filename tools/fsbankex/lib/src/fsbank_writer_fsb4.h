#ifndef _FSBANK_WRITER_FSB4_H
#define _FSBANK_WRITER_FSB4_H

#include "fsbank_cache.h"
#include "fsbank_md5hash.h"
#include "fsbank_subsoundsource.h"
#include "fsbank_writer.h"
#include "fmod_codec_fsb.h"

namespace FSBANK
{
    class WriterFSB4 : public Writer
    {
      private:

        static const unsigned int DEFAULT_VOLUME            = 255;
        static const unsigned int DEFAULT_VOLUME_VARIATION  = 0;
        static const unsigned int DEFAULT_PAN               = 128;
        static const unsigned int DEFAULT_PAN_VARIATION     = 0;
        static const unsigned int DEFAULT_PRIORITY          = 128;
        static const unsigned int DEFAULT_MIN_DISTANCE      = 1;
        static const unsigned int DEFAULT_MAX_DISTANCE      = 10000;
        static const unsigned int MAX_NUM_CHANNELS          = 16;

        struct FSB_HEADER
        {
            char            id[4];                  // 'FSB4'
            int             numSubSounds;           // Number of sub-sounds in the file
            unsigned int    headerChunkSizeBytes;   // Size in bytes of all of the sub-sound headers including extended information
            unsigned int    dataChunkSizeBytes;     // Size in bytes of compressed sample data
            unsigned int    subVersion;             // Extended FSB version
            unsigned int    mode;                   // Flags that apply to all sub-sounds in the FSB
            FMOD_UINT64     compatibilityHash;      // Trunacted MD5 hash generated using only information which would break FEV/FSB combatibility
            FMOD_GUID       guid;                   // MD5 hash based unique identifier using all header information
        };

        typedef struct SUBSOUND_HEADER
        {
            unsigned short  headerSize16bit;        // Size of the header
            char            name[FMOD_FSB_NAMELEN]; // Name from source file (potentially truncated)
            unsigned int    lengthSamples;          // Length in samples of associated data chunk
            unsigned int    lengthBytes;            // Length in bytes of associated data chunk
            unsigned int    loopStart;              // Sample offset of loop start
            unsigned int    loopEnd;                // Sample offset of loop end
            unsigned int    mode;                   // Flags
            int             defaultFrequency;       // Sample rate
            unsigned short  defaultVolume;          // (Deprecated)
            short           defaultPan;             // (Deprecated)
            unsigned short  defaultPriority;        // (Deprecated)
            unsigned short  numChannels;            // Number of channels
	        float           minDistance;            // (Deprecated)
	        float           maxDistance;            // (Deprecated)
            unsigned int    headerSize32bit;        // Size of header (used when headerSize16bit == 65535) [replaces old variationFrequency]
            unsigned short  variationVolume;        // (Deprecated)
            short           variationPan;           // (Deprecated)
        } SUBSOUND_HEADER;

        typedef struct SUBSOUND_HEADER_BASIC
        {
            unsigned int    length;                 // Length in samples
            unsigned int    lengthBytes;            // Length in bytes
        } SUBSOUND_HEADER_BASIC;
    
      public:

        FSBANK_RESULT           init();
        FSBANK_RESULT           release();
        FSBANK_RESULT           execute(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, const char *encryptKey, const char *outputFileName);
        static FSBANK_RESULT    generateCompatibilityHash(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, FMOD_UINT64 *hash, bool unicode);

      private:

        FSBANK_RESULT           validateSubSounds();
        FSBANK_RESULT           writeSubSoundHeaderBlock(bool unicode);
        FSBANK_RESULT           writeSubSoundHeaderData(CacheFile *cacheFile, bool writeSeekTable, bool writeSyncPoints, bool isFirstSubSound);
        FSBANK_RESULT           writeSubSoundBasicHeader(CacheFile *cacheFile);
        FSBANK_RESULT           writeSubSoundFullHeader(const SubSoundSource *subSoundSource, CacheFile *cacheFile, unsigned int headerSize, bool unicode);
        FSBANK_RESULT           writeAudioDataBlock();
        FSBANK_RESULT           writeFSBHeader(bool unicode);
        FSBANK_RESULT           alignWritePosition(File *fsbFile, unsigned int *bytesWritten);
        unsigned int            fetchFormatModeBits(const CacheFile *cacheFile);
        unsigned int            fetchSyncPointModeBits(CacheFile *cacheFile);
        unsigned int            fetchSpeakerMapModeBits(FSBANK_SPEAKERMAP speakerMap);
        FSBANK_RESULT           createIncludeHeader(const char *outputFileName, bool unicode);

        File                   *mFSBFile;
        unsigned int            mHeaderChunkSize;
        unsigned int            mDataChunkSize;
        const SubSoundSource   *mSubSoundSources;
        unsigned int            mNumSubSoundSources;
        bool                    mIsBigEndian;
        bool                    mDontInterleave;
        bool                    mUseBasicHeaders;
        bool                    mUseEncryption;
        bool                    mCreateIncludeHeader;
        MD5Hash                 mGUIDHash;
    };
};

#endif  // _FSBANK_WRITER_FSB4_H
