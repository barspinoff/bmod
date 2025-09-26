#include "log_manager.h"
#include "main_form.h"
#include <QApplication>


int main(int argc, char *argv[])
{
    QApplication  *app       = new QApplication(argc, argv);
    Ogre::Root    *root      = new Ogre::Root("", "", "sandbox.log");
    LogManager    *log       = new LogManager();
    SoundManager  *sound     = new SoundManager();
    MainForm      *mainForm  = new MainForm;

    mainForm->resize(1024, 768);
    mainForm->setWindowTitle("FMOD Sandbox");

    if (!sound->init())
    {
        return 1;
    }
    
    if (!mainForm->init())
    {
        return 1;
    }

    mainForm->show();
    app->exec();
    
    delete mainForm;    
    delete sound;
    delete log;
    delete root;
    delete app;

    return 0;
}
