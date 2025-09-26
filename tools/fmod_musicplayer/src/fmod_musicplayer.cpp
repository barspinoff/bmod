#include "fmod_musicplayer.h"
#include "fmod_event.hpp"
#include "fmod_types.h"
#include "fmod_musicsystemi.h"
#include "qfiledialog.h"
#include "qmessagebox.h"
#include "qtextstream.h"
#include <QtDebug>
#include <QSettings>
#include <QInputDialog>
#if defined(Q_OS_DARWIN)
  #define Sleep(x) usleep(x)
#elif defined(Q_OS_WIN32)
  #include <windows.h>
#endif

void F_ASSERT(bool b  ) { Q_ASSERT(b); }

FMOD::EventSystem  *g_eventsystem = 0;
FMOD::MusicSystem  *g_musicsystem = 0;
FMOD::System       *g_system      = 0;
FMOD::EventProject *g_project     = 0;

class CueControl : public QWidget
{
    Q_OBJECT
public:
    CueControl(QString name, unsigned int cue_id, FMOD::MusicPrompt *prompt,
               QWidget *parent = 0);

protected slots:
    void cueButtonClicked(bool checked);
    void promptButtonClicked();

private:
    QString m_name;
    FMOD::MusicPrompt *m_prompt;
    unsigned int m_cue_id;
    QPushButton *m_cuebutton;
};

CueControl::CueControl(QString name, unsigned int cue_id, FMOD::MusicPrompt *prompt,
                       QWidget *parent)
    : QWidget(parent), m_name(name), m_cue_id(cue_id), m_prompt(prompt)
{
    QHBoxLayout *hbox = new QHBoxLayout;

    QLabel *label = new QLabel(name);
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    hbox->addWidget(label);

    m_cuebutton = new QPushButton("Begin");
    m_cuebutton->setCheckable(true);
    m_cuebutton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Minimum);
    m_cuebutton->setFixedWidth(75);
    hbox->addWidget(m_cuebutton);

    connect(m_cuebutton, SIGNAL(clicked(bool)), this, SLOT(cueButtonClicked(bool)));

    QPushButton *promptbutton = new QPushButton("Prompt");
    promptbutton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Minimum);
    promptbutton->setFixedWidth(75);
    hbox->addWidget(promptbutton);

    connect(promptbutton, SIGNAL(clicked()), this, SLOT(promptButtonClicked()));

    setLayout(hbox);
}

void CueControl::cueButtonClicked(bool checked)
{
    FMOD_RESULT result;

    if(checked)
    {
        F_ASSERT((result = m_prompt->begin()) == FMOD_OK);
        m_cuebutton->setText("End");
        qDebug() << m_name << "-> begin()";
    }
    else
    {
        F_ASSERT((result = m_prompt->end()) == FMOD_OK);
        m_cuebutton->setText("Begin");
        qDebug() << m_name << "-> end()";
    }
}

void CueControl::promptButtonClicked()
{
    FMOD_RESULT result;
    F_ASSERT((result = g_musicsystem->promptCue(m_cue_id)) == FMOD_OK);
}

class ParameterControl : public QWidget
{
    Q_OBJECT

public :
    ParameterControl(QString name, unsigned int param_id, QWidget *parent = 0);

private :
    QString m_name;
    unsigned int m_param_id;
    QLineEdit *m_lineedit;
    QSlider *m_slider;

private slots :
    void valueCommitted();
    void sliderChanged();
};

ParameterControl::ParameterControl(QString name, unsigned int param_id, QWidget *parent)
    : QWidget(parent), m_name(name), m_param_id(param_id)
{
    QHBoxLayout *hbox = new QHBoxLayout;

    QLabel *label = new QLabel(name);
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    hbox->addWidget(label, 10);

    m_lineedit = new QLineEdit;
    m_lineedit->setFixedWidth(50);
    m_lineedit->setAlignment(Qt::AlignRight);
    hbox->addWidget(m_lineedit);

    connect(m_lineedit, SIGNAL(returnPressed()), this, SLOT(valueCommitted()));

    m_slider = new QSlider(Qt::Horizontal);
    m_slider->setFixedWidth(100);
    m_slider->setRange(0, 1000);
    hbox->addWidget(m_slider);

    connect(m_slider, SIGNAL(valueChanged(int)), this, SLOT(sliderChanged()));

    setLayout(hbox);

    m_lineedit->setText(QString::number(0));
    valueCommitted();
}

