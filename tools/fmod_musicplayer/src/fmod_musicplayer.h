#ifndef FMOD_MUSICPLAYER_H
#define FMOD_MUSICPLAYER_H

#include <QtGui/QMainWindow>
#include <QtGui/QPushButton>
#include <QtGui/QLabel>
#include <QtGui/QLineEdit>
#include <QtGui/QScrollArea>
#include <QTimer>
#include "ui_fmod_musicplayer.h"

const char COMPANY_NAME[]               = "FMOD";
const char APP_NAME[]                   = "FMOD MusicPlayer";
const char SETTINGS_PROJECTFULLPATH[]   = "ProjectFullPath";
const char SETTINGS_RESTARTFMODONLOAD[] = "RestartFMODOnLoad";
const char SETTINGS_ENCRYPTIONKEY[]     = "EncryptionKey";
const int  APP_VERSION_MAJOR            = 1;
const int  APP_VERSION_MINOR            = 0;
const int  APP_VERSION_REVISION         = 0;

class CueControl;
class ParameterControl;

namespace FMOD
{
    class MusicPrompt;
}

class fmod_musicplayer : public QMainWindow
{
    Q_OBJECT

public:
    fmod_musicplayer(QWidget *parent = 0, Qt::WFlags flags = 0);
    ~fmod_musicplayer();

    void restartFMOD();
    void loadProject(QString fullpath);
    void rebuildDisplay();
    void loadSettings();
    void saveSettings();

protected :
    void timerEvent(QTimerEvent *event);
    void SLEEP(int ms);

private:
    Ui::fmod_musicplayerClass ui;
    QMap<QString, int>        m_param;
    struct CueInfo
    {
        unsigned int id;
        FMOD::MusicPrompt *prompt;
    };
    QMap<QString, CueInfo>    m_cues;
    QList<CueControl *>       m_cuecontrols;
    QList<ParameterControl *> m_parametercontrols;
    QTimer                    m_timer;
    QString                   m_projectfullpath;
    bool                      m_restartFMODonload;
    float                     m_volume;
    bool                      m_paused;
    bool                      m_mute;
    QScrollArea*              m_cuescrollarea;
    QScrollArea*              m_parameterscrollarea;
    QString                   m_encryptionkey;

private slots:
    void on_actionFreeSounds_triggered();
    void on_actionLoadSounds_triggered();
    void on_actionTest_triggered();
    void on_actionRestart_FMOD_on_load_triggered(bool checked);
    void on_actionMute_triggered(bool checked);
    void on_actionPause_triggered(bool checked);
    void on_actionReset_triggered();
    void on_actionAbout_triggered();
    void on_actionLoad_triggered();
    void on_actionReload_triggered();
    void on_actionExit_triggered();
    void on_actionEncryptionKey_triggered();
    void on_volumeSlider_valueChanged(int value);
};

#endif // FMOD_MUSICPLAYER_H
