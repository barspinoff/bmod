#ifndef PREFERENCES_DIALOG_H
#define PREFERENCES_DIALOG_H

#include <QDialog>
#include <QComboBox>
#include "collapsible_subsection.h"

class PreferencesDialog : public QDialog
{
    Q_OBJECT

public:
    PreferencesDialog(QWidget *parent = 0);
    static const char * name;

public slots:
    void slotShowDialog();
    void slotResetSettings();
    void slotRefreshDriverList();

private:
    QComboBox          *comboOutputMode;
    QComboBox          *comboDriver;
    EnhancedSlider     *sliderBufferSize;

    void updateDialog();
    void updateProject() const;
};

#endif //PREFERENCES_DIALOG_H