void ParameterControl::valueCommitted()
{
    float value = m_lineedit->text().toFloat();

    m_slider->blockSignals(true);
    m_slider->setValue((int)(value * 100.0f + 0.5f));
    m_slider->blockSignals(false);

    g_musicsystem->setParameterValue(m_param_id, value);
}

void ParameterControl::sliderChanged()
{
    float range = m_slider->maximum() - m_slider->minimum();
    float value = m_slider->value() / 100.0f;
    m_lineedit->setText(QString::number(value));

    valueCommitted();
}

fmod_musicplayer::fmod_musicplayer(QWidget *parent, Qt::WFlags flags)
    : QMainWindow(parent, flags)
{
    m_restartFMODonload = false;
    m_volume            = 1.0f;
    m_paused            = false;
    m_mute              = false;

    m_cuescrollarea = new QScrollArea;
    m_cuescrollarea->setFrameShape(QFrame::NoFrame);
    m_cuescrollarea->setWidgetResizable(true);
    m_parameterscrollarea = new QScrollArea;
    m_parameterscrollarea->setFrameShape(QFrame::NoFrame);
    m_parameterscrollarea->setWidgetResizable(true);
    ui.setupUi(this);
    ui.cueGroupBox->setLayout(new QVBoxLayout);
    ui.cueGroupBox->layout()->setContentsMargins(0, 0, 0, 0);
    ui.cueGroupBox->layout()->addWidget(m_cuescrollarea);
    ui.paramGroupBox->setLayout(new QVBoxLayout);
    ui.paramGroupBox->layout()->setContentsMargins(0, 0, 0, 0);
    ui.paramGroupBox->layout()->addWidget(m_parameterscrollarea);

    restartFMOD();
    startTimer(15);
    loadSettings();
    loadProject(m_projectfullpath);
}

fmod_musicplayer::~fmod_musicplayer()
{
    FMOD_RESULT result;
    F_ASSERT((result = g_eventsystem->release()) == FMOD_OK);
}

void fmod_musicplayer::restartFMOD()
{
    FMOD_RESULT result;

    /*
        Shut down FMOD
    */
    if (g_eventsystem)
    {
        F_ASSERT((result = g_eventsystem->release()) == FMOD_OK);
    }
    g_system      = 0;
    g_musicsystem = 0;
    g_project     = 0;

    /*
        And restart it again
    */
    F_ASSERT((result = FMOD::EventSystem_Create(&g_eventsystem)) == FMOD_OK);
    F_ASSERT((result = g_eventsystem->getSystemObject(&g_system)) == FMOD_OK);
    FMOD_SPEAKERMODE speakermode;
    F_ASSERT((result = g_system->getDriverCaps(0, 0, 0, &speakermode)) == FMOD_OK);
    F_ASSERT((result = g_system->setSpeakerMode(speakermode)) == FMOD_OK);
    int samplerate;
    FMOD_SOUND_FORMAT format;
    FMOD_DSP_RESAMPLER resamplemethod;
    F_ASSERT((result = g_system->getSoftwareFormat(&samplerate, &format, 0,
                                                   0, &resamplemethod, 0)) == FMOD_OK);
    F_ASSERT((result = g_system->setSoftwareFormat(samplerate, format, 0,
                                                   16, resamplemethod)) == FMOD_OK);
    F_ASSERT((result = g_eventsystem->init(64, FMOD_INIT_NORMAL | FMOD_INIT_ENABLE_PROFILE,
                                           0, FMOD_EVENT_INIT_NORMAL)) == FMOD_OK);
}

