#ifndef _FSBANK_WRITER_FSB5_H
#define _FSBANK_WRITER_FSB5_H

#include "fsbank_cache.h"
#include "fsbank_md5hash.h"
#include "fsbank_subsoundsource.h"
#include "fsbank_writer.h"
#include "fmod_codec_fsb5.h"

namespace FSBANK
{
    class WriterFSB5 : public Writer
    {
      private:

        static const unsigned int MAX_NUM_CHANNELS  = 16;
        static const unsigned int SAMPLE_DATA_ALIGN = 32;
    
      public:

        // Static functionality is shared with the tool...
        static FSBANK_RESULT generateCompatibilityHash(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, FMOD_UINT64 *hash, bool unicode);

        FSBANK_RESULT init();
        FSBANK_RESULT release();
        FSBANK_RESULT execute(const SubSoundSource *subSoundSources, unsigned int numSubSoundSources, const char *encryptKey, const char *outputFileName);

      private:
       
        FSBANK_RESULT writeFSBHeader(FMOD_SOUND_FORMAT dataFormat, unsigned int dataFormatVersion, unsigned int headerChunkSize, unsigned int namesChunkSize, unsigned int dataChunkSize, bool unicode);
        FSBANK_RESULT writeSubSoundBlock(unsigned int *bytesWritten);
        FSBANK_RESULT writeSubSoundHeader(CacheFile *cacheFile, unsigned int dataOffset, bool hasMetadata, unsigned int *bytesWritten);
        FSBANK_RESULT writeSubSoundMetadataHeader(FMOD::FSB_METADATA id, unsigned int length, bool hasMetadata, unsigned int *bytesWritten);
        FSBANK_RESULT writeSubSoundMetadata(CacheFile *cacheFile, unsigned int subSoundIndex, const bool requiredMetadata[FMOD::FSB_METADATA_MAX], unsigned int *bytesWritten);
        FSBANK_RESULT writeNamesBlock(unsigned int *bytesWritten, bool unicode);
        FSBANK_RESULT writeAudioDataBlock(unsigned int *bytesWritten);
        FSBANK_RESULT writeIncludeHeader(const char *outputFileName, bool unicode);
        FSBANK_RESULT validateSubSounds(FMOD_SOUND_FORMAT *dataFormat, unsigned int *dataFormatVersion);
        FSBANK_RESULT determineRequiredMetadata(CacheFile *cacheFile, unsigned int subSoundIndex, bool requiredMetadata[FMOD::FSB_METADATA_MAX]);
        FSBANK_RESULT alignWritePosition(File *fsbFile, unsigned int *bytesWritten);
        FSBANK_RESULT fetchFormat(CacheFile *cacheFile, FMOD_SOUND_FORMAT *format, unsigned int *version);
        FSBANK_RESULT fetchSpeakerMap(FSBANK_SPEAKERMAP fsbankSpeakerMap, FMOD::FSB_SPEAKERMAP *fsbSpeakerMap);
        FSBANK_RESULT channelsToBits(unsigned int channels, unsigned int *bits);
        FSBANK_RESULT frequencyToBits(unsigned int frequency, unsigned int *bits);

        File *mFSBFile;
        MD5Hash mGUIDHash;
        const SubSoundSource *mSubSoundSources;
        unsigned int mNumSubSoundSources;
    };
};

#endif  // _FSBANK_WRITER_FSB5_H
