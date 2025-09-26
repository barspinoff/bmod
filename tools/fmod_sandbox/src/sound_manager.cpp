#include "sound_manager.h"
#include "log_manager.h"
#include <QSettings>

//------------------------------------------------------------------------------
// Class initialisation / update / clean up
//------------------------------------------------------------------------------
SoundManager *SoundManager::mSingletonInstance = NULL;

SoundManager* SoundManager::getSingleton()
{
    Q_ASSERT(mSingletonInstance != NULL);
    Q_ASSERT(mSingletonInstance->mInitialised == true);

    return mSingletonInstance;
}

SoundManager::SoundManager()
{
    Q_ASSERT(mSingletonInstance == NULL);
    
    mSingletonInstance     = this;
    mInitialised           = false;
    mEventSystem           = NULL;
    mSystem                = NULL;
    mSelectedSoundEmitter  = NULL;
    mSystemReverbName      = "";
    mSystemReverbEnabled   = true;


    OUTPUT_MODE[FMOD_OUTPUTTYPE_AUTODETECT]   = "Auto-detect";
    OUTPUT_MODE[FMOD_OUTPUTTYPE_NOSOUND]      = "No sound";
    OUTPUT_MODE[FMOD_OUTPUTTYPE_WAVWRITER]    = "Wav writer";
#if defined Q_WS_WIN
    OUTPUT_MODE[FMOD_OUTPUTTYPE_DSOUND]       = "DirectSound";
    OUTPUT_MODE[FMOD_OUTPUTTYPE_WINMM]        = "Windows Multimedia";
    OUTPUT_MODE[FMOD_OUTPUTTYPE_ASIO]         = "ASIO";
    OUTPUT_MODE[FMOD_OUTPUTTYPE_WASAPI]       = "WASAPI";
#elif defined Q_WS_MAC
    OUTPUT_MODE[FMOD_OUTPUTTYPE_COREAUDIO]    = "CoreAudio";
#endif
}

bool SoundManager::init()
{
    FMOD_RESULT     result  = FMOD_OK;
    FMOD_INITFLAGS  flags   = FMOD_INIT_NORMAL | FMOD_INIT_3D_RIGHTHANDED | FMOD_INIT_ENABLE_PROFILE | FMOD_INIT_OCCLUSION_LOWPASS | FMOD_INIT_HRTF_LOWPASS;
    
    if (mInitialised)
    {
        return true;
    }
    
    result = FMOD::EventSystem_Create(&mEventSystem);
    ERRCHECK_FATAL(result, false);

    result = FMOD::NetEventSystem_Init(mEventSystem);
    ERRCHECK_FATAL(result, false);

    /*
        Set the speakermode and the user preferences (if set)
    */
    {
        FMOD::System *sys;    
        FMOD_SPEAKERMODE speakermode;

        mEventSystem->getSystemObject(&sys);
        result = sys->getDriverCaps(0, 0, 0, &speakermode);
        ERRCHECK_FATAL(result, false);

        result = sys->setSpeakerMode(speakermode);
        ERRCHECK_FATAL(result, false);
        
        {        
            QSettings    settings("FMOD", "FMOD Sandbox");

            int output = settings.value("OutputIndex", QVariant(-1)).toInt();
            if (output != -1)
            {
                result = sys->setOutput(FMOD_OUTPUTTYPE(output));
                if (result != FMOD_OK)
                {                    
                    LogManager::getSingleton()->logPrint(QString("User specified output mode %0 not set.").arg(OUTPUT_MODE[output]), Log_Warning);
                    LogManager::getSingleton()->logFMODError(result);                    
                }
            }

            int driver = settings.value("DriverIndex", QVariant(-1)).toInt();
            if (driver != -1)
            {
                result = sys->setDriver(driver);
                if (result != FMOD_OK)
                {
                    LogManager::getSingleton()->logPrint(QString("User specified driver index %0 not set.").arg(driver), Log_Warning);
                    LogManager::getSingleton()->logFMODError(result);                    
                }
            }

            unsigned int buffer = settings.value("BufferSize", QVariant(0)).toInt();
            if (buffer !=  0)
            {
                result = sys->setDSPBufferSize(buffer, 4); //PAS 4 buffers
                if (result != FMOD_OK)
                {
                    LogManager::getSingleton()->logPrint(QString("User specified buffer size %0 not set.").arg(buffer), Log_Warning);
                    LogManager::getSingleton()->logFMODError(result);                    
                }
            }            
        }
    }

    result = mEventSystem->init(64, flags, 0, FMOD_EVENT_INIT_NORMAL | FMOD_EVENT_INIT_ELEVATION_AFFECTS_LISTENER_ANGLE);
    if (result == FMOD_ERR_NET_SOCKET_ERROR)
    {
        flags &= ~FMOD_INIT_ENABLE_PROFILE;
        LogManager::getSingleton()->logPrint("Disabling profiling, network port in use by another application.");

        result = mEventSystem->init(64, flags, 0, FMOD_EVENT_INIT_NORMAL | FMOD_EVENT_INIT_ELEVATION_AFFECTS_LISTENER_ANGLE);
    }
    ERRCHECK_FATAL(result, false);

    result = mEventSystem->getSystemObject(&mSystem);
    ERRCHECK_FATAL(result, false);

    mInitialised = true;
    return true;
}