void fmod_musicplayer::loadProject(QString fullpath)
{
    FMOD_RESULT result;
    QFileInfo   fileinfo(fullpath);
    QString     filepath       = fileinfo.canonicalPath() + "/";
    QString     filename       = fileinfo.fileName();

    if (fullpath.isEmpty())
    {
        return;
    }

    foreach(CueInfo info, m_cues.values())
    {
        F_ASSERT((result = info.prompt->release()) == FMOD_OK);
    }

    m_cues.clear();
    m_param.clear();
    rebuildDisplay();

    if (m_restartFMODonload)
    {
        restartFMOD();
    }

    if (g_project)
    {
        F_ASSERT((result = g_eventsystem->unload()) == FMOD_OK);
        g_project = 0;
    }

    m_projectfullpath = fullpath;
    saveSettings();

    /*
        Load the project
    */
    F_ASSERT((result = g_eventsystem->setMediaPath(filepath.toAscii())) == FMOD_OK);

    QByteArray encryptionKey(m_encryptionkey.toAscii());

    FMOD_EVENT_LOADINFO loadinfo;
    memset(&loadinfo, 0, sizeof(loadinfo));
    loadinfo.size = sizeof(loadinfo);
    loadinfo.encryptionkey = encryptionKey.data();

    F_ASSERT((result = g_eventsystem->load(filename.toAscii(), &loadinfo, &g_project)) == FMOD_OK);
    F_ASSERT((result = g_eventsystem->getMusicSystem(&g_musicsystem)) == FMOD_OK);

    F_ASSERT((result = g_musicsystem->setVolume(m_volume)) == FMOD_OK);
    F_ASSERT((result = g_musicsystem->setPaused(m_paused)) == FMOD_OK);
    F_ASSERT((result = g_musicsystem->setMute(m_mute)) == FMOD_OK);

    FMOD_MUSIC_ITERATOR it;

    result = g_musicsystem->getParameters(&it);
    if (result == FMOD_OK)
    {
        if(!it.value)
        {
            result = g_musicsystem->getCues(&it);
        }
    }

    if ((result == FMOD_OK) && it.value)
    {
        // project contained music metadata, so use that

        // Get IDs for each parameter
        F_ASSERT(g_musicsystem->getParameters(&it) == FMOD_OK);
        while(it.value)
        {
            m_param[it.value->name] = it.value->id;

            F_ASSERT(g_musicsystem->getNextParameter(&it) == FMOD_OK);
        }

        // Get prompts for each cue
        F_ASSERT(g_musicsystem->getCues(&it) == FMOD_OK);
        while(it.value)
        {
            FMOD::MusicPrompt *prompt;
            F_ASSERT((result = g_musicsystem->prepareCue(it.value->id, &prompt)) == FMOD_OK);
            m_cues[it.value->name].prompt = prompt;
            m_cues[it.value->name].id = it.value->id;

            F_ASSERT(g_musicsystem->getNextCue(&it) == FMOD_OK);
        }
    }
    else
    {
        // project didn't contain music metadata; fall back to parsing the header file
        QFileInfo   headerfileinfo;
        QString     headerfilename = fileinfo.canonicalPath() + "/" + fileinfo.baseName() + ".h";

        headerfileinfo.setFile(headerfilename);
        if (!headerfileinfo.exists())
        {
            QString s = "Couldn't find header file:\n'%1'\n\n"
                        "Please rebuild '%2' with header files enabled.\n"
                        "Alternatively, rebuild with FMOD Designer 4.19.00 or greater.";
            s = s.arg(headerfilename).arg(filename);
            QMessageBox::critical(this, APP_NAME, s);
            return;
        }

        QFile headerfile(headerfilename);
        if (!headerfile.open(QFile::ReadOnly))
        {
            QString s = "Couldn't open header file:\n'%1'\n\n"
                        "Please rebuild '%2' with header files enabled.\n"
                        "Alternatively, rebuild with FMOD Designer 4.19.00 or greater.";
            s = s.arg(headerfilename).arg(filename);
            QMessageBox::critical(this, APP_NAME, s);
            return;
        }

        QTextStream headerstream(&headerfile);
        QString     headerline;
        QRegExp     paramrx(".*\\s+(MUSICPARAM_.+)\\s+\\=\\s+(\\d+)");
        QRegExp     cuerx(".*\\s+(MUSICCUE_.+)\\s+\\=\\s+(\\d+)");
        QMap<QString, int> tmp_cue;

        do
        {
            headerline = headerstream.readLine();

            if (paramrx.indexIn(headerline) != -1)
            {
                QString paramname  = paramrx.cap(1);
                int     paramvalue = paramrx.cap(2).toInt();
                m_param[paramname] = paramvalue;
            }
            else if (cuerx.indexIn(headerline) != -1)
            {
                QString cuename  = cuerx.cap(1);
                int     cuevalue = cuerx.cap(2).toInt();
                tmp_cue[cuename] = cuevalue;
            }

        } while (!headerline.isNull());

        headerfile.close();

        /*
            Get prompts for each cue
        */
        foreach(QString name, tmp_cue.keys())
        {
            FMOD::MusicPrompt *prompt;
            result = g_musicsystem->prepareCue(tmp_cue[name], &prompt);
            if (result == FMOD_OK)
            {
                m_cues[name].prompt = prompt;
                m_cues[name].id = tmp_cue[name];
            }
        }
    }

    rebuildDisplay();
}

