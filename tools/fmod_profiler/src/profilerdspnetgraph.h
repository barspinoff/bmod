#ifndef PROFILERDSPNETGRAPH_H
#define PROFILERDSPNETGRAPH_H

#include <QCheckBox>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>
#include "dspnetgraph.h"
#include "dspnettree.h"

class ProfilerDSPNetGraph : public QWidget
{
    Q_OBJECT

  private:

    DSPNetTree   *mDSPNetTree;
    QPoint        mLastMousePressPoint;

    /*
        UI 
    */
    DSPNetGraph  *mDSPNetGraph;
    QWidget      *mCornerWidget;
    QScrollArea  *mGraphScrollArea;
    QCheckBox    *mShowExcessiveCheckBox;
    QCheckBox    *mShowInactiveCheckBox;
	QCheckBox    *mShowCPUUsageCheckBox;
    QCheckBox    *mShowVolumeLevelsCheckBox;
    QHBoxLayout  *mShowLayout;
    QGroupBox    *mShowGroupBox;
    QLabel       *mMinCPULabel;
    QSpinBox     *mMinCPUSpinBox;
    QLabel       *mMaxCPULabel;
    QSpinBox     *mMaxCPUSpinBox;
    QCheckBox    *mInclusiveCPUCheckBox;
    QHBoxLayout  *mCPUUsageLayout;
    QGroupBox    *mCPUUsageGroupBox;
    QPushButton  *mSaveImageButton;
    QHBoxLayout  *mControlLayout;
    QVBoxLayout  *mWidgetLayout;

    bool eventFilter                    (QObject *obj, QEvent *e);
    void mousePressEvent                (QMouseEvent *e);
    void mouseReleaseEvent              (QMouseEvent *e);
    void mouseMoveEvent                 (QMouseEvent *e);

  public:

    ProfilerDSPNetGraph                 (DSPNetTree *dspNetTree, QWidget* parent = NULL, Qt::WindowFlags flags = 0);
    ~ProfilerDSPNetGraph                ();

  public slots:
    
    void slotShowExcessiveStateChanged      (int state);
    void slotShowInactiveStateChanged       (int state);
    void slotShowCPUUsageStateChanged       (int state);
    void slotShowVolumeLevelsStateChanged   (int state);
    void slotMinCPUValueChanged             (int value);
    void slotMaxCPUValueChanged             (int value);
    void slotInclusiveCPUStateChanged       (int state);
    void slotSaveImage                      ();
};

#endif // PROFILERDSPNETGRAPH_H
