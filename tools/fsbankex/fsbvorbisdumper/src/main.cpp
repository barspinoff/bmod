//
// fsbvorbisdumper
//
// This is a small utility that will dump all the codec setup information that would
// normally be included by vorbis in each encoded file.
//


#include <vorbis\codec.h>
#include <vorbis\vorbisenc.h>

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>


// TODO: Put this somewhere that is shared with fsbanklib
static unsigned crc_32_tab[] = { /* CRC polynomial 0xedb88320 */
0x00000000, 0x77073096, 0xee0e612c, 0x990951ba, 0x076dc419, 0x706af48f,
0xe963a535, 0x9e6495a3, 0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91, 0x1db71064, 0x6ab020f2,
0xf3b97148, 0x84be41de, 0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec, 0x14015c4f, 0x63066cd9,
0xfa0f3d63, 0x8d080df5, 0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b, 0x35b5a8fa, 0x42b2986c,
0xdbbbc9d6, 0xacbcf940, 0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116, 0x21b4f4b5, 0x56b3c423,
0xcfba9599, 0xb8bda50f, 0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d, 0x76dc4190, 0x01db7106,
0x98d220bc, 0xefd5102a, 0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818, 0x7f6a0dbb, 0x086d3d2d,
0x91646c97, 0xe6635c01, 0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457, 0x65b0d9c6, 0x12b7e950,
0x8bbeb8ea, 0xfcb9887c, 0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65, 
0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2, 0x4adfa541, 0x3dd895d7,
0xa4d1c46d, 0xd3d6f4fb, 0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9, 0x5005713c, 0x270241aa,
0xbe0b1010, 0xc90c2086, 0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4, 0x59b33d17, 0x2eb40d81,
0xb7bd5c3b, 0xc0ba6cad, 0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683, 0xe3630b12, 0x94643b84,
0x0d6d6a3e, 0x7a6a5aa8, 0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe, 0xf762575d, 0x806567cb,
0x196c3671, 0x6e6b06e7, 0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5, 0xd6d6a3e8, 0xa1d1937e,
0x38d8c2c4, 0x4fdff252, 0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60, 0xdf60efc3, 0xa867df55,
0x316e8eef, 0x4669be79, 0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f, 0xc5ba3bbe, 0xb2bd0b28,
0x2bb45a92, 0x5cb36a04, 0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a, 0x9c0906a9, 0xeb0e363f,
0x72076785, 0x05005713, 0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21, 0x86d3d2d4, 0xf1d4e242,
0x68ddb3f8, 0x1fda836e, 0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c, 0x8f659eff, 0xf862ae69,
0x616bffd3, 0x166ccf45, 0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db, 0xaed16a4a, 0xd9d65adc,
0x40df0b66, 0x37d83bf0, 0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6, 0xbad03605, 0xcdd70693,
0x54de5729, 0x23d967bf, 0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d
};

unsigned crc32buf(unsigned char *buf, size_t len)
{
    unsigned crc32 = 0xFFFFFFFF;
    for ( ; len; --len, ++buf)
    {
        crc32 = crc_32_tab[((crc32) ^ (*buf)) & 0xff] ^ ((crc32) >> 8);
    }

    return ~crc32;      
}

bool binaryDiff(unsigned char* src0, unsigned char* src1, int length, int* patchStart, int *patchLen)
{
    int identicalLen = 0;
    int currentChar = 0;
    *patchStart = -1;
    *patchLen = 0;
    while (src0[currentChar] == src1[currentChar] && currentChar < length)
    {
        currentChar++;
        identicalLen++;
    }
    
    *patchStart = currentChar;
    *patchLen = length - currentChar;

    currentChar = length - 1;
    while (src0[currentChar] == src1[currentChar])
    {
        currentChar--;
        (*patchLen)--;
    }

    if (*patchLen > length/2)
    {
        return false;
    }
        
    return true;
}


static const int Frequencies[] = { 8000, 11025, 16000, 22050, 24000, 32000, 44100, 48000 };


static const int NumFrequencies = sizeof(Frequencies) / sizeof(Frequencies[0]);
static const int NumChannels = 2;
static const int NumQualities = 100;

static const int NumCodebooks = NumFrequencies * NumChannels * NumQualities;