SoundManager::~SoundManager()
{
    FMOD_RESULT result = FMOD_OK;

    // Unload all FMOD projects (also removes associated emitters)
    unloadAllProjects();

    if (mEventSystem)
    {
        result = mEventSystem->release();
        ERRCHECK(result);
    }

    result = FMOD::NetEventSystem_Shutdown();
    ERRCHECK(result);

    mInitialised = false;
}

bool SoundManager::update(float elapsedTime, Ogre::Vector3 position, Ogre::Vector3 forward, Ogre::Vector3 up)
{
    FMOD_RESULT  result        = FMOD_OK;
    FMOD_VECTOR  fmodPosition  = { position.x, position.y, position.z };
    FMOD_VECTOR  fmodForward   = { forward.x,  forward.y,  forward.z  };
    FMOD_VECTOR  fmodUp        = { up.x,       up.y,       up.z       };

    for (int i = 0; i < mEmitterNameToObjectMap.size(); i++)
    {
        if (!mEmitterNameToObjectMap.values().at(i)->update(elapsedTime))
        {
            return false;  // Error logged at lower level
        }
    }

    result = mEventSystem->set3DListenerAttributes(0, &fmodPosition, NULL, &fmodForward, &fmodUp);
    ERRCHECK_FATAL(result, false);

    result = FMOD::NetEventSystem_Update();
    ERRCHECK_FATAL(result, false);

    result = mEventSystem->update();
    ERRCHECK_FATAL(result, false);

    emit eventSystemUpdated();

    return true;
}


QList<QString> SoundManager::getOutputModeNames()
{
    return OUTPUT_MODE.values(); //PAS
}

QList<QString>& SoundManager::getDriverNames(const QString& outputModeName)
{
    FMOD::System *tempSystem = NULL;
    int numDrivers;
    FMOD_RESULT result = FMOD_OK;
    int outputIndex;
    mDriverNames.clear();
    
    FMOD_OUTPUTTYPE currentOutputMode;
    result = mSystem->getOutput(&currentOutputMode);
    
    // Find the index of the output mode by name.
    outputIndex = OUTPUT_MODE.key(outputModeName);

    /*
        output mode has been set AND is different to the current output mode
        so create a new system object to generate a driver list to match
        the selected output mode.
    */
    if (outputIndex != (int)currentOutputMode && outputModeName != "")
    {
        FMOD::System_Create(&tempSystem);
        result = tempSystem->setOutput(FMOD_OUTPUTTYPE(outputIndex));
        if (result == FMOD_OK)
        {
            result = tempSystem->init(1, FMOD_INIT_NORMAL, NULL);
        }
    }
    else
    {
        // We don't need a new system object
        tempSystem = mSystem;
    }
    
    // Something went wrong, use the old system object.
    if (result != FMOD_OK)
    {
        LogManager::getSingleton()->logFMODError(result);
        LogManager::getSingleton()->logPrint(
            QString("Couldn't generate new Driver list to"
            " match selected Output Mode: %0").arg(outputModeName), 
            Log_Warning);
        
        tempSystem = mSystem;
    }

    result = tempSystem->getNumDrivers(&numDrivers);
    ERRCHECK_FATAL(result, mDriverNames);

    for (int count = 0; count < numDrivers; count++)
    {        
        char name[1024];
        result = tempSystem->getDriverInfo(count, name, 1024, 0);
        ERRCHECK_FATAL(result, mDriverNames);
        mDriverNames.push_back(QString(name));
    }

    /*
        Clean up the temporary system object.
    */
    if (tempSystem != mSystem)
    {
        tempSystem->release();
        if (result != FMOD_OK)
        {
            LogManager::getSingleton()->logFMODError(result);
            LogManager::getSingleton()->logPrint(
                "Error releasing temporary system object.", Log_Warning);
            return mDriverNames;
        }
    }

    return mDriverNames;
}

