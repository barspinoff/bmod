#include "project_properties_dialog.h"
#include "sound_manager.h"
#include <QLabel>
#include <QLayout>
#include <QGroupBox>
#include <QPushButton>

const char * ProjectPropertiesDialog::name = "Project Properties";

ProjectPropertiesDialog::ProjectPropertiesDialog(QWidget *parent) : QDialog(parent)
{  
    //Set up the preferences menu
    QGridLayout *layoutMain = new QGridLayout();

    /*
        Sound Properties 3D
    */
    {
        QVBoxLayout *layoutSoundProperties = new QVBoxLayout();
        QGroupBox *gbSoundProperties = new QGroupBox("3D Sound Properties");
        QLabel *labelDoppler = new QLabel("Doppler Scale:");
        sliderDoppler = new EnhancedSlider(0.0f, 5.0f, 1.0f);

        QLabel *labelDistance = new QLabel("Distance Factor:");
        sliderDistance = new EnhancedSlider(0.0f, 1000.0f, 1.0f);

        QLabel *labelRolloff = new QLabel("Rolloff Scale:");
        sliderRolloff = new EnhancedSlider(0.0f, 5.0f, 1.0f);
        
        layoutSoundProperties->addWidget(labelDoppler);
        layoutSoundProperties->addWidget(sliderDoppler);
        layoutSoundProperties->addWidget(labelDistance);
        layoutSoundProperties->addWidget(sliderDistance);
        layoutSoundProperties->addWidget(labelRolloff);
        layoutSoundProperties->addWidget(sliderRolloff);

        gbSoundProperties->setLayout(layoutSoundProperties);
        layoutMain->addWidget(gbSoundProperties, 0, 0);
    }

    /*
        Controls
    */
    {
        QHBoxLayout *layoutcontrols = new QHBoxLayout();
        QPushButton *buttonOk     = new QPushButton("Ok");
        QPushButton *buttonCancel = new QPushButton("Cancel");
        connect(buttonOk,     SIGNAL( clicked(bool) ), this, SLOT( accept() ));
        connect(buttonCancel, SIGNAL( clicked(bool) ), this, SLOT( reject() ));

        layoutcontrols->addWidget(buttonOk);
        layoutcontrols->addWidget(buttonCancel);
        layoutMain->addLayout(layoutcontrols, 1, 0);
    }

    this->setWindowTitle(ProjectPropertiesDialog::name);
    this->setLayout(layoutMain);
}

void ProjectPropertiesDialog::updateDialog()
{
    float doppler, distance, rolloff;
    SoundManager::getSingleton()->get3DSoundProperties(&doppler, &distance, &rolloff);
    sliderDoppler->setValue(doppler);
    sliderDistance->setValue(distance);
    sliderRolloff->setValue(rolloff);
}

void ProjectPropertiesDialog::updateProject() const
{
    float doppler, distance, rolloff;
    doppler = sliderDoppler->getValue();
    distance = sliderDistance->getValue();
    rolloff = sliderRolloff->getValue();
    SoundManager::getSingleton()->set3DSoundProperties(doppler, distance, rolloff);
}

void ProjectPropertiesDialog::slotShowDialog()
{
    updateDialog();
    if (exec())
    {
        updateProject();
    }
}