#include "utility_functions.hpp"

#include "logger.hpp"

#include <QString>

namespace FSBANK
{



const char* fileFormatToString(FMOD_SOUND_FORMAT format)
{
    switch (format)
    {
        case FMOD_SOUND_FORMAT_NONE:
            return "none";
        case FMOD_SOUND_FORMAT_PCM8:
            return "8-bit PCM";
        case FMOD_SOUND_FORMAT_PCM16:
            return "16-bit PCM";
        case FMOD_SOUND_FORMAT_PCM24:
            return "24-bit PCM";
        case FMOD_SOUND_FORMAT_PCM32:
            return "32-bit PCM";
        case FMOD_SOUND_FORMAT_PCMFLOAT:
            return "float PCM";
        case FMOD_SOUND_FORMAT_GCADPCM:
            return "gcadpcm";
        case FMOD_SOUND_FORMAT_IMAADPCM:
            return "imaadpcm";
        case FMOD_SOUND_FORMAT_VAG:
            return "vag";
        case FMOD_SOUND_FORMAT_XMA:
            return "xma";
        case FMOD_SOUND_FORMAT_MPEG:
            return "mpeg";
        case FMOD_SOUND_FORMAT_CELT:
            return "celt";

        case FMOD_SOUND_FORMAT_MAX:
        case FMOD_SOUND_FORMAT_FORCEINT:
        default:
            Q_ASSERT(false); //error!
            return 0;
    }
}

FSBANK_FORMAT stringToFormat(const QString& str, bool *success)
{
    if (success)
    {
        *success = true;
    }

    if (!str.compare("VAG", Qt::CaseInsensitive))
    {
        return FSBANK_FORMAT_VAG;
    }
    else if (!str.compare("HEVAG", Qt::CaseInsensitive))
    {
        return FSBANK_FORMAT_HEVAG;
    }
    else if (!str.compare("GCADPCM", Qt::CaseInsensitive))
    {
        return FSBANK_FORMAT_GCADPCM;
    }
    else if (!str.compare("XMA", Qt::CaseInsensitive))
    {
        return FSBANK_FORMAT_XMA;
    }
    else if (!str.compare("PCM", Qt::CaseInsensitive))
    {                
        return FSBANK_FORMAT_PCM;
    }
    else if ( (!str.compare("ADPCM", Qt::CaseInsensitive)) || 
              (!str.compare("IMA ADPCM", Qt::CaseInsensitive)) )
    {                
        return FSBANK_FORMAT_IMAADPCM;
    }
    else if (!str.compare("MP3", Qt::CaseInsensitive))
    {                
        return FSBANK_FORMAT_MP3;
    }
    else if (!str.compare("MP2", Qt::CaseInsensitive))
    {                
        return FSBANK_FORMAT_MP2;
    }
    else if ( (!str.compare("PCMBIGENDIAN", Qt::CaseInsensitive))     ||
              (!str.compare("PCM (big endian)", Qt::CaseInsensitive)) )
    {                
        return FSBANK_FORMAT_PCM_BIGENDIAN;
    }
    else if (!str.compare("CELT", Qt::CaseInsensitive))
    {
        return FSBANK_FORMAT_CELT;
    }
    else if (!str.compare("AT9", Qt::CaseInsensitive))
    {
        return FSBANK_FORMAT_AT9;
    }
    else if (!str.compare("XWMA", Qt::CaseInsensitive))
    {
        return FSBANK_FORMAT_XWMA;
    }
    else if (!str.compare("Vorbis", Qt::CaseInsensitive))
    {
        return FSBANK_FORMAT_VORBIS;
    }
    else
    {
        if (success)
        {
            *success = false;
        }
        else
        {
            Q_ASSERT(false); //error!
        }
        return FSBANK_FORMAT_PCM;
    }
}

const char* formatToString(FSBANK_FORMAT format)
{
    switch (format)
    {
        case FSBANK_FORMAT_VAG:
            return "VAG";
        case FSBANK_FORMAT_HEVAG:
            return "HEVAG";
        case FSBANK_FORMAT_GCADPCM:
            return "GCADPCM";
        case FSBANK_FORMAT_XMA:
            return "XMA";
        case FSBANK_FORMAT_PCM:
            return "PCM";
        case FSBANK_FORMAT_IMAADPCM:
            return "IMA ADPCM";
        case FSBANK_FORMAT_MP3:
            return "MP3";
        case FSBANK_FORMAT_MP2:
            return "MP2";
        case FSBANK_FORMAT_PCM_BIGENDIAN:
            return "PCM (big endian)";
        case FSBANK_FORMAT_CELT:
            return "Celt";
        case FSBANK_FORMAT_AT9:
            return "AT9";
        case FSBANK_FORMAT_XWMA:
            return "XWMA";
        case FSBANK_FORMAT_VORBIS:
            return "Vorbis";

        default:
            Q_ASSERT(false); //error!
            return 0;
    }
}

FSBANK_FORMATTYPE getFormatType(FSBANK_FORMAT format)
{
    switch (format)
    {
        case FSBANK_FORMAT_MP3:
        case FSBANK_FORMAT_MP2:
        case FSBANK_FORMAT_CELT:
            return FSBANK_FORMATTYPE_BITRATE;

        case FSBANK_FORMAT_VAG:
        case FSBANK_FORMAT_HEVAG:
        case FSBANK_FORMAT_GCADPCM:
        case FSBANK_FORMAT_PCM:
        case FSBANK_FORMAT_IMAADPCM:
        case FSBANK_FORMAT_PCM_BIGENDIAN:
            return FSBANK_FORMATTYPE_SAMPLERATE;
     
        case FSBANK_FORMAT_XMA:
        case FSBANK_FORMAT_AT9:
        case FSBANK_FORMAT_XWMA:
        case FSBANK_FORMAT_VORBIS:
            return FSBANK_FORMATTYPE_QUALITY;

        default:
            Q_ASSERT(false); //error!
            return FSBANK_FORMATTYPE_MAX;
    }
}


FSBANK_BUILDFLAGS stringToBuildFlag(const QString& str)
{
    if (!str.compare("disable_syncpoints"))
    {
        return FSBANK_BUILD_DISABLESYNCPOINTS;
    }
    else if (!str.compare("optimize_samplerate"))
    {
        return FSBANK_BUILD_OPTIMIZESAMPLERATE;
    }
    else if (!str.compare("dont_loop"))
    {
        return FSBANK_BUILD_DONTLOOP;
    }
    else if (!str.compare("xma_filter_high_freq"))
    {
        return FSBANK_BUILD_FILTERHIGHFREQ;
    }
    else if (!str.compare("xma_disable_seeking"))
    {
        return FSBANK_BUILD_DISABLESEEKING;
    }
    else if (!str.compare("dont_interleave"))
    {
        return FSBANK_BUILD_DONTINTERLEAVE;
    }
    else if (!str.compare("fsb5_dont_write_names"))
    {
        return FSBANK_BUILD_FSB5_DONTWRITENAMES;
    }
    else if (!str.compare("fsb4_basic_headers"))
    {
        return FSBANK_BUILD_FSB4_USEBASICHEADERS;
    }
    else 
    {
        Q_ASSERT(false);
        PRINT_DEBUG("unkown flag: '%s'", str.toAscii().constData());
        return FSBANK_BUILD_DEFAULT;
    }
}

char *buildFlagToString(FSBANK_BUILDFLAGS flag)
{
    //check that it is exactly one flag
    if ( (flag == 0) || ((flag & (flag - 1)) != 0) )
    {
        Q_ASSERT(false);
        return "";
    }

    switch(flag)
    {
    case FSBANK_BUILD_DISABLESYNCPOINTS:
        return "disable_syncpoints";

    case FSBANK_BUILD_OPTIMIZESAMPLERATE:
        return "optimize_samplerate";

    case FSBANK_BUILD_DONTLOOP:
        return "dont_loop";

    case FSBANK_BUILD_FILTERHIGHFREQ:
        return "xma_filter_high_freq";

    case FSBANK_BUILD_DISABLESEEKING:
        return "xma_disable_seeking";

    case FSBANK_BUILD_DONTINTERLEAVE:
        return "dont_interleave";

    case FSBANK_BUILD_FSB5_DONTWRITENAMES:
        return "fsb5_dont_write_names";

    case FSBANK_BUILD_FSB4_USEBASICHEADERS:
        return "fsb4_basic_headers";

    default:
        Q_ASSERT(false);
        return "unkown_flag";
    }
}


FSBANK_SPEAKERMAP stringToModeFlag(const QString& str)
{
    if (!str.compare("default"))
    {
        return FSBANK_SPEAKERMAP_DEFAULT;
    }
    if (!str.compare("fsb4_allmono") ||
        !str.compare("allmono"))
    {
        return FSBANK_SPEAKERMAP_ALLMONO;
    }
    if (!str.compare("fsb4_allstereo") ||
        !str.compare("allstereo"))
    {
        return FSBANK_SPEAKERMAP_ALLSTEREO;
    }
    if (!str.compare("fsb4_protools") ||
        !str.compare("protools"))
    {
        return FSBANK_SPEAKERMAP_PROTOOLS;
    }
    else 
    {
        //Q_ASSERT(false);
        PRINT_DEBUG("unkown flag: '%s'", str.toAscii().constData());
        return FSBANK_SPEAKERMAP_DEFAULT;
    }
}


char* modeFlagToString(FSBANK_SPEAKERMAP map)
{
    switch(map)
    {
    case FSBANK_SPEAKERMAP_DEFAULT:
        return "default";

    case FSBANK_SPEAKERMAP_ALLMONO:
        return "allmono";

    case FSBANK_SPEAKERMAP_ALLSTEREO:
        return "allstereo";

    case FSBANK_SPEAKERMAP_PROTOOLS:
        return "protools";

    default:
        return "unkown_flag";
    }
}





} //FSBANK