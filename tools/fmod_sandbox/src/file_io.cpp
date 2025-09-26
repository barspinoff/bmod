#include "file_io.h"
#include "log_manager.h"
#include "sound_manager.h"
#include <QDomDocument>
#include <QFileDialog>
#include <QMessageBox>
#include <QHash>
#include <QSettings>
#include <QStandardItemModel>

// Restore Window Config
#include <QFile>

FileIO::FileIO(QObject *parent) : QObject(parent)
{

}

FileIO::~FileIO()
{

}    

bool FileIO::saveAsSandboxProject()
{
    if(getSaveFilePath(&mCurrentFileName))
    {
        return save();
    }

    return false;
}

bool FileIO::saveSandboxProject()
{
    if(!mCurrentFileName.isEmpty())
    {
        return save();        
    }
    else
    {
        return saveAsSandboxProject();
    }
}


bool FileIO::getSaveFilePath(QString *path)
{
    QString suggestedFileName(mCurrentFileName);

    if (suggestedFileName.isEmpty())
    {
        suggestedFileName = "/untitled.fsp";
    }

    suggestedFileName.prepend("/media");

    *path = QFileDialog::getSaveFileName(0,
       "Save FMOD Sandbox Project", suggestedFileName, "FMOD Sandbox Project (*.fsp)");

    if (path->compare("") == 0)
    {
        return false; //This means dialog was closed??
    }
    else
    {
        if (!path->endsWith(".fsp"))
        {
            path->append(".fsp");
        }
        return true;
    }
}

void FileIO::loadSandboxProjectDialog()
{
    mCurrentFileName = QFileDialog::getOpenFileName(0,
       "Load FMOD Sandbox Project", "/media", "FMOD Sandbox Project (*.fsp)");

    loadSandboxProject(mCurrentFileName);
}

