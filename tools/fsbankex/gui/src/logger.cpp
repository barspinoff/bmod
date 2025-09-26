#include "logger.hpp"

namespace FSBANK
{

void Logger::println(OUTPUTPRIORITY priority, const char *format, ...)
{
    if (priority < mPrintVerbosity || mPrintTarget == TARGET_NONE)
    {
        return;
    }

    const int BUFFER_SIZE = 512;
    char buffer[BUFFER_SIZE] = {0};

    va_list vargs;
    va_start (vargs, format);
    if (mGagged)
    {
        vsnprintf(buffer, BUFFER_SIZE, format, vargs);
        mBacklog.push_back(Message(buffer, priority));
    }
    else
    {
        switch(mPrintTarget)
        {
        case TARGET_CONSOLE:
            vprintf(format, vargs);
            printf("\n");
            break;
        case TARGET_FILE:
            vsnprintf(buffer, BUFFER_SIZE, format, vargs);
            mPrintFile.write(buffer, BUFFER_SIZE);
            mPrintFile.write("\n", 1);
            break;
#ifdef _GUI
        case TARGET_QTEXTEDIT:
            if (mPrintTextEdit)
            {
                vsnprintf(buffer, BUFFER_SIZE, format, vargs);  
                
                if (priority  == OUTPUTPRIORITY_ERROR) { mPrintTextEdit->setTextColor(Qt::darkRed); }
                mPrintTextEdit->append(buffer);
                if (priority  == OUTPUTPRIORITY_ERROR) { mPrintTextEdit->setTextColor(Qt::black); }
            }
            break;            
#endif
        default:
            Q_ASSERT(false);
        }
    }
    va_end (vargs);
}

void Logger::write(OUTPUTPRIORITY priority, const char *text)
{
    if (priority < mPrintVerbosity || mPrintTarget == TARGET_NONE)
    {
        return;
    }

    const int MAX_LENGTH = 256;
    switch(mPrintTarget)
    {
    case TARGET_CONSOLE:
        printf(text);
        break;
    case TARGET_FILE:
        mPrintFile.write(text, strnlen(text, MAX_LENGTH));
        break;
#ifdef _GUI
    case TARGET_QTEXTEDIT:
        if (mPrintTextEdit)
        {        
            mPrintTextEdit->append(text);
        }
        break;            
#endif
    default:
        Q_ASSERT(false);
    }
}

void Logger::setPrintToFile(const QString& path, bool append)
{
    mPrintFile.setFileName(path);
    if (append)
    {
        mPrintFile.open( QIODevice::WriteOnly | QIODevice::Append );
    }
    else
    {
        mPrintFile.open( QIODevice::WriteOnly );
    }

    if (mPrintFile.openMode() != QIODevice::NotOpen)
    {
        //file opened successfully!
        mPrintTarget = TARGET_FILE;
    }
}

void Logger::ungag()
{ 
    mGagged = false;
    foreach(Message m, mBacklog)
    {
        println(m.priority, m.text.toAscii().constData());
    }
    mBacklog.clear();
}

#ifdef _CONSOLE

void Logger::setPrintToConsole() 
{
    mPrintTarget = TARGET_CONSOLE;
}

#endif

#ifdef _GUI

void Logger::setPrintToQTextEdit(QTextEdit *textEdit)
{
    mPrintTarget = TARGET_QTEXTEDIT;
    mPrintTextEdit = textEdit;
}


#endif


} //FSBANK