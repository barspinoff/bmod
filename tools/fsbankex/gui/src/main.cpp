#if (!defined(_GUI) && !defined(_CONSOLE))
# error neither _GUI or _CONSOLE has been defined
#endif

#if (defined(_GUI) && defined(_CONSOLE))
# error both _GUI and _CONSOLE are defined, only one is allowed
#endif

#include <crtdbg.h>

#include "logger.hpp"
#include "sound_bank.hpp"
#include "command_line.hpp"

#include <QString>


#ifdef _GUI

#include "mainwindow.hpp"

#include <QApplication>
#endif



#include <QXMLStreamWriter>


int main(int argc, char *argv[])
{
    int result = 0;
    
    using namespace FSBANK;
#ifdef _GUI
    /*
        GUI mode
    */
    QApplication app(argc, argv);
    MainWindow mainWin; 

    mainWin.show();
    result = app.exec();

#else
    /*
        Command line mode
    */
    Logger::instance().setPrintToConsole();
    
    result = CommandLine::instance().buildBank(argc, argv) ? 0 : 1;
#endif

    return result;
}