bool FileIO::loadSandboxProject(QString fileName)
{
    QDomDocument doc("SandboxProject");
    QDomElement root;
    QDomElement projectSettings;
    QDomElement soundProjects;
    QDomElement soundEmitters;
    QDomElement reverbs;
    QDomNode    itr;

    mCurrentFileName = fileName;
    
    if (mCurrentFileName.isEmpty()) //User clicked cancel
    {
        return false;
    }

    QFile file;
    file.setFileName(mCurrentFileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        // TODO: write error to notification area
        LogManager::getSingleton()->logPrint(QString("File not found: %0").arg(mCurrentFileName), Log_Error);
        return false;
    }
    QString errorMsg;
    int line, col;
    if (!doc.setContent(&file, false, &errorMsg, &line, &col)) 
    {
        file.close();
        // TODO: write error to notification area
        LogManager::getSingleton()->logPrint(errorMsg, Log_Error);
        return false;
    }
    file.close();


    if (!SoundManager::getSingleton()->unloadAllProjects())
    {
        // error occured when unloading 
        LogManager::getSingleton()->logPrint("Error occured while unloading");
        return false;
    }


    root = doc.documentElement();

    /*
        Load Project Settings
        (Doppler, Rolloff & Distance Factor)
    */
    projectSettings = root.firstChildElement("ProjectSettings");
    if (projectSettings.hasAttributes())
    {
        float doppler, distance, rolloff;
        doppler  = projectSettings.attributeNode("DopplerScale").value().toFloat();
        distance = projectSettings.attributeNode("DistanceFactor").value().toFloat();
        rolloff  = projectSettings.attributeNode("RolloffScale").value().toFloat();
        SoundManager::getSingleton()->set3DSoundProperties(doppler, distance, rolloff);
    }
    else
    {
        SoundManager::getSingleton()->set3DSoundProperties(1.0f, 1.0f, 1.0f);
    }
    
    soundProjects = root.firstChildElement("SoundProjects");
    itr = soundProjects.firstChild();
    while (!itr.isNull())
    {
        QDomElement current = itr.toElement();
        if (!current.isNull())
        {
            QString filePath = current.attributeNode("FilePath").value();
            if (!SoundManager::getSingleton()->loadProject(filePath))
            {
                /*
                    FEV was not found: prompt to locate
                */
                if (QMessageBox::No == QMessageBox::warning(0, "Filename not found", 
                    "One of the fev files specified by this project was "
                    "not found. Would you like to locate it?", QMessageBox::Yes | QMessageBox::No))
                {
                    // log error
                    LogManager::getSingleton()->logPrint(QString("Error loading FEV: %0").arg(filePath), Log_Error);
                    return false;
                }

                QString suggestedFileName = filePath.section('/', -1); //TODO: check if character found
                
                QString newFilePath = QFileDialog::getOpenFileName(0, QString("Locate File \"%0\"").arg(suggestedFileName), 
                    suggestedFileName, "FMOD Designer Project (*.fev)");
                if (!newFilePath.isEmpty()) //user didn't click cancel
                {
                    QString newFileName = newFilePath.section('/', -1);
                    if (newFileName.compare(suggestedFileName)) // File name is different to the expected file
                    {
                        if (QMessageBox::No == QMessageBox::warning(0, "Filename mismatch", "The file you have selected has a different name to the original, "
                                                                           "loading different media may cause errors. Do you want to continue?", QMessageBox::Yes | QMessageBox::No))
                        {
                            // log error
                            LogManager::getSingleton()->logPrint(QString("Error loading FEV: %0").arg(filePath), Log_Error);
                            return false;
                        }
                    }
                    SoundManager::getSingleton()->loadProject(newFilePath);
                }
                else
                {
                    // error loading FEV
                    LogManager::getSingleton()->logPrint(QString("Error loading FEV: %0").arg(filePath), Log_Error);
                    return false;
                }
            }
        }
        itr = itr.nextSibling();
    }

    soundEmitters = root.firstChildElement("SoundEmitters");
    itr = soundEmitters.firstChild();
    if (itr.isNull()) 
    {
        soundEmitters = root.firstChildElement("SoundNodes");
        itr = soundEmitters.firstChild();
        if (!itr.isNull()) //Old naming "Sound Nodes"
        {
            LogManager::getSingleton()->logPrint("Warning this is an old sandbox project", Log_Warning);
        }
    }

    while (!itr.isNull())
    {
        QDomElement currentSoundEmitter = itr.toElement();

        if (!currentSoundEmitter.isNull())
        {
            QDomElement       properties;
            QString           eventPath         = QString("");
            QString           emitterName       = QString("");
            Ogre::Vector3     position          = Ogre::Vector3::ZERO;
            int               isPlaying         = 0;
            Ogre::Quaternion  orientation       = Ogre::Quaternion::IDENTITY;

            // Movement Variables
            MovementType        moveMode        = NO_MOVEMENT;
            float               moveSpeed       = 0;    
            bool                isMoving        = false; 

            // Line Movement
            Ogre::Vector3       endPoint        = Ogre::Vector3::ZERO;
            Ogre::Vector3       startPoint      = Ogre::Vector3::ZERO;

            // Circular Movement
            Ogre::Vector3       centrePoint     = Ogre::Vector3::ZERO;
            float               radius          = 0.001;


            eventPath = currentSoundEmitter.attributeNode("EventPath").value();
            emitterName = currentSoundEmitter.attributeNode("EmitterName").value();

            properties = currentSoundEmitter.firstChildElement("State");
            if (!properties.isNull())
            {
                isPlaying = properties.attributeNode("State").value().toInt();
            }

            properties = currentSoundEmitter.firstChildElement("Position");
            if (!properties.isNull()) 
            {
                position.x = properties.attributeNode("X").value().toFloat();
                position.y = properties.attributeNode("Y").value().toFloat();
                position.z = properties.attributeNode("Z").value().toFloat();
            }

            properties = currentSoundEmitter.firstChildElement("Orientation");
            if (!properties.isNull())
            {
                orientation.w = properties.attributeNode("W").value().toFloat();
                orientation.x = properties.attributeNode("X").value().toFloat();
                orientation.y = properties.attributeNode("Y").value().toFloat();
                orientation.z = properties.attributeNode("Z").value().toFloat();
            }

            properties = currentSoundEmitter.firstChildElement("Movement");
            if (!properties.isNull())
            {
                isMoving = (0 != properties.attributeNode("isMoving").value().toInt());
                moveMode = ((MovementType)(properties.attributeNode("moveMode").value().toInt())); 
                moveSpeed = properties.attributeNode("moveSpeed").value().toFloat();

                if (moveMode == PATH_LINE)
                {
                    startPoint.x = properties.attributeNode("startX").value().toFloat();
                    startPoint.y = properties.attributeNode("startY").value().toFloat();
                    startPoint.z = properties.attributeNode("startZ").value().toFloat();
                    endPoint.x = properties.attributeNode("endX").value().toFloat();
                    endPoint.y = properties.attributeNode("endY").value().toFloat();
                    endPoint.z = properties.attributeNode("endZ").value().toFloat();
                }
                else if (moveMode == PATH_CIRCLE)
                {
                    centrePoint.x = properties.attributeNode("centreX").value().toFloat();
                    centrePoint.y = properties.attributeNode("centreY").value().toFloat();
                    centrePoint.z = properties.attributeNode("centreZ").value().toFloat();
                    radius = properties.attributeNode("radius").value().toFloat();
                }
            }


            SoundEmitter *newSoundEmitter = SoundManager::getSingleton()->createSoundEmitter(eventPath);

            if (!newSoundEmitter)
            {
                LogManager::getSingleton()->logPrint("Error loading emitter", Log_Error);
                return false;
            }

            if (!emitterName.isEmpty())
            {
                SoundManager::getSingleton()->setSoundEmitterName(newSoundEmitter, emitterName);
            }

            if (isPlaying != STATE_STOPPED)
            {
                newSoundEmitter->play();
            }
            else
            {
                newSoundEmitter->stop();
            }
            newSoundEmitter->setPosition(&position);
            newSoundEmitter->setRotation(orientation);
            
            if (moveMode != NO_MOVEMENT)
            {
                if (moveMode == PATH_LINE)
                {
                    newSoundEmitter->setPathLine(startPoint, endPoint);
                }
                
                if (moveMode == PATH_CIRCLE)
                {
                    newSoundEmitter->setPathCircle(centrePoint, radius);
                }

                newSoundEmitter->setMoveSpeed(moveSpeed);
                newSoundEmitter->setIsMoving(isMoving);
            }
            
        }
        itr = itr.nextSibling();
    }
    
    reverbs = root.firstChildElement("Reverbs");
    if (reverbs.hasAttributes())
    {
        QString systemPreset = reverbs.attributeNode("SystemReverb").value();
        SoundManager::getSingleton()->setSystemReverb(systemPreset);
        bool enabled = (0 != reverbs.attributeNode("SystemReverbEnabled").value().toInt());
        SoundManager::getSingleton()->setSystemReverbEnabled(enabled);

        //add 3D reverbs here!!
    }


    appendRecentFiles(mCurrentFileName);    

    return true;
}


