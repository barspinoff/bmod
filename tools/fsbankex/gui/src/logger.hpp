#ifndef LOGGER_H
#define LOGGER_H

#include "utility_classes.hpp"

#include <QFile>

#ifdef _GUI
# include <QTextEdit>
#endif

/*
    Print macros, these are provided for printing to the console.
*/
#define PRINT_ERR(str, ...)   Logger::instance().println(Logger::OUTPUTPRIORITY_ERROR, "ERROR: " str, ##__VA_ARGS__)
#define PRINT_WARN(str, ...)  Logger::instance().println(Logger::OUTPUTPRIORITY_WARNING,         str, ##__VA_ARGS__)
#define PRINT_CRIT(str, ...)  Logger::instance().println(Logger::OUTPUTPRIORITY_CRITICAL,        str, ##__VA_ARGS__)
#define PRINT_MSG(str, ...)   Logger::instance().println(Logger::OUTPUTPRIORITY_MESSAGE,         str, ##__VA_ARGS__)
#define PRINT_INFO(str, ...)  Logger::instance().println(Logger::OUTPUTPRIORITY_INFO,            str, ##__VA_ARGS__)
#define PRINT_DEBUG(str, ...) Logger::instance().println(Logger::OUTPUTPRIORITY_DEBUG,           str, ##__VA_ARGS__)

#define WHITESPACE(size)    QString().fill(' ', size).toAscii().constData()

namespace FSBANK
{
    class Logger : public Singleton<Logger>
    {
    public:
        typedef enum OUTPUTPRIORITY
        {
            OUTPUTPRIORITY_DEBUG = 0,  /* least important */
            OUTPUTPRIORITY_INFO,
            OUTPUTPRIORITY_MESSAGE,
            OUTPUTPRIORITY_CRITICAL,
            OUTPUTPRIORITY_WARNING,
            OUTPUTPRIORITY_ERROR,
            OUTPUTPRIORITY_SILENT      /* most important */
        } OUTPUTPRIORITY;

        typedef enum TARGET
        {
            TARGET_NONE,
            TARGET_CONSOLE,
            TARGET_FILE,
            TARGET_QTEXTEDIT
        } TARGET;

        void gag()   { mGagged = true; }
        void ungag();

        void setPrintVerbosity(OUTPUTPRIORITY verbosity) { mPrintVerbosity = verbosity; }
        OUTPUTPRIORITY printVerbosity() { return mPrintVerbosity; }

        Logger() : 
#ifdef _DEBUG
                   mPrintVerbosity(OUTPUTPRIORITY_DEBUG),
#else
                   mPrintVerbosity(OUTPUTPRIORITY_INFO),
#endif
                   mPrintTarget(TARGET_NONE),
#ifdef _GUI
                   mPrintTextEdit(NULL),
#endif
                   mGagged(false)
        {
            //todo: init members
        }

        void println(OUTPUTPRIORITY priority, const char *format, ...);
        void write(OUTPUTPRIORITY priority, const char *text);

        void setPrintToFile(const QString& path, bool append = false);

#ifdef _CONSOLE
        void setPrintToConsole();
#endif

#ifdef _GUI
        void setPrintToQTextEdit(QTextEdit *textEdit);
#endif

    private:
        struct Message
        {
            Message(char *t, OUTPUTPRIORITY p) : 
                text(t), 
                priority(p)
            { }

            QString        text;
            OUTPUTPRIORITY priority;
        };
        QList<Message> mBacklog;
        bool mGagged;

        //print
        OUTPUTPRIORITY  mPrintVerbosity;
        TARGET          mPrintTarget;
        QFile           mPrintFile;
#ifdef _GUI
        QTextEdit      *mPrintTextEdit;
#endif
    };


} //FSBANK

#endif //LOGGER_H