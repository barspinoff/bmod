#include "preferences_dialog.h"
#include "sound_manager.h"
#include <QLabel>
#include <QLayout>
#include <QGroupBox>
#include <QPushButton>

const char * PreferencesDialog::name = "Preferences";

PreferencesDialog::PreferencesDialog(QWidget *parent) : QDialog(parent)
{  
    //Set up the preferences menu
    QGridLayout *layoutMain = new QGridLayout();

    /*
        Preferences
    */
    {
        QLabel *labelOutputMode = new QLabel("Output Mode:");
        comboOutputMode = new QComboBox();

        QLabel *labelDriver = new QLabel("Driver:");
        comboDriver = new QComboBox();

        QLabel *labelBufferSize = new QLabel("Buffer size:");
        sliderBufferSize = new EnhancedSlider(1, 2048, 1024, 100, 0);

        QLabel *labelWarning = new QLabel("The settings will take effect "
                                          "next time FMOD Sandbox is openend.");

        QVBoxLayout *layoutSoundProperties = new QVBoxLayout();
        layoutSoundProperties->addWidget(labelOutputMode);
        layoutSoundProperties->addWidget(comboOutputMode);
        layoutSoundProperties->addWidget(labelDriver);
        layoutSoundProperties->addWidget(comboDriver);
        layoutSoundProperties->addWidget(labelBufferSize);
        layoutSoundProperties->addWidget(sliderBufferSize);
        layoutSoundProperties->addWidget(labelWarning);

        //PAS - TODO: add a note "the settings will take effect the next time 
        //                          FMOD Sandbox is loaded."

        QGroupBox *gbSoundProperties = new QGroupBox("Sound Preferences");
        gbSoundProperties->setLayout(layoutSoundProperties);
        layoutMain->addWidget(gbSoundProperties, 0, 0);
    }

    /*
        Controls
    */
    {
        QHBoxLayout *layoutcontrols = new QHBoxLayout();
        QPushButton *buttonOk     = new QPushButton("Ok");
        QPushButton *buttonReset  = new QPushButton("Reset");
        QPushButton *buttonCancel = new QPushButton("Cancel");
        connect(comboOutputMode, SIGNAL(currentIndexChanged(int)), this, SLOT(slotRefreshDriverList()));
        connect(buttonReset,     SIGNAL(clicked(bool)),            this, SLOT(slotResetSettings() ));
        connect(buttonOk,        SIGNAL(clicked(bool)),            this, SLOT(accept()));
        connect(buttonCancel,    SIGNAL(clicked(bool)),            this, SLOT(reject()));

        layoutcontrols->addWidget(buttonOk);
        layoutcontrols->addWidget(buttonReset);
        layoutcontrols->addWidget(buttonCancel);
        layoutMain->addLayout(layoutcontrols, 1, 0);
    }

    this->setWindowTitle(PreferencesDialog::name);
    this->setLayout(layoutMain);
}

void PreferencesDialog::updateDialog()
{
    comboOutputMode->clear();
    QList<QString> outputModeNames = SoundManager::getSingleton()->getOutputModeNames();
    foreach(QString name, outputModeNames)
    {
        comboOutputMode->addItem(name);
    }
    comboOutputMode->setCurrentIndex(
        comboOutputMode->findText(
        SoundManager::getSingleton()->getCurrentOutputModeName()));

    comboDriver->clear();
    QList<QString> driverNames = SoundManager::getSingleton()->getDriverNames();
    foreach(QString name, driverNames)
    {
        comboDriver->addItem(name);
    }
    comboDriver->setCurrentIndex(SoundManager::getSingleton()->getCurrentDriverIndex());

    sliderBufferSize->setValue(SoundManager::getSingleton()->getDSPBufferSize());
}


void PreferencesDialog::updateProject() const
{
    SoundManager::getSingleton()->setStartUpSettings(
        comboOutputMode->currentText(),
        comboDriver->currentIndex(),
        sliderBufferSize->getValue());
}


/*
    SLOTS
*/
void PreferencesDialog::slotResetSettings()
{
    SoundManager::getSingleton()->setStartUpSettings(QString(""), 0, (unsigned int)-1);
    updateDialog();
}

void PreferencesDialog::slotShowDialog()
{
    updateDialog();
    if (exec())
    {
        updateProject();
    }
}

void PreferencesDialog::slotRefreshDriverList()
{
    comboDriver->clear();
    QList<QString> driverNames = 
        SoundManager::getSingleton()->getDriverNames(comboOutputMode->currentText());
    foreach(QString name, driverNames)
    {
        comboDriver->addItem(name);
    }
    comboDriver->setCurrentIndex(SoundManager::getSingleton()->getCurrentDriverIndex());
}
