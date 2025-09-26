#include "workspace.hpp"

#include "sound_bank.hpp"
#include "xml_stream_iterator.hpp"

#include <QTextStream>
#include <QStringList>
#include <QFile>
#include <QRegExp>
#include <QFileInfo>
#include <QDir>

namespace FSBANK
{



SoundBank* Workspace::loadSoundBank(const QString& path)
{
    SoundBank *newBank = createSoundBank();
    Q_ASSERT(newBank != NULL);

	bool success = true;
	if ((path.endsWith(".lst", Qt::CaseInsensitive)) || (path.endsWith(".txt", Qt::CaseInsensitive)))
	{
		success = loadFromList(path, newBank);
	}
	else
	{
		success = loadFromXml(path, newBank);
	}

	if (!success)
	{
        deleteItem(newBank);
		newBank = NULL;
	}

    return newBank;
}

bool Workspace::loadFromList(const QString& path, SoundBank* bank)
{
    QFile file(path);
    file.open(QIODevice::ReadOnly | QIODevice::Text);
    if (!file.isOpen())
    {
        return NULL;
    }

    /*
        Get path of list file for later
    */
    QFileInfo f(path);
    QString listFilePath = f.absolutePath();

	/*
	    Derive soundbank name from list file name
	*/
	QString newPath = path;
	newPath.chop(3);
	newPath.append(SOUNDBANK_FILE_EXTENSION);
	bank->setOutputFilePath(newPath);

	QTextStream reader(&file);

	QString line = reader.readLine();
	while (!line.isEmpty())
	{
		QStringList data = line.split(",", QString::SkipEmptyParts);
		
        QString fileToAdd = data[0];
        QFileInfo fileToAddInfo(fileToAdd);
        
        /*
            Files in a list file can be absolute or relative. If they're relative then 
            they're relative to the list file, in which case we need to work out the 
            absolute path.
        */
        if (!fileToAddInfo.isAbsolute())
        {
            fileToAdd = listFilePath + QDir::separator() + fileToAdd;
            fileToAddInfo.setFile(fileToAdd);
            fileToAdd = fileToAddInfo.canonicalFilePath();
        }
        
        Subsound *subsound = bank->addSubsound(fileToAdd);
        
		if ( subsound == NULL )
		{
			PRINT_WARN("failed to load '%s'", data[0].toAscii().constData());
			//TODO: prompt user to ask if we should continue
            continue;
		}

        QRegExp rx("quality=(\\d+)");
        int index = data.indexOf(rx);
        if (index != -1)
        {
            float quality = rx.cap(1).toFloat();
            subsound->setOverrideQuality(quality);
        }

        if ( data.contains("fsound_loop_off") )
        {
            subsound->setDontLoop(true);
        }
		line = reader.readLine();
	}

	return true;
}

bool Workspace::loadFromXml(const QString& path, SoundBank* bank)
{
    QFile file(path);
    file.open(QIODevice::ReadOnly | QIODevice::Text);
    if (!file.isOpen())
    {
        return NULL;
    }

    QXmlStreamReader reader(&file);
    reader.setNamespaceProcessing(false);

    XmlStreamIterator itr(&reader);
//  <soundbank>
    if (++itr != XmlStreamIterator::TYPE_BLOCKSTART ||
        itr.name() != "soundbank")
    {
        PRINT_ERR("[XML] near line %u, expected beginning 'Soundbank' block", itr.line());
        return false;
    }

    if (!bank->deserialize(itr))
    {
        return false;
    }
    
//  </soundbank>
    if (itr.name() != "soundbank")
    {
        PRINT_ERR("[XML] near line %u, expected end of 'Soundbank' block", itr.line());
        return false;
    }

	return true;
}

bool Workspace::saveSoundBank(const SoundBank *bank, const QString& path)
{
    QFile file(path);
    file.open(QIODevice::WriteOnly | QIODevice::Text);
    if (!file.isOpen())
    {
        Q_ASSERT(false);
        return false;
    }
    QXmlStreamWriter writer(&file);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(4);
    writer.writeStartDocument();

    bool result = bank->serialize(&writer);

    writer.writeEndDocument();
    file.close();
    if (!result)
    {
        file.remove();
    }
    return result;
}


bool Workspace::loadProfile(SoundProfile* profile, const QString& path)
{
    QFile file(path);
    
    file.open(QIODevice::ReadOnly | QFile::Text);
    if (!file.isOpen())
    {
        PRINT_ERR("file not found '%s'", path.toAscii().constData() );
        Q_ASSERT(false);
        return false;
    }

    QXmlStreamReader reader(&file);
    reader.setNamespaceProcessing(false);
    SoundProfile temp;

    XmlStreamIterator itr(&reader);

//  <profile>
    if (++itr != XmlStreamIterator::TYPE_BLOCKSTART ||
        itr.name() != "profile")
    {
        return false;
    }

    if (!temp.deserialize(itr))
    {            
        file.close();
        return false;
    }
    
//  </profile>
    if (itr.name() != "profile")
    {
        file.close();
        return false;
    }

    if (Workspace::instance().isEmpty())
    {
        Q_ASSERT(false);
        return false;
    }

    profile->clone(temp);

    return true;
}

bool Workspace::saveProfile(const SoundProfile& profile, const QString& path)
{
    QFile file(path);
    file.open(QIODevice::WriteOnly);
    if (!file.isOpen())
    {
        Q_ASSERT(false);
        return false;
    }
    QXmlStreamWriter writer(&file);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(4);
    writer.writeStartDocument();

    bool result = profile.serialize(&writer);

    writer.writeEndDocument();
    file.close();

    if (!result)
    {
        file.remove();
    }

    return result;
}


} //FSBANK