void fmod_musicplayer::rebuildDisplay()
{
    /*
        Delete existing widgets
    */
    while (!m_cuecontrols.isEmpty())
    {
        delete m_cuecontrols.takeFirst();
    }
    while (!m_parametercontrols.isEmpty())
    {
        delete m_parametercontrols.takeFirst();
    }
    delete m_cuescrollarea->widget();
    delete m_parameterscrollarea->widget();

    QVBoxLayout *vbox;
 
    /*
        Add cue buttons
    */
    vbox = new QVBoxLayout;

    QMapIterator<QString, CueInfo> cue_it(m_cues);
    while (cue_it.hasNext())
    {
        cue_it.next();
        CueControl *c = new CueControl(cue_it.key(), cue_it.value().id,
                                       cue_it.value().prompt, ui.cueGroupBox);
        m_cuecontrols.append(c);
        vbox->addWidget(c);
    }

    vbox->addStretch(1);

    QWidget* cueWidget = new QWidget;
    cueWidget->setLayout(vbox);
    m_cuescrollarea->setWidget(cueWidget);

    /*
        Add param lineedits
    */
    vbox = new QVBoxLayout;

    QMapIterator<QString, int> paramit(m_param);
    while (paramit.hasNext())
    {
        paramit.next();
        ParameterControl *b = new ParameterControl(paramit.key(),
                                                   paramit.value(),
                                                   ui.paramGroupBox);

        m_parametercontrols.append(b);
        vbox->addWidget(b);
    }

    vbox->addStretch(1);

    QWidget* parameterWidget = new QWidget;
    parameterWidget->setLayout(vbox);
    m_parameterscrollarea->setWidget(parameterWidget);

    setWindowTitle(QString(APP_NAME) + " - " + m_projectfullpath);
}

void fmod_musicplayer::loadSettings()
{
    QSettings settings(COMPANY_NAME, APP_NAME);

    m_projectfullpath   = settings.value(SETTINGS_PROJECTFULLPATH, "").toString();
    m_restartFMODonload = settings.value(SETTINGS_RESTARTFMODONLOAD, false).toBool();
    m_encryptionkey     = settings.value(SETTINGS_ENCRYPTIONKEY, "").toString();

    ui.actionRestart_FMOD_on_load->setChecked(m_restartFMODonload);
}

void fmod_musicplayer::saveSettings()
{
    QSettings settings(COMPANY_NAME, APP_NAME);

    settings.setValue(SETTINGS_PROJECTFULLPATH,   m_projectfullpath);
    settings.setValue(SETTINGS_RESTARTFMODONLOAD, m_restartFMODonload);
    settings.setValue(SETTINGS_ENCRYPTIONKEY, m_encryptionkey);
}

void fmod_musicplayer::timerEvent(QTimerEvent *event)
{
    FMOD_RESULT result = g_eventsystem->update();
    if (result != FMOD_OK)
    {
        F_ASSERT(result == FMOD_OK);
    }
}

