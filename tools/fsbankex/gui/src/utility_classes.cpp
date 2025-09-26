#include "utility_classes.hpp"

#include "logger.hpp"
#include "settings.hpp"

#include "fmod.hpp"
#include "fmod_errors.h"
#include "fmod_settings.h"

#include <QString>
#include <QSettings>
#include <QDir>

namespace FSBANK
{
    
SoundFileValidator::SoundFileValidator() : mSystem(NULL)
{
    FMOD_RESULT result = FMOD_OK;

    result = FMOD::System_Create(&mSystem);            
    Q_ASSERT(result == FMOD_OK);

    result = mSystem->setOutput(FMOD_OUTPUTTYPE_NOSOUND_NRT);
    Q_ASSERT(result == FMOD_OK);
        
    {
        int                 outputRate      = 0;
        FMOD_SOUND_FORMAT   outputFormat    = FMOD_SOUND_FORMAT_NONE;
        FMOD_DSP_RESAMPLER  resampleMethod  = FMOD_DSP_RESAMPLER_LINEAR;

        result = mSystem->getSoftwareFormat(&outputRate, &outputFormat, NULL, NULL, &resampleMethod, 0);
        Q_ASSERT(result == FMOD_OK);

        result = mSystem->setSoftwareFormat(outputRate, outputFormat, 0, 16, resampleMethod);
        Q_ASSERT(result == FMOD_OK);
    }

    result = mSystem->init(0, FMOD_INIT_NORMAL, NULL);
    Q_ASSERT(result == FMOD_OK);
}

FMOD_SOUND_TYPE getTypeFromFileExtension(const QString& path)
{
    QFileInfo fileInfo(path);
    QString extension = fileInfo.suffix();
    

    if (extension == "wav")
        return FMOD_SOUND_TYPE_WAV;

    else if (extension == "aiff" || extension == "aif" || extension == "aifc")
        return FMOD_SOUND_TYPE_AIFF;

    else if (extension == "flac")
        return FMOD_SOUND_TYPE_FLAC;

    else if (extension == "ogg" || extension == "spx")
        return FMOD_SOUND_TYPE_OGGVORBIS;

    else if (extension == "mp2" || extension == "mp3")
        return FMOD_SOUND_TYPE_MPEG;

    else if (extension == "wma" || extension == "asf" || extension == "wmv")
        return FMOD_SOUND_TYPE_ASF;

    else if (extension == "fsb")
        return FMOD_SOUND_TYPE_FSB;

    else
        return FMOD_SOUND_TYPE_UNKNOWN;
}


bool SoundFileValidator::isValid(const QString& path, int *samplerate, int *channelCount, int *lengthMs, FMOD_SOUND_FORMAT *format)
{
    if (path.isEmpty()) { return false; }

    FMOD::Sound *tempSound = NULL;

    FMOD_CREATESOUNDEXINFO soundInfo = {0};
    soundInfo.cbsize = sizeof(FMOD_CREATESOUNDEXINFO);
    soundInfo.suggestedsoundtype = getTypeFromFileExtension(path);

    FMOD_MODE mode = FMOD_CREATESTREAM | FMOD_OPENONLY | FMOD_LOWMEM | FMOD_UNICODE;
    FMOD_RESULT result = mSystem->createSound((const char *)path.utf16(), mode, &soundInfo, &tempSound);
    if (result == FMOD_ERR_FORMAT)
    {
        // Failed with suggested sound type, try again with no suggestion
        result = mSystem->createSound((const char *)path.utf16(), mode, NULL, &tempSound);
    }
    
    if (result == FMOD_OK)
    {
        FMOD_SOUND_TYPE type;
        result = tempSound->getFormat(&type, format, channelCount, NULL);
        Q_ASSERT(result == FMOD_OK);
        
        float tempFreq = 0.f;
        result = tempSound->getDefaults(&tempFreq, NULL, NULL, NULL);
        Q_ASSERT(result == FMOD_OK);
        
        unsigned int tempLen = 0;
        result = tempSound->getLength(&tempLen, FMOD_TIMEUNIT_MS);
        Q_ASSERT(result == FMOD_OK);

        result = tempSound->release();
        Q_ASSERT(result == FMOD_OK);
        if ( (type == FMOD_SOUND_TYPE_FSB && !mAllowFSB) ||
             type == FMOD_SOUND_TYPE_XM ||
             type == FMOD_SOUND_TYPE_S3M ||
             type == FMOD_SOUND_TYPE_PLAYLIST ||
             type == FMOD_SOUND_TYPE_MOD ||
             type == FMOD_SOUND_TYPE_MIDI ||
             type == FMOD_SOUND_TYPE_IT ||
             type == FMOD_SOUND_TYPE_DLS ||
             type == FMOD_SOUND_TYPE_CDDA )
        {
#if _GUI
            PRINT_INFO("unsupported format");
#endif
            return false;
        }
        if (samplerate) { *samplerate = tempFreq; }
        if (lengthMs) { *lengthMs = tempLen; }
        return true;
    }

    if (result == FMOD_ERR_FORMAT ||
        result == FMOD_ERR_FILE_BAD || 
        result == FMOD_ERR_FILE_NOTFOUND || 
        result == FMOD_ERR_VERSION/*?*/ ||
        result == FMOD_ERR_TOOMANYCHANNELS/*?*/ ||
        result == FMOD_ERR_FILE_COULDNOTSEEK)
    {
#if _GUI
        PRINT_DEBUG("(%d) %s", result, FMOD_ErrorString(result));
#endif
        return false;
    }

    // unknown error!
    Q_ASSERT(false);
    
    PRINT_INFO("(%d) %s", result, FMOD_ErrorString(result));
    return false;
}



/*********************************
              System
**********************************/

// directories
const char System::BANK_NAME[]		= "Bank";
const char System::CACHE_NAME[]		= "Cache";
const char System::PROFILE_NAME[]	= "Profile";
const char System::LISTFILE_NAME[]	= "ListFile";
const char System::SOURCE_NAME[]	= "Source";

// variables
const char System::THREAD_COUNT[]	        = "ThreadCount";
const char System::GENERATE_CODE_HEADER[]	= "GenerateHeaders";


QString System::getDefaultOutputDir()
{
    QString defaultPath;
#ifdef PLATFORM_WINDOWS
    QSettings systemSettings(QSettings::UserScope, "Microsoft", "Windows");
    systemSettings.beginGroup("CurrentVersion/Explorer/Shell Folders");
    defaultPath = systemSettings.value("Personal").toString();
#else
# error "Write some code to determine the system default path"
#endif
    return defaultPath;
}

void System::finalizeSettings() const
{
    finalizeDirectories();
    finalizeValues();
}

void System::finalizeDirectories() const
{ 
    QSettings settings(COMPANY_NAME, APP_NAME);

    for( QMap<QString, QString>::const_iterator itr = mDirMap.constBegin();
         itr != mDirMap.end();
         ++itr)
    {
        settings.setValue( QString("Directories/%0").arg( itr.key() ), itr.value() );
    }
}

void System::finalizeValues() const
{
    for( QMap<QString, int>::const_iterator itr = mValueMap.constBegin();
         itr != mValueMap.end();
         ++itr)
    {
        QSettings settings(COMPANY_NAME, APP_NAME);
        settings.setValue(QString("Settings/%0").arg( itr.key() ), itr.value() );
    }
}

QString System::getDir(const char *name)
{
    if ( mDirMap.contains(name) )
    {
        return mDirMap[name];
    }
    else
    {
        QSettings settings(COMPANY_NAME, APP_NAME);    
        return settings.value(QString("Directories/%0").arg(name), QString()).toString();
    }
}

void System::setDir(const char *name, const QString& path)
{
	QString dirPath = path;
	QDir dir(dirPath);
	while ( !dir.exists() && !dirPath.isEmpty() )
	{
		int slashIndex = dirPath.lastIndexOf( '/' );
		dirPath = dirPath.left(slashIndex);
		dir.setPath(dirPath);
	}

    mDirMap[name] = path;
}

int System::getDefaultValue(const char *name)
{
    if ( !QString(name).compare(THREAD_COUNT) )
    {
        return 4;
    }
    if ( !QString(name).compare(GENERATE_CODE_HEADER) )
    {
        return 0;
    }

    Q_ASSERT(false);
    return 0;
}

int System::getValue(const char *name)
{
    if ( mValueMap.contains(name) )
    {
        return mValueMap[name];
    }
    else
    {
        QSettings settings(COMPANY_NAME, APP_NAME);

        bool ok;
        int value = settings.value(QString("Settings/%0").arg(name), QString()).toInt(&ok);
        if (!ok)
        {
            value = getDefaultValue(name);
        }
        return value;
    }
}

void System::setValue(const char *name, int value)
{
    mValueMap[name] = value;
}

QString System::getOutputDir(const char *name)
{
    QString regDir = getDir(name);
    QDir dir(regDir);
    if (!regDir.isEmpty() && dir.exists())
    {
        return regDir;
    }
    else
    {
        QDir dir( getDefaultOutputDir() );
        dir.mkdir( APP_NAME );
        dir.cd( APP_NAME );
        dir.mkpath( name );
        dir.cd( name );
        setDir( name, dir.path() );
        return dir.path();
    }
}


} //FSBANK