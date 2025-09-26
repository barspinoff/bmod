#ifndef LINEGRAPHCONTROL_H
#define LINEGRAPHCONTROL_H

#include "linegraph.h"
#include "cpuhistory.h"
#include "channelhistory.h"
#include "codechistory.h"
#include <QColor>
#include <QDialog>
#include <QEvent>
#include <QPushButton>
#include <QSpinBox>
#include <QString>
#include <QTabWidget>
#include <QVBoxLayout>

class LineGraphLegendItem;

class LineGraphControl : public QDialog
{
    Q_OBJECT

  private:

    LineGraph                                 *mLineGraph;
    CPUHistory                                *mCPUHistory;
    ChannelHistory                            *mChannelHistory;
    CodecHistory                              *mCodecHistory;
    QHash<LineGraphLegendItem*, LineValues*>   mLegendLineMap;
    QHash<QSpinBox*, LineValuesGroup*>         mSpinboxGroupMap;
    QPoint                                     mLastPosition;
    
    LineValuesGroup                           *mCPUGroup;
    LineGraphLegendItem                       *mCPUDSPLegendItem;
    LineGraphLegendItem                       *mCPUStreamLegendItem;
    LineGraphLegendItem                       *mCPUGeometryLegendItem;
    LineGraphLegendItem                       *mCPUUpdateLegendItem;
    LineGraphLegendItem                       *mCPUTotalLegendItem;
    QLabel                                    *mCPUMaxSpinBoxLabel;
    QSpinBox                                  *mCPUMaxSpinBox;
    QHBoxLayout                               *mCPUMaxLayout;
    QVBoxLayout                               *mCPUDataPageLayout;
    QWidget                                   *mCPUDataPage;

    LineValuesGroup                           *mChannelGroup;
    LineGraphLegendItem                       *mChannelHardwareLegendItem;
    LineGraphLegendItem                       *mChannelSoftwareLegendItem;
    LineGraphLegendItem                       *mChannelRealLegendItem;
    LineGraphLegendItem                       *mChannelVirtualLegendItem;
    LineGraphLegendItem                       *mChannelPlayingLegendItem;
    QLabel                                    *mChannelMaxSpinBoxLabel;
    QSpinBox                                  *mChannelMaxSpinBox;
    QHBoxLayout                               *mChannelMaxLayout;
    QVBoxLayout                               *mChannelDataPageLayout;
    QWidget                                   *mChannelDataPage;

    LineValuesGroup                           *mCodecGroup;
    LineGraphLegendItem                       *mCodecMPEGLegendItem;
    LineGraphLegendItem                       *mCodecADPCMLegendItem;
    LineGraphLegendItem                       *mCodecXMALegendItem;
    LineGraphLegendItem                       *mCodecPCMLegendItem;
    QLabel                                    *mCodecMaxSpinBoxLabel;
    QSpinBox                                  *mCodecMaxSpinBox;
    QHBoxLayout                               *mCodecMaxLayout;
    QVBoxLayout                               *mCodecDataPageLayout;
    QWidget                                   *mCodecDataPage;
    
    QTabWidget                                *mDataTypeTab;
    QPushButton                               *mDoneButton;
    QHBoxLayout                               *mDoneLayout;
    QVBoxLayout                               *mDialogLayout;

    LineGraphLegendItem*    createLineAndLegendItem (LineValuesGroup *group, QString name, QColor color);
    void                    showEvent               (QShowEvent *evt);
    void                    hideEvent               (QHideEvent *evt);

  public:

    LineGraphControl(LineGraph *lineGraph, CPUHistory *cpuHistory, ChannelHistory *channelHistory, CodecHistory *codecHistory, QWidget *parent = NULL, Qt::WindowFlags flags = 0);
    ~LineGraphControl();

  private slots:

    void slotLegendItemClicked(bool checked);
    void slotMaxSpinBoxChanged(int maximum);
    void slotProcessCPUHistory(int numNewSnapshots);
    void slotProcessChannelHistory(int numNewSnapshots);
    void slotProcessCodecHistory(int numNewSnapshots);
};


class LineGraphLegendItem : public QWidget
{
    Q_OBJECT

  private:

    static const int ICON_SIZE = 15;

    QCheckBox               *mActiveCheckBox;
    ProfilerSimpleLabel     *mValueLabel;
    QFrame                  *mColorChipFrame;
    QHBoxLayout             *mWidgetLayout;
    float                    mValue;
    float                    mMaximumValue;
    QString                  mDisplayUnit;
    int                      mDisplayPrecision;
    
    void                     updateValue();
    
  public:

    LineGraphLegendItem           (QWidget *parent = NULL, Qt::WindowFlags flags = 0);
    ~LineGraphLegendItem          ();

    bool     getChecked           ();
    void     setChecked           (bool check);
    QColor   getChipColor         ();
    void     setChipColor         (QColor color);
    QString  getText              ();
    void     setText              (QString text);
    float    getValue             ();
    void     setValue             (float value);
    float    getMaximumValue      ();
    void     setMaximumValue      (float value);
    QString  getDisplayUnit       ();
    void     setDisplayUnit       (QString displayUnit);
    int      getDisplayPrecision  ();
    void     setDisplayPrecision  (int displayPrecision);

  private slots:

    void slotActiveCheckBoxStatusChanged(int state);

  signals:

    void checkedStatusChanged(bool checked);
};

#endif // LINEGRAPHCONTROLDIALOG_H