void fmod_musicplayer::SLEEP(int ms)
{
    for (int i=0; i < (ms / 10); i++)
    {
        Sleep(10);
        qApp->processEvents();
    }
}

void fmod_musicplayer::on_actionLoad_triggered()
{
    QString fullpath = QFileDialog::getOpenFileName(this, "Choose a file", QString::null, "FMOD Event Files (*.fev)");
    loadProject(fullpath);
}

void fmod_musicplayer::on_actionReload_triggered()
{
    loadProject(m_projectfullpath);
}

void fmod_musicplayer::on_actionExit_triggered()
{
    QApplication::exit(0);
}

void fmod_musicplayer::on_actionAbout_triggered()
{
    QString s;
    s.sprintf("%s version %d.%d.%d (%s)\r\nCopyright (c), Firelight Technologies Pty, Ltd. 2008-2011.", APP_NAME, APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_REVISION, __DATE__);
    QMessageBox::about(this, APP_NAME, s);
}

void fmod_musicplayer::on_actionReset_triggered()
{
    FMOD_RESULT result;

    if (g_musicsystem)
    {
        F_ASSERT((result = g_musicsystem->reset()) == FMOD_OK);
    }
}

void fmod_musicplayer::on_actionPause_triggered(bool checked)
{
    FMOD_RESULT result;

    if (g_musicsystem)
    {
        F_ASSERT((result = g_musicsystem->setPaused(checked)) == FMOD_OK);
        m_paused = checked;
    }
}

void fmod_musicplayer::on_actionMute_triggered(bool checked)
{
    FMOD_RESULT result;

    if (g_musicsystem)
    {
        F_ASSERT((result = g_musicsystem->setMute(checked)) == FMOD_OK);
        m_mute = checked;
    }
}

void fmod_musicplayer::on_actionEncryptionKey_triggered()
{
    bool ok;
    QString newKey = QInputDialog::getText(this, "Enter Encryption Key", "Encryption Key", QLineEdit::Normal, m_encryptionkey, &ok);
    if(ok)
    {
        m_encryptionkey = newKey;
        saveSettings();
    }
}

void fmod_musicplayer::on_actionRestart_FMOD_on_load_triggered(bool checked)
{
    m_restartFMODonload = checked;
    saveSettings();
}

void fmod_musicplayer::on_volumeSlider_valueChanged(int value)
{
    FMOD_RESULT result;

    m_volume = (float)value / 10000.0f;
    QString s;
    s.sprintf("%.02f", m_volume);
    ui.volumeLabel->setText(s);

    if (g_musicsystem)
    {
        F_ASSERT((result = g_musicsystem->setVolume(m_volume)) == FMOD_OK);
    }
}

void fmod_musicplayer::on_actionTest_triggered()
{
#if 0
    FMOD_RESULT result;

    /*
        Does data get unloaded properly?
    */
    loadProject(m_projectfullpath);
    F_ASSERT((result = m_cues.values().first()->begin()) == FMOD_OK);
    F_ASSERT((result = m_cues.values().first()->end()) == FMOD_OK);
    SLEEP(1000);
    F_ASSERT((result = g_project->release()) == FMOD_OK);
    SLEEP(1000);
    /*
        Is data still loaded?
    */
    int channelsplaying;
    F_ASSERT((result = g_system->getChannelsPlaying(&channelsplaying)) == FMOD_OK);
    F_ASSERT_X(!channelsplaying, (QString(__FILE__) + " (" + QString::number(__LINE__) + ")").toAscii(), "Data was still loaded after project release");

    loadProject(m_projectfullpath);
#endif
}

void fmod_musicplayer::on_actionLoadSounds_triggered()
{
    if (g_musicsystem)
    {
        g_musicsystem->loadSoundData();     // ignoring return code intentionally
    }
}

void fmod_musicplayer::on_actionFreeSounds_triggered()
{
    if (g_musicsystem)
    {
        g_musicsystem->freeSoundData();     // ignoring return code intentionally
    }
}

#include "fmod_musicplayer.moc"