unsigned int SoundManager::getDSPBufferSize()
{
    FMOD_RESULT result;
    QSettings    settings("FMOD", "FMOD Sandbox");

    unsigned int size = settings.value("BufferSize", QVariant(0)).toInt();
    if (size ==  0)
    {
        result = mSystem->getDSPBufferSize(&size, 0);
        ERRCHECK(result);
    }       

    return size;
}


QString SoundManager::getCurrentOutputModeName()
{
    FMOD_RESULT result;
    FMOD_OUTPUTTYPE currentOutputMode;
    QSettings    settings("FMOD", "FMOD Sandbox");

    int output = settings.value("OutputIndex", QVariant(-1)).toInt();
    if (output == -1)
    {
        result = mSystem->getOutput(&currentOutputMode);
        ERRCHECK_FATAL(result, QString(""));
    }  
    else
    {
        currentOutputMode = (FMOD_OUTPUTTYPE)output;
    }

    return OUTPUT_MODE[currentOutputMode];
}


int SoundManager::getCurrentDriverIndex()
{
    FMOD_RESULT result;
    QSettings    settings("FMOD", "FMOD Sandbox");

    int currentDriver = settings.value("DriverIndex", QVariant(-1)).toInt();
    if (currentDriver == -1)
    {                
        result = mSystem->getDriver(&currentDriver);
        ERRCHECK_FATAL(result,-1);
    }
    return currentDriver;
}


void SoundManager::setStartUpSettings(const QString& outputName, int driverIndex, unsigned int bufferSize)
{
    QSettings settings("FMOD", "FMOD Sandbox");
    
    if (bufferSize != (unsigned int) -1 )
    {
        int index = OUTPUT_MODE.key(outputName);
        settings.setValue("OutputIndex", index);
        settings.setValue("DriverIndex", driverIndex);        
        settings.setValue("BufferSize",  bufferSize);
    }
    else
    {
        // reset the settings;
        settings.remove("OutputIndex");
        settings.remove("DriverIndex");        
        settings.remove("BufferSize");
    }
}


//------------------------------------------------------------------------------
// Project loading / unloading
//------------------------------------------------------------------------------
bool SoundManager::loadProject(QString projectFilePath)
{
    FMOD_RESULT          result        = FMOD_OK;
    FMOD::EventProject  *pProject      = NULL;
    int                  numGroups     = 0;
    QStandardItem       *pProjectItem  = NULL;
    
    /*
        Check if trying to load the same FEV twice
    */
    if (mProjectNameToPathMap.values().contains(projectFilePath))
    {
        LogManager::getSingleton()->logPrint("You cannot load the same project twice", Log_Error);
        return false;
    }
    
    result = mEventSystem->load(projectFilePath.toLatin1(), NULL, &pProject);
    if (result == FMOD_ERR_FILE_NOTFOUND)
    {
        return false; // No error so that it can be handled gracefully via a "locate file" dialog
    }

    ERRCHECK_FATAL(result, false);

    FMOD_EVENT_PROJECTINFO info;
    result = pProject->getInfo(&info);

    ERRCHECK_FATAL(result, false);

    /*
        Check if trying to load a project with the same name as an existing one
    */
    if (mProjectNameToPathMap.keys().contains(info.name))
    {
        LogManager::getSingleton()->logPrint("You cannot load two projects with the same name", Log_Error);
        
        result = pProject->release();
        ERRCHECK(result);
        
        return false;
    }

    /*
        Add the project to the hierarchy and the path map
    */
    pProjectItem = new QStandardItem(info.name);
    pProjectItem->setEditable(false);
    pProjectItem->setSelectable(false);
    mProjectHierarchy.appendRow(pProjectItem);
    mProjectNameToPathMap.insert(info.name, projectFilePath);

    result = pProject->getNumGroups(&numGroups);    
    ERRCHECK_FATAL(result, false);

    /*
        Populate the project hierarchy with this new project
    */
    for (int groupIndex = 0; groupIndex < numGroups; groupIndex++)
    {
        FMOD::EventGroup *pGroup      = NULL;
        char             *groupName   = NULL;
        QStandardItem    *pGroupItem  = NULL;
        
        result = pProject->getGroupByIndex(groupIndex, false, &pGroup);
        ERRCHECK_FATAL(result, false);

        result = pGroup->getInfo(NULL, &groupName);
        ERRCHECK_FATAL(result, false);

        /*
            Add the group to the hierarchy
        */
        pGroupItem = new QStandardItem(groupName);
        pGroupItem->setEditable(false);
        pGroupItem->setSelectable(false);
        pProjectItem->appendRow(pGroupItem);

        if (!recursePopulateProjectHierarchy(pGroup, pGroupItem))
        {
            return false;  // Error logged at lower level
        }
    }
        
    appendRecentFiles(projectFilePath);

    LogManager::getSingleton()->logPrint(QString("Successfully loaded project: '%0'").arg(info.name));
    return true;
}