bool FileIO::save()
{
    /*
        Build the required structure
    */
    {
        QDomDocument doc("SandboxProject");

        QDomElement root          = doc.createElement("Sandbox");
        doc.appendChild(root);

        QDomElement projectSettings = doc.createElement("ProjectSettings");
        root.appendChild(projectSettings);

        QDomElement soundProjects = doc.createElement("SoundProjects");
        root.appendChild(soundProjects);

        QDomElement soundEmitters = doc.createElement("SoundEmitters");
        root.appendChild(soundEmitters);

        QDomElement reverbs = doc.createElement("Reverbs");
        root.appendChild(reverbs);

    /*
        Save Global Settings
        (Doppler + Rolloff + Distance Factor)
    */
        {
            float doppler, distance, rolloff;
            SoundManager::getSingleton()->get3DSoundProperties(&doppler, &distance, &rolloff);
            projectSettings.setAttribute("DopplerScale", doppler);
            projectSettings.setAttribute("DistanceFactor", distance);
            projectSettings.setAttribute("RolloffScale", rolloff);
        }


    /*
        Add any sound projects
    */
        QHashIterator<QString, QString> itr(*SoundManager::getSingleton()->getProjectNameToPathMap());
        
        if (!itr.hasNext())
        {
            return false; //no sound projects to save
        }

        do
        {            
            itr.next();
            QDomElement currentSoundProject = doc.createElement("SoundProject");
            currentSoundProject.setAttribute("FilePath", ( itr.value() ));
            soundProjects.appendChild(currentSoundProject);
        } while(itr.hasNext());


    /*
        Add any sound emitters
    */
        QStandardItem *soundEmitterListRoot = (SoundManager::getSingleton()->getSoundEmitterList()->invisibleRootItem());


        int max = soundEmitterListRoot->rowCount();

        for (int count = 0; count < soundEmitterListRoot->rowCount(); count++)
        {
            QDomElement currentSoundEmitter = doc.createElement("SoundEmitter");

            QString             eventPath       = QString("");
            QString             emitterName     = QString("");
            Ogre::Vector3       position        = Ogre::Vector3::ZERO;
            PlayState           isPlaying       = STATE_STOPPED;
            Ogre::Quaternion    orientation     = Ogre::Quaternion::IDENTITY;

            // Movement Variables
            MovementType        moveMode        = NO_MOVEMENT;
            float               moveSpeed       = 0;    
            bool                circularPath    = false;  
            bool                isMoving        = false; 

            // Line Movement
            Ogre::Vector3       endPoint        = Ogre::Vector3::ZERO;
            Ogre::Vector3       startPoint      = Ogre::Vector3::ZERO;

            // Circular Movement
            Ogre::Vector3       centrePoint     = Ogre::Vector3::ZERO;
            float               radius          = 0;


            SoundEmitter *soundEmitter = SoundManager::getSingleton()->getSoundEmitterByName(soundEmitterListRoot->child(count,0)->text());

            soundEmitter->getFMODEventPath(&eventPath);
            soundEmitter->getName(&emitterName);
            soundEmitter->getPosition(&position);
            soundEmitter->getRotation(&orientation);
            soundEmitter->isPlaying(&isPlaying);
            soundEmitter->getMovementMode(&moveMode);

            if(moveMode != NO_MOVEMENT)
            {   
                soundEmitter->getPosition(&position); 
                soundEmitter->getMoveSpeed(&moveSpeed);
                soundEmitter->isMoving(&isMoving);
                if (moveMode == PATH_LINE)
                {
                    soundEmitter->getPathLine(&startPoint, &endPoint);
                }
                else if (moveMode == PATH_CIRCLE)
                {
                    soundEmitter->getPathCircle(&centrePoint, &radius);
                }
            }

            currentSoundEmitter.setAttribute("EventPath", eventPath);
            currentSoundEmitter.setAttribute("EmitterName", emitterName);
            soundEmitters.appendChild(currentSoundEmitter);


            /*
                Add state element (isPlaying)
            */
            {
                QDomElement stateElement = doc.createElement("State");
                stateElement.setAttribute("State", isPlaying);
                currentSoundEmitter.appendChild(stateElement);
            }
            
            /*
                Add optional position element
            */
            if (position != Ogre::Vector3::ZERO)
            {
                QDomElement positionElement = doc.createElement("Position");
                positionElement.setAttribute("X", position.x);
                positionElement.setAttribute("Y", position.y);
                positionElement.setAttribute("Z", position.z);
                currentSoundEmitter.appendChild(positionElement);
            }

            /*
                Add optional orientation element
            */
            if (orientation != Ogre::Quaternion::IDENTITY)
            {
                QDomElement orientationElement = doc.createElement("Orientation");
                orientationElement.setAttribute("W", orientation.w);
                orientationElement.setAttribute("X", orientation.x);
                orientationElement.setAttribute("Y", orientation.y);
                orientationElement.setAttribute("Z", orientation.z);
                currentSoundEmitter.appendChild(orientationElement);
            }

            /*
                Add optional path-based movement information.
            */
            if (moveMode != NO_MOVEMENT)
            {
                QDomElement movementElement = doc.createElement("Movement");

                movementElement.setAttribute("isMoving", isMoving);
                movementElement.setAttribute("moveMode", (int)moveMode);
                movementElement.setAttribute("moveSpeed", moveSpeed);

                if (moveMode == PATH_LINE)
                {
                    movementElement.setAttribute("startX", startPoint.x);
                    movementElement.setAttribute("startY", startPoint.y);
                    movementElement.setAttribute("startZ", startPoint.z);
                    movementElement.setAttribute("endX", endPoint.x);
                    movementElement.setAttribute("endY", endPoint.y);
                    movementElement.setAttribute("endZ", endPoint.z);
                }
                else if (moveMode == PATH_CIRCLE)
                {
                    movementElement.setAttribute("centreX", centrePoint.x);
                    movementElement.setAttribute("centreY", centrePoint.y);
                    movementElement.setAttribute("centreZ", centrePoint.z);
                    movementElement.setAttribute("radius", radius);
                }

                currentSoundEmitter.appendChild(movementElement);
            }    
        }

        {
            QString systemPreset = SoundManager::getSingleton()->getSystemReverb();
            reverbs.setAttribute("SystemReverb", systemPreset);
            bool enabled = SoundManager::getSingleton()->getSystemReverbEnabled();
            reverbs.setAttribute("SystemReverbEnabled", enabled);
        }



        //save file 'mCurrentFileName'
        QFile file(mCurrentFileName);
        if (!file.open(QIODevice::WriteOnly))
        {
            return false;
        }
        if (!file.write(doc.toByteArray(4)) )
        {
            file.close();
            return false;
        }
        file.close();

        appendRecentFiles(mCurrentFileName);       

    }
    return true;
}


