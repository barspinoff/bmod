#include "log_manager.h"
#include "Ogre.h"

//------------------------------------------------------------------------------
// Class initialisation / update / clean up
//------------------------------------------------------------------------------
LogManager *LogManager::mSingletonInstance = NULL;

LogManager* LogManager::getSingleton()
{
    Q_ASSERT(mSingletonInstance != NULL);

    return mSingletonInstance;
}

LogManager::LogManager()
{
    Q_ASSERT(mSingletonInstance == NULL);
    
    mSingletonInstance = this;
}

LogManager::~LogManager()
{
    mSingletonInstance = NULL;
}

//------------------------------------------------------------------------------
// Log writing and notification
//------------------------------------------------------------------------------
void LogManager::logPrint(QString message, LogType type)
{
    QString                outputText  = message;
    Ogre::LogMessageLevel  ogreLevel   = Ogre::LML_NORMAL;
   
    switch (type)
    {
        case Log_Error:
        {
            outputText.prepend("ERROR! ");
            ogreLevel = Ogre::LML_CRITICAL;
            break;
        }
        case Log_Warning:
        {
            outputText.prepend("WARNING! ");
            break;
        }
        case Log_Debug:
        {
#ifndef DEBUG
            return;  // No debugs in release mode
#endif
            outputText.prepend("<DEBUG> ");
            break;
        }
        case Log_Normal_High:
        {
            break;
        }
        case Log_Normal_Medium:
        {
            break;
        }
        case Log_Normal_Low:
        {
            ogreLevel = Ogre::LML_TRIVIAL;
            break;
        }
    }

    Ogre::LogManager::getSingleton().logMessage(message.toStdString(), ogreLevel);
    emit logNotification(outputText, type);
}

void LogManager::logFMODError(FMOD_RESULT result)
{
    QString outputText = FMOD_ErrorString(result);
    
    outputText.prepend(QString("FMOD: (%0) ").arg(result));
    
    logPrint(outputText, Log_Error);
}