bool SoundManager::unloadProject(QString projectName)
{
    FMOD_RESULT            result            = FMOD_OK;
    FMOD::EventProject    *pProject          = NULL;
    QList<SoundEmitter*>   emittersToRemove;
    
    result = mEventSystem->getProject(projectName.toLatin1(), &pProject);
    ERRCHECK_FATAL(result, false);

    QString path;
    if ( mSelectedSoundEmitter && 
         mSelectedSoundEmitter->getFMODEventPath(&path) && 
         path.startsWith(projectName) )
    {
        mSelectedSoundEmitter = 0;
        emit selectionChanged();
    }

    result = pProject->release();
    ERRCHECK_FATAL(result, false);

    /*
        Get all the emitters associated with the specified project for removal
    */
    SoundManager::getSingleton()->querySoundEmitters(projectName, &emittersToRemove);
    while (emittersToRemove.size())
    {
        if (!deleteSoundEmitter(emittersToRemove.takeAt(0)))
        {
            return false;  // Error logged at lower level
        }
    }

    /*
        Remove the project from the hierarchy and the path map
    */
    {
        QList<QStandardItem*> projectItems;
        
        projectItems = mProjectHierarchy.findItems(projectName);
        Q_ASSERT(projectItems.count() == 1);

        mProjectHierarchy.removeRow(projectItems.at(0)->row());
        mProjectNameToPathMap.remove(projectName);

        if (mSelectedEventPath.startsWith(projectName))
        {
            mSelectedEventPath = ""; // Selected event path's project has been removed, so clear it
        }
    }
    
    LogManager::getSingleton()->logPrint(QString("Successfully unloaded project: '%0'").arg(projectName));
    return true;
}

bool SoundManager::unloadAllProjects()
{
    mSelectedSoundEmitter = 0;
    emit selectionChanged();

    /*
        Unload each project (project name in the keys list of the map)
    */
    while (mProjectNameToPathMap.size())
    {
        if (!unloadProject(mProjectNameToPathMap.keys().at(0)))
        {
            return false;  // Error logged at lower level
        }
    }

    return true;
}

