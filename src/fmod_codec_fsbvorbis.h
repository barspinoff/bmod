#ifndef _FMOD_CODEC_FSB_VORBIS_H
#define _FMOD_CODEC_FSB_VORBIS_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_FSB_VORBIS

#include "fmod_codeci.h"

#include "../lib/tremor_lowmem/tremor_codec.h"

#define FMOD_VORBIS_STERO_DECODERSIZE 12436   // see getStateMemoryRequired(2)
#define FMOD_VORBIS_LONG_BLOCKSIZE 2048        // Long block size
#define FMOD_VORBIS_SHORT_BLOCKSIZE 256        // short block size
#define FMOD_VORBIS_RESAMPLER_SIZE 1024
#define FMOD_VORBIS_PS3_DSPSIZE 72000         // Static space needed on SPU for decode = sizeof(DSPCodecVorbis) + codec setup


typedef struct fmod_tremor_dsp_state fmod_tremor_dsp_state;
typedef struct fmod_tremor_codec_setup_info fmod_tremor_codec_setup_info;

namespace FMOD
{
    
	typedef struct 
	{
		int  bytes;
		int  b_o_s;
		int  e_o_s;
		int  granulepos;
		int  packetno;
	} FMOD_VORBIS_PACKETHEADER;

    
    typedef struct
    {
        int pcmPos;
        int filePos;
    } FMOD_VORBIS_SEEKENTRY;


    class CodecVorbis : public Codec
    {
        friend class CodecFSB;
        friend class CodecFSB5;
        friend class ChannelSoftware;
        friend class DSPCodecPool;

      private:        
        class CodecSetupCache : public LinkedListNode
        {
        public:
            unsigned                        mHash;
	        fmod_tremor_codec_setup_info   *mCodecSetup;
            void                           *mMemoryBlock;
            int                             mSize;
	        int						    	mShareCount;		/* Number of FSB's using this setup */
        };

        static CodecSetupCache      gSetupCacheHead;
        
    public:
        fmod_tremor_info	    mInfo;
		fmod_tremor_dsp_state*  mState;
		void*			        mStateMem;
		int					    mEOS;

        unsigned int            mSetupHash;
        void*                   mCodecSetupMem;
        int                     mCodecSetupLength;
        
        int                     mHeaderPacketLengthBytes;
        int                     mHeaderBytes;

        FMOD_VORBIS_SEEKENTRY*  mSeekTable;

    private:                             

        FMOD_RESULT openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
        FMOD_RESULT closeInternal();
        FMOD_RESULT readInternal(void *buffer, unsigned int size, unsigned int *read);
        FMOD_RESULT setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype);
		FMOD_RESULT resetInternal();
        FMOD_RESULT readPacketHeader(int* packetLength);
        
        #ifdef PLATFORM_PS3_PPU
        FMOD_RESULT runSpuDecode(unsigned char* input, int inputLength, short* output, int samplesDesired, int* samplesOut);
        #endif

      public:

        static FMOD_RESULT F_CALLBACK openCallback(FMOD_CODEC_STATE *codec, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
        static FMOD_RESULT F_CALLBACK closeCallback(FMOD_CODEC_STATE *codec);
        static FMOD_RESULT F_CALLBACK readCallback(FMOD_CODEC_STATE *codec, void *buffer, unsigned int size, unsigned int *read);
        static FMOD_RESULT F_CALLBACK setPositionCallback(FMOD_CODEC_STATE *codec, int subsound, unsigned int position, FMOD_TIMEUNIT postype);
        static FMOD_RESULT F_CALLBACK resetCallback(FMOD_CODEC_STATE *codec);

        static FMOD_CODEC_DESCRIPTION_EX *getDescriptionEx();       

		static FMOD_RESULT addCodecSetup(int numchannels, int frequency, unsigned int codecSetupHash, unsigned char* codecSetupData, int codecSetupLength);
        static FMOD_RESULT releaseCodecSetup(unsigned int codecSetupHash);

        FMOD_RESULT resetDecoder(int channels, int frequency, unsigned int codecSetupHash, FMOD_VORBIS_SEEKENTRY* seekTable);

        static int getStateMemoryRequired(int channels);

        static FMOD_RESULT patchCodecSetup(void* memory, int channels, int size);
        static FMOD_RESULT patchStateMemory(void* memory, int channels);

		FMOD_RESULT setStateMemory(void* memory, int channels);
        FMOD_RESULT setCodecSetupMemory(void* memory, int channels, int size);
    };
}

#endif  /* _FMOD_CODEC_FSB_VORBIS_H */

#endif

