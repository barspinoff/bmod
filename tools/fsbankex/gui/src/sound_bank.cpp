#include "sound_bank.hpp"

#include "utility_functions.hpp"
#include "workspace.hpp" //only needed for SoundBank::save
#include "xml_stream_iterator.hpp"
#include "logger.hpp"

#include <QXmlStreamWriter>
#include <QFileInfo>
#include <QDir>
 


namespace FSBANK
{
const int BITS_PER_BYTE = 8;


/*********************************
            SourceFile
**********************************/

/*static*/ const float SourceFile::BYTES_TO_KILOBYTES = 1.f / 1024.f;

bool SourceFile::serialize(QXmlStreamWriter *writer) const
{
    writer->writeTextElement( "file", wholePath() );
    return true;
}

bool SourceFile::deserialize(XmlStreamIterator &itr)
{
    //do nothing: this is taken care of in Subsound::deserialize
    return true;
}

void SourceFile::setFile(const QFile& file, int samplerate, int channelCount, int lengthMs, FMOD_SOUND_FORMAT format)
{ 
    int sizeInBytes = file.size();
#if 1
    //size in KB (no decimals)
    mSize = ( (int)(0.5f + sizeInBytes * BYTES_TO_KILOBYTES) );
#else
    //size in MB (2 decimal places)
    mSize = ((int)( 0.5f + sizeInBytes / (10.24 * 1000) ))/100.f;
    //set the minimum value to 0.01
    mSize = (mSize > 0.f) ? mSize : 0.01f;
#endif
    QFileInfo info(file);
    mName = info.completeBaseName();
    mExtension = info.suffix().toLower();
    mLocation = info.dir().path();
    mSampleRate = samplerate;
    mChannelCount = channelCount;
    mLengthMs = lengthMs;
    mFormat = format;
    makeDirty();
}
    

/*********************************
            Subsound
**********************************/

bool Subsound::serialize(QXmlStreamWriter *writer) const
{
    if (isEmpty())
    {
        PRINT_MSG("Empty subsound not saved");
        Q_ASSERT(false);
        return true;
    }

//  <subsound>
    writer->writeStartElement("subsound");

    // verify that only 'per subsound' flags have been overriden
    BuildFlags buildFlagMask = mBuildFlagOverridesMask;
    Q_ASSERT( (buildFlagMask & (~FSBANK_BUILD_OVERRIDE_MASK)) == 0 );
    buildFlagMask.mask(FSBANK_BUILD_OVERRIDE_MASK);    

    if (buildFlagMask != 0 || mSpeakerMap != 0)
    {
//      <flags>
        writer->writeStartElement("flags");

        // Speaker Map
        if (mSpeakerMap != FSBANK_SPEAKERMAP_DEFAULT)
        {
            writer->writeEmptyElement(modeFlagToString(mSpeakerMap));
        }

        // Build flags
        QList<FSBANK_BUILDFLAGS> addFlags;
        QList<FSBANK_BUILDFLAGS> removeFlags;

        for (int i = 0; i < sizeof(FSBANK_BUILDFLAGS) * BITS_PER_BYTE; ++i)
        {
            FSBANK_BUILDFLAGS flag = (1 << i);

            if (buildFlagMask.get(flag))
            {
                if(mBuildFlagOverrides.get(flag))
                {
                    addFlags.push_back(flag);
                }
                else
                {
                    removeFlags.push_back(flag);
                }
            }
        }

        if (!addFlags.isEmpty())
        {
            foreach (FSBANK_BUILDFLAGS flag, addFlags)
            {
//          <add>
                writer->writeStartElement("add");
                writer->setAutoFormatting(false);
                writer->writeEmptyElement(buildFlagToString(flag));
//          </add>
                writer->writeEndElement();
                writer->setAutoFormatting(true);
            }
        }
        
        if (!removeFlags.isEmpty())
        {
//          <remove>
            foreach (FSBANK_BUILDFLAGS flag, removeFlags)
            {
                writer->writeStartElement("remove");
                writer->setAutoFormatting(false);
                writer->writeEmptyElement(buildFlagToString(flag));
                writer->writeEndElement();
                writer->setAutoFormatting(true);
            }
//          <remove>
        }
        
//      </flags>
        writer->writeEndElement();
    }

    if (!serializeChildren(writer))
    {
        return false;
    }

//  </subsound>
    writer->writeEndElement();
    return true;
}


bool Subsound::deserialize(XmlStreamIterator &itr)
{
//  <subsound>
    XML_ASSERT(itr.name() == "subsound");

    for(;;)
    {
        XmlStreamIterator::TYPE type = ++itr;
        if (type == XmlStreamIterator::TYPE_TEXT)
        {
            XML_ASSERT(itr.name() == "file");
            
            if ( !addFile(itr.value()) )
            {
                //not an xml format error!
                PRINT_WARN( "Couldn't add file '%s' to subsound", itr.value().toAscii().constData() );
            }
        }
        else if (type == XmlStreamIterator::TYPE_BLOCKSTART)
        {
//      <flags>
            XML_ASSERT_X(itr.name() == "flags", "Unrecognised block '%s' started, expected 'flags' block", itr.name().toAscii().constData());

            for (;;)
            {
                XmlStreamIterator::TYPE type = ++itr;
//          </modeflag>
                if (type == XmlStreamIterator::TYPE_TAG)
                {
                    FSBANK_SPEAKERMAP map = stringToModeFlag(itr.value());
                    XML_ASSERT(map != 0);
                    mSpeakerMap = map;
                }
                // Build flags
                else if (type == XmlStreamIterator::TYPE_BLOCKSTART)
                {
//          <add>
                    if (itr.name() == "add")
                    {
//              </buildflag>
                        while (++itr == XmlStreamIterator::TYPE_TAG)
                        {
                            FSBANK_BUILDFLAGS flag = stringToBuildFlag( itr.value() );
                            XML_ASSERT_X(flag != 0, "unknown flag '%s'", itr.value().toAscii().constData());

                            overrideBuildFlag(flag, true);
                        }
//          <add/>
                        XML_ASSERT( (itr.type() == XmlStreamIterator::TYPE_BLOCKEND) && 
                                    (itr.name() == "add") );
                    }
//          <remove>
                    else if (itr.name() == "remove")
                    {
                        while (++itr != XmlStreamIterator::TYPE_BLOCKEND)
                        {
//              </buildflag>
                            FSBANK_BUILDFLAGS flag = stringToBuildFlag( itr.value() );
                            XML_ASSERT_X(flag != 0, "unknown flag '%s'", itr.value().toAscii().constData());
                            
                            overrideBuildFlag(flag, false);
                        }
//          <remove/>
                        XML_ASSERT( (itr.type() == XmlStreamIterator::TYPE_BLOCKEND) && 
                                    (itr.name() == "remove") );
                    }
                    else
                    {
                        XML_ASSERT(false);
                    }
                }
                else if (type == XmlStreamIterator::TYPE_BLOCKEND)
                {
//      </flags>
                    XML_ASSERT(itr.name() == "flags");
                    break;
                }
                else
                {
                    XML_ASSERT(false);
                }
            }
        }
        else if (type == XmlStreamIterator::TYPE_BLOCKEND)
        {
//  </subsound>
            XML_ASSERT(itr.name() == "subsound");
            makeClean();
            return (!isEmpty());
        }
        else
        {
            XML_ASSERT(false);
        }
    }
}


bool Subsound::addFile(const QString& path)   
{ 
    int samplerate = 0;
    int channelCount = 0;
    int lengthMs = 0;
    FMOD_SOUND_FORMAT format = FMOD_SOUND_FORMAT_NONE;
    if (!SoundFileValidator::instance().isValid(path, &samplerate, &channelCount, &lengthMs, &format))
    {
        return false;
    }
    addFileInternal(path, samplerate, channelCount, lengthMs, format);
    return true;
}


void Subsound::addFileInternal(const QString& path, int samplerate, int channelCount, int lengthMs, FMOD_SOUND_FORMAT format)
{    
    SourceFile *sourceFile = newItem();
    Q_ASSERT(sourceFile != NULL);
    sourceFile->setFile(QFile(path), samplerate, channelCount, lengthMs, format);
    makeDirty();
}


/*
    QTreeView interface
*/

int Subsound::childCount() const
{
    if (isInterleaved())
    {
        return size(); 
    }
    else
    {
        /*
            A non interleaved sound should display source file data inline with subsound data
        */
        return 0;
    }
}


const QString& Subsound::fileName() const
{
    if (isInterleaved())
    {
        // the effective name of an interleaved
        // subsound is the name of the first
        // source file.
        SourceFile *file = at(0);
        return file->fileName();
    }
    else if ( size() == 1 )
    {
        SourceFile *file = at(0);
        return file->fileName();
    }
    
    return EMPTY;
}

const QString& Subsound::fileType() const
{
    if ( size() == 1 )
    {
        SourceFile *file = at(0);
        return file->fileType();
    }
    
    return EMPTY;
}

float Subsound::fileSizeCurrent() const
{
    float sum = 0.f;
    for(const_iterator itr = begin();
        itr != end();
        ++itr)
    {
        sum += (*itr)->fileSizeCurrent();
    }
    return sum;
}

const QString& Subsound::fileLocation() const
{
    if ( size() == 1 )
    {
        SourceFile *file = at(0);
        return file->fileLocation();
    }
    
    return EMPTY;
}

int Subsound::sampleRate() const
{
    if ( size() != 0 )
    {
        SourceFile *file = at(0);
        return file->sampleRate();
    }
    
    return 0;
}

int Subsound::length_ms() const
{
    int maximum = 0;
    for(const_iterator itr = begin();
        itr != end();
        ++itr)
    {
        int current = (*itr)->length_ms();
        if (maximum < current) maximum = current;
    }
    return maximum;
}

int Subsound::channelCount() const
{
    int sum = 0;
    for(const_iterator itr = begin();
        itr != end();
        ++itr)
    {
        sum += (*itr)->channelCount();
    }
    return sum;
}

FMOD_SOUND_FORMAT Subsound::format() const
{
    if ( size() != 0 )
    {
        SourceFile *file = at(0);
        return file->format();
    }
    
    return FMOD_SOUND_FORMAT_NONE;
}

/*********************************
            SoundProfile
**********************************/
bool SoundProfile::serialize(QXmlStreamWriter *writer) const
{
//  <profile>
    writer->writeStartElement("profile");

    writer->writeTextElement("format", formatToString(mFormat));

    // don't need 'quality' for samplerate based formats
    if (getFormatType(mFormat) != FSBANK_FORMATTYPE_SAMPLERATE)
    {
        writer->writeTextElement("quality", QString::number(mQuality));
    }

    if (mBuildFlags != FSBANK_BUILD_DEFAULT)
    {
//      <flags>
        writer->writeStartElement("flags");

        for (int i = 0; i < sizeof(FSBANK_BUILDFLAGS) * BITS_PER_BYTE; ++i)
        {
            FSBANK_BUILDFLAGS flag = (1 << i);
            if (mBuildFlags.get(flag))
            {
//          <flagname/>
                writer->writeEmptyElement(buildFlagToString(flag));
            }
        }
//      </flags>
        writer->writeEndElement();
    }

//  </profile>
    writer->writeEndElement();

    //hack to de-constify allowing call to makeClean
    const_cast<SoundProfile*>(this)->makeClean();
    return true;
}


bool SoundProfile::deserialize(XmlStreamIterator &itr)
{
//  <profile>
    XML_ASSERT(itr.name() == "profile");

    for(;;)
    {
        XmlStreamIterator::TYPE type = ++itr;
        if (type == XmlStreamIterator::TYPE_TEXT)
        {
            if(itr.name() == "format")
            {
                mFormat = stringToFormat(itr.value());
            }
            else if(itr.name() == "quality")
            {
                int quality = itr.value().toInt();
                XML_ASSERT(MIN_QUALITY <= quality && 
                           quality <= MAX_QUALITY );
                mQuality = quality;
            }
        }
        else if (type == XmlStreamIterator::TYPE_BLOCKSTART)
        {
            XML_ASSERT(itr.name() == "flags");            
//      <flags>
            while ( ++itr != XmlStreamIterator::TYPE_BLOCKEND )
            {
                FSBANK_BUILDFLAGS flag = stringToBuildFlag( itr.value() );
                if(flag == FSBANK_BUILD_DEFAULT)
                {
                    XML_WARN("unknown flag '%s'", itr.value().toAscii().constData());
                }
                mBuildFlags.set(flag, true);
            }
//      </flags>
            XML_ASSERT(itr.name() == "flags");
        }
        else if (type == XmlStreamIterator::TYPE_BLOCKEND)
        {
            //done!
            XML_ASSERT(itr.name() == "profile");
            makeClean();
            return validate();
        }
        else
        {
            XML_ASSERT(false);
        }
    }
//  </profile>
}


bool SoundProfile::validate() const
{
    CHECK_BOOL(MIN_QUALITY <= mQuality &&
               mQuality <= MAX_QUALITY );

    CHECK_BOOL(FSBANK_FORMAT_PCM <= mFormat &&
               mFormat <= FSBANK_FORMAT_MAX );

    return true;
}




/*********************************
            SoundBank
**********************************/

Subsound* SoundBank::addSubsound(QString path) 
{
    int samplerate = 0;
    int channelCount = 0;
    int lengthMs = 0;
    FMOD_SOUND_FORMAT format = FMOD_SOUND_FORMAT_NONE;
    if (!SoundFileValidator::instance().isValid(path, &samplerate, &channelCount, &lengthMs, &format))
    {
        int lastForwardSlash = path.lastIndexOf('/');
        int lastBackSlash = path.lastIndexOf('\\');

        int lastSlash = (lastForwardSlash > lastBackSlash) ? lastForwardSlash : lastBackSlash;
        QString fileName = path.right(path.size() - lastSlash - 1);

        PRINT_ERR("invalid file: '%s'", fileName.toAscii().constData());
        return NULL;
    }
    Subsound *subsound = newItem();
    Q_ASSERT(subsound != NULL);
    subsound->addFileInternal(path, samplerate, channelCount, lengthMs, format);
    makeDirty();
    return subsound;
}

bool SoundBank::serialize(QXmlStreamWriter *writer) const
{
    // don't serialize an invalid soundbank
    if (!validate()) { return false; }

//  <soundbank>
    writer->writeStartElement("soundbank");

    writer->writeTextElement( "file_name", outputFilePath() );
    if (!mEncryptionKey.isEmpty())
    {
        writer->writeTextElement("encryption_key", mEncryptionKey);
    }

    CHECK_BOOL(mProfile.serialize(writer));

//      <content>    
    writer->writeStartElement("content");
    CHECK_BOOL(serializeChildren(writer));
//      </content>
    writer->writeEndElement();

//  </soundbank>
    writer->writeEndElement();

    //hack to de-constify allowing call to makeClean
    const_cast<SoundBank*>(this)->makeClean();    
    return true;
}


bool SoundBank::deserialize(XmlStreamIterator &itr)
{
    XML_ASSERT(itr.name() == "soundbank");
    for(;;)
    {
        XmlStreamIterator::TYPE type = ++itr;
        if (type == XmlStreamIterator::TYPE_TEXT)
        {
            if(itr.name() == "file_name")
            {
                setOutputFilePath( itr.value() );
            }
            else if(itr.name() == "encryption_key")
            {
                mEncryptionKey = itr.value();
            }
        }
        else if (type == XmlStreamIterator::TYPE_BLOCKSTART)
        {
            if( itr.name() == "profile")
            {
                mProfile.deserialize(itr);
            }
            else if( itr.name() == "content")
            {
    //      <content>
                while ( ++itr != XmlStreamIterator::TYPE_BLOCKEND )
                {
                    Subsound *subsound = newItem();
                    if ( !subsound->deserialize(itr) )
                    {
                        //PAS XML_WARN("could not load subsound", itr.value().toAscii().constData());
                        deleteItem(subsound);
                    }
                }
    //      </content>
                XML_ASSERT(itr.name() == "content");
            }
        }
        else if(type == XmlStreamIterator::TYPE_BLOCKEND)
        {
            //done!
            XML_ASSERT(itr.name() == "soundbank");
            makeClean();
            return validate();
        }
        else
        {
            XML_ASSERT(false);
        }
    }
}

void SoundBank::setOutputFilePath(const QString& filePath)
{
    //todo: is this cleanPath needed?
    QString cleanPath = QDir::cleanPath(filePath);
    if ( QDir(cleanPath).exists() )
    {
        //filePath is an existing directory
        setMember(mOutputLocation, filePath);
        return;
    }

    //if the path contains slashes the directory is everything left of the last slash
    int lastSlash = cleanPath.lastIndexOf('/');

    if (lastSlash != -1)
    {
        setMember(mOutputLocation, cleanPath.left(lastSlash));
    }
    else
    {
        mOutputLocation = "";
    }

    int firstDot = filePath.indexOf('.', lastSlash);
    if (firstDot == -1)
    {
        //no extension
        setMember(mOutputName, cleanPath.right(cleanPath.length() - lastSlash - 1));
    }
    else
    {
        int fileChars = firstDot - lastSlash - 1;
        setMember(mOutputName, cleanPath.mid(lastSlash + 1, fileChars));
        int extensionChars = cleanPath.length() - firstDot - 1;
        setMember(mOutputExtension, cleanPath.right(extensionChars));
    }
}

QString SoundBank::outputFilePath() const
{
    QString path = "";
    if ( !mOutputLocation.isEmpty() )
    {
        path += mOutputLocation + '/';
    }
    path += mOutputName;

    if ( !mOutputExtension.isEmpty() )
    {
        if (!mOutputName.contains(QString(".") + mOutputExtension))
        {
            path += '.' + mOutputExtension;
        }
    }
    return path;
}

bool SoundBank::validate() const
{
    if (mOutputName.isEmpty())
    {
        PRINT_WARN("No output file name specified for this soundbank");
        return false;
    }

    if (isEmpty())
    {
        PRINT_WARN("soundbank contains no subsounds");
        return false;
    }

    return mProfile.validate();
}

void SoundBank::unload()
{
    Workspace::instance().unloadSoundBank(this);
}

bool SoundBank::save(const QString& path)
{
    return Workspace::instance().saveSoundBank(this, path);
}

#if 0//feature not implemented
bool SoundBank::containsSourceFileName(const QString& fileName) //feature not implemented
{
    for(int i = 0; i < count(); ++i)
    {
        if (!fileName.compare(at(i)->fileName())) { return true; }
    }
    return false;
}
#endif


} //FSBANK