//------------------------------------------------------------------------------
// Project enumeration
//------------------------------------------------------------------------------
bool SoundManager::recursePopulateProjectHierarchy(FMOD::EventGroup *pGroup, QStandardItem *pGroupItem)
{
    FMOD_RESULT    result     = FMOD_OK;
    int            numGroups  = 0;
    int            numEvents  = 0;

    result = pGroup->getNumGroups(&numGroups);
    ERRCHECK_FATAL(result, false);

    /*
        Recurse through all this groups sub-groups
    */
    for (int groupIndex = 0; groupIndex < numGroups; groupIndex++)
    {
        FMOD::EventGroup *pSubGroup      = NULL;
        char             *subGroupName   = NULL;
        QStandardItem    *pSubGroupItem  = NULL;
        
        result = pGroup->getGroupByIndex(groupIndex, false, &pSubGroup);
        ERRCHECK_FATAL(result, false);

        result = pSubGroup->getInfo(NULL, &subGroupName);
        ERRCHECK_FATAL(result, false);

        /*
            Add the group to the hierarchy
        */
        pSubGroupItem = new QStandardItem(subGroupName);
        pSubGroupItem->setEditable(false);
        pSubGroupItem->setSelectable(false);
        pGroupItem->appendRow(pSubGroupItem);

        if (!recursePopulateProjectHierarchy(pSubGroup, pSubGroupItem))
        {
            return false;  // Error logged at lower level
        }
    }

    result = pGroup->getNumEvents(&numEvents);
    ERRCHECK_FATAL(result, false);
    
    /*
        Recurse through all this groups events
    */
    for (int eventIndex = 0; eventIndex < numEvents; eventIndex++)
    {
        FMOD::Event    *pEvent      = NULL;
        char           *eventName   = NULL;
        QStandardItem  *pEventItem  = NULL;

        result = pGroup->getEventByIndex(eventIndex, FMOD_EVENT_INFOONLY, &pEvent);
        ERRCHECK_FATAL(result, false);

        result = pEvent->getInfo(NULL, &eventName, NULL);
        ERRCHECK_FATAL(result, false);

        /*
            Add the event to the hierarchy
        */
        pEventItem = new QStandardItem(eventName);
        pEventItem->setEditable(false);
        pGroupItem->appendRow(pEventItem);
    }

    return true;
}

bool SoundManager::querySoundEmitters(QString projectName, QList<SoundEmitter*> *foundEmitters)
{
    /*
        Get all emitters that were created from the specified project
    */
    for (int i = 0; i < mEmitterNameToObjectMap.size(); i++)
    {
        QString eventPath;

        if (!mEmitterNameToObjectMap.values().at(i)->getFMODEventPath(&eventPath))
        {
            return false;  // Error logged at lower level
        }

        if (eventPath.startsWith(projectName))
        {
            foundEmitters->append(mEmitterNameToObjectMap.values().at(i));
        }
    }

    return true;
}


//------------------------------------------------------------------------------
// Sound emitter management
//------------------------------------------------------------------------------
bool SoundManager::stopAll()
{
    bool result = true;
    foreach( SoundEmitter *itr, mEmitterNameToObjectMap )
    {        
        PlayState state;
        itr->isPlaying(&state);
        if (state != STATE_STOPPED)
        {
            result &= itr->stop();
        }
    }

    return result;
}

SoundEmitter* SoundManager::createSoundEmitter(QString eventPath)
{
    SoundEmitter   *pSoundEmitter     = NULL;
    int             nameIndex         = 0;
    bool            foundUniqueName   = false;
    bool            is2D              = false;
    bool            isHeadRelative    = false;
    QStandardItem  *pEmitterItem      = NULL;
    QString         soundEmitterName;
    
    pSoundEmitter = new SoundEmitter(mEventSystem);

    if (!pSoundEmitter->init(eventPath))
    {
        pSoundEmitter->release();
        return NULL;  // Error logged at lower level
    }   

    pSoundEmitter->getIs2D(&is2D);
    pSoundEmitter->getIsHeadRelative(&isHeadRelative);

    while (!foundUniqueName)
    {
        soundEmitterName = eventPath.section('/', -1);               // Get the event name, sans path
        
        if (is2D)
        {
            soundEmitterName.prepend("[2D] ");
        }
        
        if (isHeadRelative)
        {
            soundEmitterName.prepend("[Head Relative] ");
        }
        soundEmitterName.append(QString(" (%0)").arg(nameIndex++));  // Append a number to distinguish this instance

        if (!(mEmitterNameToObjectMap.keys().contains(soundEmitterName)))
        {
            foundUniqueName = true;
        }
    }

    if (!pSoundEmitter->setName(soundEmitterName))
    {
        pSoundEmitter->release();
        return NULL;  // Error logged at lower level
    }

    /*
        Add the emitter to the list and the emitter map
    */
    pEmitterItem = new QStandardItem(soundEmitterName);
    pEmitterItem->setEditable(false);
    mSoundEmitterList.appendRow(pEmitterItem);
    mEmitterNameToObjectMap.insert(soundEmitterName, pSoundEmitter);

    LogManager::getSingleton()->logPrint(QString("Created sound emitter: '%0'").arg(soundEmitterName));
    return pSoundEmitter;
}

