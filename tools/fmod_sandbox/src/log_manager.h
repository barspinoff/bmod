#ifndef LOG_MANAGER_H
#define LOG_MANAGER_H

#include "fmod_errors.h"
#include <QObject>
#include <QString>

#define ERRCHECK( result )              \
    if (result != FMOD_OK)              \
    {                                   \
        LogManager::getSingleton()      \
            ->logFMODError(result);     \
    }    

#define ERRCHECK_FATAL( result, returnValue )\
    if (result != FMOD_OK)                   \
    {                                        \
        LogManager::getSingleton()           \
            ->logFMODError(result);          \
        return returnValue;                  \
    }                                   

typedef enum LogType
{
    Log_Error,
    Log_Warning,
    Log_Normal_High,
    Log_Normal_Medium,
    Log_Normal_Low,
    Log_Debug
} LogType;

class LogManager : public QObject
{
    Q_OBJECT

  public:

    LogManager();
    ~LogManager();

    static LogManager*  getSingleton  ();
      
    void                logPrint      (QString message, LogType type = Log_Normal_Medium);
    void                logFMODError  (FMOD_RESULT result);

  private:

    static LogManager *mSingletonInstance;

  signals:

    void logNotification(QString message, LogType type);
};

#endif
