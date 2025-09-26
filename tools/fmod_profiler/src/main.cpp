#include <QApplication>
#include "mainform.h"

int main(int argc, char *argv[])
{
    QApplication  app(argc, argv);  
    MainForm      mainForm;
    
#ifdef Q_WS_MAC
    QFont appFont = QApplication::font();
    appFont.setPointSize(11);
    QApplication::setFont(appFont);
#endif

    mainForm.resize(800, 600);
    mainForm.setWindowTitle("FMOD Profiler");
    mainForm.show();

    return app.exec();
}
