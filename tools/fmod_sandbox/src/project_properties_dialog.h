#ifndef PROJECT_PROPERTIES_DIALOG_H
#define PROJECT_PROPERTIES_DIALOG_H

#include <QDialog>
#include "collapsible_subsection.h"

class ProjectPropertiesDialog : public QDialog
{
    Q_OBJECT

public:
    ProjectPropertiesDialog(QWidget *parent = 0);
    static const char * name;

public slots:
    void slotShowDialog();

private:
    EnhancedSlider     *sliderDoppler;
    EnhancedSlider     *sliderDistance;
    EnhancedSlider     *sliderRolloff;

    void updateDialog();
    void updateProject() const;
};

#endif //PROJECT_PROPERTIES_DIALOG_H