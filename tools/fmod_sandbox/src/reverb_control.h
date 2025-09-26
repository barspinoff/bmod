#ifndef REVERB_CONTROL_H
#define REVERB_CONTROL_H

#include <QWidget>


class QComboBox;
class PixmapButton; 


class ReverbControl : public QWidget
{
    Q_OBJECT

public: 
    ReverbControl(QWidget *parent = NULL);


public slots:
    void slotUpdateAvailableReverbs();
    void slotSetSystemReverb(const QString& presetname);
    void slotToggleReverbOnOff();
      
protected:
    QComboBox    *mReverbCombo;
    PixmapButton *mOnOffButton;

};

#endif
