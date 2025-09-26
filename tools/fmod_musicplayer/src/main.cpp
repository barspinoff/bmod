#include <QtGui/QApplication>
#include "fmod_musicplayer.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    fmod_musicplayer w;
    w.show();
    a.connect(&a, SIGNAL(lastWindowClosed()), &a, SLOT(quit()));
    return a.exec();
}
