#ifndef _FSBANK_ENCODER_VORBIS_H
#define _FSBANK_ENCODER_VORBIS_H

#include "fmod_settings.h"
//#define FMOD_SUPPORT_VORBIS

#include "fsbank_encoder.h"
#include "fmod_os_misc.h"

#include "ogg/ogg.h"
#include "vorbis/codec.h"


namespace FSBANK
{
    class Encoder_Vorbis : public Encoder
    {
      public:

        FSBANK_RESULT           init();
        FSBANK_RESULT           encodeDataInternal(const RawSound *rawSound, const SubSoundSource *subSoundSource, CacheFile *cacheFile);
        
      private:     

        FSBANK_RESULT           writeOggPacket(CacheFile *cacheFile, ogg_packet* oggPacket);

        inline unsigned int     getSupportedFormats() const { return CAPS_PCMFLOAT; }
        inline float            getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const;
        inline unsigned int     getEncodeBlockSize() const { return 1; } // no padding or stretching needed
        inline const char      *getLibraryName() const { return ADD_LIBEXT("libvorbis"); }

		typedef void		  (*VORBIS_INFO_INIT)(vorbis_info *vi);
		typedef void		  (*VORBIS_INFO_CLEAR)(vorbis_info *vi);
		typedef void		  (*VORBIS_COMMENT_INIT)(vorbis_comment *vc);
        typedef void          (*VORBIS_COMMENT_CLEAR)(vorbis_comment *vc);
        typedef int           (*VORBIS_ENCODE_INIT_VBR)(vorbis_info *vi, long channels, long rate, float base_quality);
        typedef int           (*VORBIS_ENCODE_SETUP_VBR)(vorbis_info *vi, long channels, long rate, float base_quality);
        typedef int           (*VORBIS_ENCODE_SETUP_MANAGED)(vorbis_info *vi, long channels, long rate, long max_bitrate, long nominal_bitrate, long min_bitrate);
        typedef int           (*VORBIS_ENCODE_CTL)(vorbis_info *vi, int request, void *arg);
        typedef int           (*VORBIS_ENCODE_SETUP_INIT)(vorbis_info *vi);
        typedef int           (*VORBIS_INFO_BLOCKSIZE)(vorbis_info *vi,int zo);
        typedef int           (*VORBIS_PACKET_BLOCKSIZE)(vorbis_info *vi,ogg_packet *op);
                              
		typedef int			  (*VORBIS_BLOCK_INIT)(vorbis_dsp_state *v, vorbis_block *vb);
		typedef int			  (*VORBIS_BLOCK_CLEAR)(vorbis_block *vb);
		typedef void		  (*VORBIS_DSP_CLEAR)(vorbis_dsp_state *v);
                              
                              
		typedef int			  (*VORBIS_ANALYSIS_INIT)(vorbis_dsp_state *v,vorbis_info *vi);
		typedef int			  (*VORBIS_ANALYSIS_HEADEROUT)(vorbis_dsp_state *v,
												  vorbis_comment *vc,
												  ogg_packet *op,
												  ogg_packet *op_comm,
												  ogg_packet *op_code);
                              
		typedef float**       (*VORBIS_ANALYSIS_BUFFER)(vorbis_dsp_state *v,int vals);
		typedef int           (*VORBIS_ANALYSIS_WROTE)(vorbis_dsp_state *v,int vals);
        typedef int           (*VORBIS_ANALYSIS)(vorbis_block *vb,ogg_packet *op);
		typedef int           (*VORBIS_ANALYSIS_BLOCKOUT)(vorbis_dsp_state *v,vorbis_block *vb);
                                
		typedef int           (*VORBIS_BITRATE_ADDBLOCK)(vorbis_block *vb);
		typedef int           (*VORBIS_BITRATE_FLUSHPACKET)(vorbis_dsp_state *vd,
												   ogg_packet *op);


        VORBIS_INFO_INIT                 mVorbisInfoInit;
        VORBIS_INFO_CLEAR                mVorbisInfoClear;
        VORBIS_COMMENT_INIT              mVorbisCommentInit;
        VORBIS_COMMENT_CLEAR             mVorbisCommentClear;
        VORBIS_DSP_CLEAR                 mVorbisDspClear;
        VORBIS_ENCODE_INIT_VBR           mVorbisEncodeInitVBR;
        VORBIS_ENCODE_SETUP_VBR          mVorbisEncodeSetupVBR;
        VORBIS_ENCODE_SETUP_MANAGED      mVorbisEncodeSetupManaged;
        VORBIS_ENCODE_CTL                mVorbisEncodeCtl;
        VORBIS_ENCODE_SETUP_INIT         mVorbisEncodeSetupInit;
        VORBIS_INFO_BLOCKSIZE            mVorbisInfoBlocksize;
        VORBIS_PACKET_BLOCKSIZE          mVorbisPacketBlocksize;
        VORBIS_BLOCK_INIT                mVorbisBlockInit;
        VORBIS_BLOCK_CLEAR               mVorbisBlockClear;
        VORBIS_ANALYSIS_INIT             mVorbisAnalysisInit;
        VORBIS_ANALYSIS_HEADEROUT        mVorbisAnalysisHeaderOut;
        VORBIS_ANALYSIS_BUFFER           mVorbisAnalysisBuffer;
        VORBIS_ANALYSIS_WROTE            mVorbisAnalysisWrote;
        VORBIS_ANALYSIS_BLOCKOUT         mVorbisAnalysisBlockout;
        VORBIS_ANALYSIS                  mVorbisAnalysis;
        VORBIS_BITRATE_ADDBLOCK          mVorbisBitrateAddblock;
        VORBIS_BITRATE_FLUSHPACKET       mVorbisBitrateFlushpacket;

    };

    
    inline float Encoder_Vorbis::getClosestSupportedSampleRate(float sampleRate, unsigned int numChannels) const
    {
        // Technically vorbis can support any sample rate. We restrict it here
        // to limit the number of codebooks we have to embed in the runtime.
        if      (sampleRate <=  8000.0f) return  8000.0f;
        else if (sampleRate <= 11025.0f) return 11000.0f;
        else if (sampleRate <= 16000.0f) return 16000.0f;
        else if (sampleRate <= 22050.0f) return 22050.0f;
        else if (sampleRate <= 24000.0f) return 24000.0f;
        else if (sampleRate <= 32000.0f) return 32000.0f;
        else if (sampleRate <= 44100.0f) return 44100.0f;
        else                             return 48000.0f;
    }
};

#endif // _FSBANK_ENCODER_VORBIS_H
