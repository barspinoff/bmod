#include "fsbank_encoder_mpeg.h"

namespace FSBANK
{

FSBANK_RESULT Encoder_MPEG::calculateBitrate(unsigned int quality, float sampleRate, unsigned int *bitRate) const
{
    const float         QUALITY_TO_BITRATE_RATIO        = 3.2f;
    const unsigned int  DEFAULT_BITRATE                 = 128;
    const unsigned int  MINIMUM_BITRATE                 = 32;   /* Note: Decoder goes crazy on 8kbps. */
    const unsigned int  NUM_BITRATES                    = 15;
    const unsigned int  MPEG2_BITRATE_TAB[NUM_BITRATES] = {  8, 16, 24, 32, 40, 48,  56,  64,  80,  96, 112, 128, 144, 160, 9999};
    const unsigned int  MPEG1_BITRATE_TAB[NUM_BITRATES] = { 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 9999};
    const unsigned int *bitRateTab                      = NULL;

    if (bitRate == NULL)
    {
        return FSBANK_ERR_INVALID_PARAM;
    }
    
    if (quality == 0)
    {
        *bitRate = DEFAULT_BITRATE;
        return FSBANK_OK;
    }
 
    // MPEG-2 rates: 16, 22.05 and 24 kHz
    if (sampleRate >= 16000.0f && sampleRate <= 24000.0f)
    {
        bitRateTab = &MPEG2_BITRATE_TAB[0];
    }
    // MPEG-1 rates: 32, 44.1 and 48 kHz
    else if (sampleRate >= 32000.0f && sampleRate <= 48000.0f)
    {
        bitRateTab = &MPEG1_BITRATE_TAB[0];
    }
    // Should have been caught by getClosestSupportedSampleRate()
    else
    {
        return FSBANK_ERR_INVALID_PARAM;
    }

    *bitRate = (int)(quality * QUALITY_TO_BITRATE_RATIO);
    
    if (*bitRate < MINIMUM_BITRATE)
    {
        *bitRate = MINIMUM_BITRATE;
    }
    
    for (unsigned int i = 0; i < NUM_BITRATES; i++)
    {
        if (*bitRate >= bitRateTab[i] && *bitRate < bitRateTab[i + 1])
        {
            *bitRate = bitRateTab[i];
            break;
        }
    }

    return FSBANK_OK;
}


FSBANK_RESULT Encoder_MPEG::decodeFrameSize(void *data, unsigned int *frameSize) const
{
	unsigned int head = 0, layer = 0;
    int lsf, bitrate_index, padding, sampling_frequency, mpeg25;
    int gFreqs[9] = 
    { 
	    44100, 
	    48000, 
	    32000,
        22050, 
	    24000, 
	    16000,
	    11025,
	    12000,
	    8000 
    };
    int gTabSel123[2][3][16] = 
    {
	    { 
		    {0,32,64,96,128,160,192,224,256,288,320,352,384,416,448,},
		    {0,32,48,56, 64, 80, 96,112,128,160,192,224,256,320,384,},
		    {0,32,40,48, 56, 64, 80, 96,112,128,160,192,224,256,320,} 
	    },
	    { 
		    {0,32,48,56,64,80,96,112,128,144,160,176,192,224,256,},
		    {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,},
		    {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,} 
	    }
    };

	head = (unsigned char)*((unsigned char*)data + 0);
	head <<= 8;
	head |= (unsigned char)*((unsigned char*)data + 1);
	head <<= 8;
	head |= (unsigned char)*((unsigned char*)data + 2);
	head <<= 8;
	head |= (unsigned char)*((unsigned char*)data + 3);

	if (head >> 24 != 0xFF)
    {
		return FSBANK_ERR_ENCODER;
    }

	if (((head >> 16) & 0xE0) != 0xE0)
    {
		return FSBANK_ERR_ENCODER;
    }

	if (head & (1<<20)) 
	{
		lsf = (head & (1<<19)) ? 0x0 : 0x1;
        sampling_frequency = ((head>>10)&0x3) + (lsf*3);
        mpeg25 = 0;
	}
	else 
	{
        sampling_frequency = 6 + ((head>>10)&0x3);
        mpeg25 = 1;
	}    		

    layer           = 4-((head>>17)&3);
	bitrate_index   = ((head>>12)&0xf);
    padding         = ((head>>9)&0x1);

    if (frameSize)
    {
        switch (layer)
        {
		    case 2:
		    {
			    *frameSize = (int)gTabSel123[lsf][1][bitrate_index] * 144000;
			    *frameSize /= gFreqs[sampling_frequency];
			    *frameSize += padding; // - 4;  // dont take the header out in this case
			    break;
		    }
		    case 3:
		    {
			    *frameSize  = (int)gTabSel123[lsf][2][bitrate_index] * 144000;
			    *frameSize /= gFreqs[sampling_frequency]<<(lsf);
			    *frameSize = *frameSize + padding; // - 4;  // dont take the header out in this case
			    break; 
		    }
		    default:
            {
			    return FSBANK_ERR_ENCODER;
            }
	    };
    }

	return FSBANK_OK;
}

};