void getSettings(int index, int* channelout, int* samplerateout, int* qualityout)
{
    *qualityout = (index % NumQualities)+1;
    index = index / NumQualities;
    *channelout = (index % NumChannels) + 1;
    index = index / NumChannels;
    *samplerateout = Frequencies[index];
}

int dumpCodebooks(FILE* out, int* codebooksout, int* dataout)
{
    unsigned char* codebooks[NumCodebooks];
    unsigned int codebookCrcs[NumCodebooks];  
    int codebookLength[NumCodebooks];
    int codebookPatch[NumCodebooks];
    int codebookPatchStart[NumCodebooks];
    int codebookPatchLength[NumCodebooks];

    int codebookswritten = 0;
    
    for (int i = 0; i < NumCodebooks; i++)
    {
        vorbis_info      vorbisinfo;
	    vorbis_comment   vorbiscomment; 

	    vorbis_dsp_state vorbisstate;
	    vorbis_block     vorbisblock; 

   
        vorbis_info_init(&vorbisinfo);

        int samplerate;
        int channels;
        int quality;
        getSettings(i, &channels, &samplerate, &quality);

        // Must match fsbanklib
        float vquality = ((quality-1) / 90.0f) - 0.1f;

    
        // Setup the encoder with the desired codebook settings
        int ret = 0;
        ret = vorbis_encode_setup_vbr(&vorbisinfo, channels, samplerate, vquality);
        ret |= vorbis_encode_setup_init(&vorbisinfo);
        if (ret != 0)
        {
            return -1;
        }

        // Call the rest of the encoder init functions
        // before we can get the header packets
        vorbis_comment_init(&vorbiscomment);        
        vorbis_analysis_init(&vorbisstate, &vorbisinfo);
        vorbis_block_init(&vorbisstate, &vorbisblock);    
    
        // grab header packets
        ogg_packet headerpacket;
        ogg_packet commentpacket;
        ogg_packet codepacket;
        vorbis_analysis_headerout(&vorbisstate, &vorbiscomment, &headerpacket, &commentpacket, &codepacket);

        unsigned int crc = crc32buf(codepacket.packet, codepacket.bytes);

        
        fprintf(out, "// rate = %d, quality = %d, channels = %d\n", samplerate, quality, channels);

        // Check if this setting has produced an codebook identical to a previous setting
        int  duplicateCodebook = -1;
        for (int j = 0; j < i; j++)
        {
            if (codebookCrcs[j] == crc)
            {
                duplicateCodebook = j;
                break;
            }
        }
        codebookCrcs[i] = crc;
        if (duplicateCodebook >= 0)
        {
            
            int dupsamplerate;
            int dupchannels;
            int dupquality;
            getSettings(duplicateCodebook, &dupchannels, &dupsamplerate, &dupquality);
            fprintf(out, "// identical to rate = %d, quality = %d, channels = %d\n\n", dupsamplerate, dupquality, dupchannels);
            
            // Skip writing this codebook
            codebookLength[i] = 0;
            codebooks[i] = NULL;
        }
        else
        {
            // need to store and write this codebook
            codebookPatch[i] = -1;
            codebookCrcs[i] = crc;
            codebookLength[i] = codepacket.bytes;
            codebooks[i] = (unsigned char*) malloc(codepacket.bytes);
            memcpy(codebooks[i], codepacket.packet, codepacket.bytes);      

            
            // Not identical, but check if similar enough to a previous codebook
            // that it's more efficient to store as a diff            
            int bestPatch = -1;
            int bestPatchStart = -1;
            int bestPatchLength = codebookLength[i];
            for (int j = 0; j < i; j++)
            {
                // only try to diff against identical length codebooks that are being stored in full
                if (codebooks[j] && codebookLength[j] == codebookLength[i] && codebookPatch[j] == -1)
                {
                    int patchStart, patchLen;
                    bool canPatch = binaryDiff(codebooks[j], codebooks[i], codebookLength[i], &patchStart, &patchLen);
                    if (canPatch && patchLen < bestPatchLength)
                    {
                        bestPatch = j;
                        bestPatchLength = patchLen;
                        bestPatchStart = patchStart;
                    }
                }
            }

            if (bestPatch >= 0)
            {                
                int basesamplerate;
                int basechannels;
                int basequality;
                getSettings(bestPatch, &basechannels, &basesamplerate, &basequality);
                fprintf(out, "// %d byte patch at offset %d to rate = %d, quality = %d, channels = %d\n", bestPatchLength, bestPatchStart, basesamplerate, basequality, basechannels);
                codebookPatch[i] = bestPatch;
                codebookPatchStart[i] = bestPatchStart;
                codebookPatchLength[i] = bestPatchLength;
            }


            // Write out either the whole book or just the diff
            int start = (codebookPatch[i] >= 0) ? codebookPatchStart[i] : 0;
            int len = (codebookPatch[i] >= 0) ? codebookPatchLength[i] : codepacket.bytes;
            fprintf(out, "static const unsigned char _setup_packed_%d[%d] = {\n\t", i, len);
            for (int b = start; b < start+len; b++)
            {
                fprintf(out, "0x%02x,", codepacket.packet[b]);
                if (!(((b-start)+1) & 31))
                {
                    fprintf(out, "\n\t");
                }
            }        
            fprintf(out, "\n};\n\n");
        
            *dataout += len;
            codebookswritten++;
        }


        (*codebooksout)++;

        // cleanup
        vorbis_block_clear(&vorbisblock);
        vorbis_comment_clear(&vorbiscomment);
        vorbis_dsp_clear(&vorbisstate);
        vorbis_info_clear(&vorbisinfo);
    }

    fprintf(out, "struct VorbisCodecSetup\n{\n\tconst unsigned char* data;\n\tint size;\n\tunsigned int hash;\n\tconst unsigned char* base;\n\tint patchstart;\n\tint patchlength;\n};\n");
    fprintf(out, "const VorbisCodecSetup VorbisCodecSetups[%d] = \n{\n", codebookswritten);
    
    int maxCodebookLength = -1;

    for (int i = 0; i < NumCodebooks; i++)
    {
        if (codebooks[i])
        {            
            fprintf(out, "\t{ \t_setup_packed_%d,\t%d,\t0x%08x,\t", i, codebookLength[i], codebookCrcs[i]);
            if (codebookPatch[i] >= 0)
            {
                fprintf(out, "\t_setup_packed_%d, %d, %d }, \n", codebookPatch[i], codebookPatchStart[i], codebookPatchLength[i]);
            }
            else
            {
                fprintf(out, "\t0, 0, 0}, \n");
            }

            if (codebookLength[i] > maxCodebookLength)
            {
                maxCodebookLength = codebookLength[i];
            }
        }
    }
    fprintf(out, "};\n\n");
    
    fprintf(out, "const int VorbisCodecSetupCount = %d;\n", codebookswritten);
    fprintf(out, "const int VorbisCodecSetupMaxLength = %d;\n", maxCodebookLength);

    for (int i = 0; i < NumCodebooks; i++)
    {
        free(codebooks[i]);
    }

    return 0;
}

static const char OutputFile[] = "fmod_codec_fsbvorbis_books.cpp";

int main(int argc, char** argv)
{    
    
    unsigned int testcrc = crc32buf((unsigned char*)"hello foo bar", 12);

    const char* vorbisVersion = vorbis_version_string();

    printf("fsbvorbisdumper: dumping codebooks from '%s' into '%s'\n", vorbisVersion, OutputFile);

    FILE* out = fopen(OutputFile, "w");
    if (!out)
    {
        printf("Cannot open output file '%s'\n", OutputFile);
        printf("fsbvorbisdump failed\n");
        return -1;
    }
    time_t rawtime;
    struct tm * timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);

    fprintf(out, "// Packed codebooks dumped from %s\n", vorbisVersion);
    fprintf(out, "// by fsbvorbisdumper on %s\n", asctime(timeinfo));

    int codebooks = 0;
    int datasize = 0;
    int result = dumpCodebooks(out, &codebooks, &datasize);
    if (result < 0)
    {
        printf("fsbvorbisdump failed\n");
        return -1;
    }
    fclose(out);

    printf("dumped %d packed codebooks totalling %d bytes\n", codebooks, datasize);
    printf("fsbvorbisdump succeeded\n");
    return 0;
}