bool SoundManager::deleteSoundEmitter(SoundEmitter *soundEmitter)
{   
    QString soundEmitterName;
    
    if (!soundEmitter)
    {
        return false;  // Nothing to delete
    }

    if (soundEmitter == mSelectedSoundEmitter)
    {
        setSelectedSoundEmitter(NULL);
    }

    if (!soundEmitter->getName(&soundEmitterName))
    {
        return false;  // Error logged at lower level
    }
    
    Q_ASSERT(!soundEmitterName.isEmpty());

    /*
        Remove the emitter from the list and the emitter map
    */
    {
        QList<QStandardItem*> emitterItems;
        
        emitterItems = mSoundEmitterList.findItems(soundEmitterName);
        Q_ASSERT(emitterItems.count() == 1);

        mSoundEmitterList.removeRow(emitterItems.at(0)->row());
        mEmitterNameToObjectMap.remove(soundEmitterName);
    }

    soundEmitter->release();
    soundEmitter = NULL;

    LogManager::getSingleton()->logPrint(QString("Deleted sound emitter: '%0'").arg(soundEmitterName));
    return true;
}

bool SoundManager::setSoundEmitterName(SoundEmitter *soundEmitter, QString newName)
{
    QString oldName;

    if (!soundEmitter->getName(&oldName))
    {
        return false;  // Error logged at lower level
    }

    if (!oldName.compare(newName))
    {
        return true;   // Name is unchanged
    }

    /*
        Check that the new name is unique
    */
    if (mEmitterNameToObjectMap.keys().contains(newName))
    {
        LogManager::getSingleton()->logPrint("A sound emitter with this name already exists", Log_Error);
        return false;
    }
    
    if (!soundEmitter->setName(newName))
    {
        return false;  // Error logged at lower level
    }

    /*
        Update the emitter list and emitter map with the new name
    */
    mSoundEmitterList.findItems(oldName).at(0)->setText(newName);
    mEmitterNameToObjectMap.insert(newName, mEmitterNameToObjectMap.find(oldName).value());
    mEmitterNameToObjectMap.remove(oldName);

    return true;
}


//------------------------------------------------------------------------------
// Accessors and mutators
//------------------------------------------------------------------------------
ProjectTreeModel* SoundManager::getProjectHierarchy()
{
    return &mProjectHierarchy;
}

QStandardItemModel* SoundManager::getSoundEmitterList()
{
    return &mSoundEmitterList;
}

QHash<QString, QString>* SoundManager::getProjectNameToPathMap()
{
    return &mProjectNameToPathMap;
}

QString SoundManager::getSelectedEventPath()
{
    return mSelectedEventPath;
}

void SoundManager::setSelectedEventPath(QString eventPath)
{
    mSelectedEventPath = eventPath;
}

SoundEmitter* SoundManager::getSoundEmitterByName(QString name)
{
    return mEmitterNameToObjectMap.value(name);
}

SoundEmitter* SoundManager::getSelectedSoundEmitter()
{
    return mSelectedSoundEmitter;
}

void SoundManager::setSelectedSoundEmitter(SoundEmitter *soundEmitter)
{
    if (mSelectedSoundEmitter)
    {
        mSelectedSoundEmitter->showBoundingBox(false);
    }

    mSelectedSoundEmitter = soundEmitter;
    emit selectionChanged();  // Note: may be null

    if (mSelectedSoundEmitter)
    {
        mSelectedSoundEmitter->showBoundingBox(true);
    }
}

bool SoundManager::get3DSoundProperties(float *dopplerScale, float *distanceFactor, float *rolloffScale)
{
    FMOD_RESULT result = FMOD_OK;
    
    result = mSystem->get3DSettings(dopplerScale, distanceFactor, rolloffScale);
    ERRCHECK_FATAL(result, false);
    
    return true;
}