bool FileIO::appendRecentFiles(const QString& path)
{
    int count;
    QSettings settings("FMOD", "FMOD Sandbox");
    QStringList recentFiles;

    int size = settings.beginReadArray("RECENT_PROJECTS");
    for (count = 0; count < size; ++count)
    {
        settings.setArrayIndex(count);
        recentFiles.append(settings.value("PATH").toString());
    }
    settings.endArray();

    if(!recentFiles.contains(path))
    {
        recentFiles.prepend(path);
    }
    else
    {
        recentFiles.move(recentFiles.indexOf(path), 0);
    }

    settings.beginWriteArray("RECENT_PROJECTS");
    count = 0;
    foreach(QString path, recentFiles)
    {
        settings.setArrayIndex(count++);
        settings.setValue("PATH", path);
    }
    settings.endArray();
    
    emit recentFilesChanged();
    return true;
}

bool FileIO::saveMainWindowState(const QByteArray& state)
{
    QFile file("config.bin");

    if (!file.open(QIODevice::WriteOnly))
    {
        LogManager::getSingleton()->logPrint("Error saving window configuration" ,Log_Warning);
        return false;
    }

    QDataStream out(&file);
    out << state;

    return true;
}

bool FileIO::restoreMainWindowState(QByteArray *state) const
{
    QByteArray *result = new QByteArray;
    QFile file("config.bin");

    if (!file.open(QIODevice::ReadOnly))
    {
        LogManager::getSingleton()->logPrint("Error loading window configuration" ,Log_Warning);
        return false;
    }

    QDataStream in(&file);
    in >> *state;

    return true;
}