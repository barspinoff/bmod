#include "reverb_control.h"

#include <QComboBox>
#include <QPushButton>
#include <QHBoxLayout>
#include "sound_manager.h"
#include "collapsible_subsection.h"
 

ReverbControl::ReverbControl(QWidget *parent) : QWidget(parent)
{    
    QHBoxLayout *layout = new QHBoxLayout(); 
    
    mReverbCombo = new QComboBox();
    layout->addWidget(mReverbCombo);

    mOnOffButton = Utils::createPlayStopButton();
    layout->addWidget(mOnOffButton);
    
    slotUpdateAvailableReverbs();

    this->setLayout(layout);
    
    connect(SoundManager::getSingleton(), SIGNAL(recentFilesChanged()), this, SLOT(slotUpdateAvailableReverbs()));
    connect(mReverbCombo, SIGNAL(currentIndexChanged( QString )), this, SLOT(slotSetSystemReverb( QString )));    
    connect(mOnOffButton, SIGNAL(clicked()),  this, SLOT(slotToggleReverbOnOff()));
}


void ReverbControl::slotUpdateAvailableReverbs()
{
    QList<QString> presetList = SoundManager::getSingleton()->getReverbPresets();
    
    QString current = SoundManager::getSingleton()->getSystemReverb();
    int index = -1;
    bool found = false;
    mReverbCombo->clear();
    foreach (QString preset, presetList)
    {
        mReverbCombo->addItem(preset);
        if (!found)
        {
            found = (0 == preset.compare(current));
            ++index;
        }
    }

    if (!found) {index = 0;}

    mReverbCombo->setCurrentIndex(index);    
    mOnOffButton->setChecked(SoundManager::getSingleton()->getSystemReverbEnabled());
}

void ReverbControl::slotSetSystemReverb(const QString& presetname)
{
    SoundManager::getSingleton()->setSystemReverb(presetname);
}

void ReverbControl::slotToggleReverbOnOff()
{
    if (mOnOffButton->isChecked())
    {        
        SoundManager::getSingleton()->setSystemReverbEnabled(true);
    }
    else
    {
        SoundManager::getSingleton()->setSystemReverbEnabled(false);
    }        
}