bool SoundManager::set3DSoundProperties(float dopplerScale, float distanceFactor, float rolloffScale)
{
    FMOD_RESULT result = FMOD_OK;
    
    result = mSystem->set3DSettings(dopplerScale, distanceFactor, rolloffScale);
    ERRCHECK_FATAL(result, false);
        
    return true;
}

QList<QString> SoundManager::getReverbPresets()
{
    QList<QString> presetList;
    presetList.push_back(tr("<No Reverb>"));

    FMOD_RESULT result;
    int numPresets;
    result = mEventSystem->getNumReverbPresets(&numPresets);
    ERRCHECK(result);

    for (int index = 0; index < numPresets; index++ )
    {
        char *name = NULL;
        FMOD_REVERB_PROPERTIES props;
        result = mEventSystem->getReverbPresetByIndex(index, &props, &name);
        ERRCHECK(result);

        presetList.push_back(QString(name));
    }

    return presetList;
}

bool SoundManager::setSystemReverbInternal()
{
    FMOD_RESULT result;
    FMOD_REVERB_PROPERTIES props = FMOD_PRESET_OFF;
    if (mSystemReverbEnabled && !mSystemReverbName.isEmpty() && mSystemReverbName.compare("<No Reverb>") != 0)
    {
        result = mEventSystem->getReverbPreset(mSystemReverbName.toLatin1(), &props, 0);
        ERRCHECK_FATAL(result, false);
    }
    result = mEventSystem->setReverbProperties(&props);
    ERRCHECK(result);
    return true;
}

bool SoundManager::setSystemReverb(const QString& presetName)
{
    mSystemReverbName = presetName;
    return setSystemReverbInternal();
}

QString& SoundManager::getSystemReverb()
{
    return mSystemReverbName;
}

bool SoundManager::setSystemReverbEnabled(bool enabled)
{
    mSystemReverbEnabled = enabled;
    return setSystemReverbInternal();
}


bool SoundManager::getSystemReverbEnabled()
{
    return mSystemReverbEnabled;
}


//------------------------------------------------------------------------------
// Misc helper functions
//------------------------------------------------------------------------------
bool SoundManager::appendRecentFiles(const QString &filePath)
{
    QSettings    settings("FMOD", "FMOD Sandbox");
    QStringList  recentFiles;

    /*
        Read all recent paths in from the settings file
    */
    int size = settings.beginReadArray("RECENT_MEDIA");
    for (int i = 0; i < size; i++)
    {
        settings.setArrayIndex(i);
        recentFiles.append(settings.value("PATH").toString());
    }
    settings.endArray();

    /*
        Shift an existing (or add a new) path to the top of the list
    */
    if (recentFiles.contains(filePath))
    {
        recentFiles.move(recentFiles.indexOf(filePath), 0);
    }
    else
    {
        recentFiles.prepend(filePath);
    }

    /*
        Save out the recent files list (maximum of 10 entries)
    */
    settings.beginWriteArray("RECENT_MEDIA");
    for (int i = 0; i < recentFiles.size() && i < 10; i++)
    {
        settings.setArrayIndex(i);
        settings.setValue("PATH", recentFiles.at(i));
    }
    settings.endArray();
    
    emit recentFilesChanged();
    return true;
}


//------------------------------------------------------------------------------
// ProjectTreeModel drag and drop interface
//------------------------------------------------------------------------------
QString ProjectTreeModel::mimeTypes(const QModelIndexList &indexes) const
{
    return QString("Sandbox/EventPath");
}

QMimeData* ProjectTreeModel::mimeData(const QModelIndexList &indexes) const
{
    QMimeData   *mimeData     = NULL;
    QByteArray   encodedData;
    
    QDataStream stream(&encodedData, QIODevice::WriteOnly);

    // Process each selected index
    foreach (QModelIndex index, indexes) 
    {
        if (index.isValid()) 
        {
            QString eventPath = index.data().toString();

            // Build a path from this index in the hierarchy
            while (index.parent().isValid())
            {
                index = index.parent();

                eventPath.prepend('/');
                eventPath.prepend(index.data().toString());
            }

            // Separate each hierarchy path with '|'
            encodedData.append(encodedData.size() ? eventPath.prepend('|') : eventPath);
        }
    }

    mimeData = new QMimeData();
    mimeData->setData("Sandbox/EventPath", encodedData);
    
    return mimeData;
}
