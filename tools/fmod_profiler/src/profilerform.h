#ifndef PROFILERFORM_H
#define PROFILERFORM_H

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSplitter>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include "profilernetwork.h"
#include "dspnettree.h"
#include "cpuhistory.h"
#include "channelhistory.h"
#include "codechistory.h"
#include "profilerdspnetgraph.h"
#include "profilerlinegraph.h"

#define PROFILER_DSPNET_UPDATE_RATE   100
#define PROFILER_GRAPH_UPDATE_RATE    200

class ProfilerForm : public QWidget
{
    Q_OBJECT

  public:

    ProfilerForm(QWidget* parent = NULL, Qt::WindowFlags flags = 0);
    ~ProfilerForm();

  protected:

    virtual void closeEvent(QCloseEvent * e);

  private:

    ProfilerNetwork      *mProfilerNetwork;
    DSPNetTree           *mDSPNetTree;
    CPUHistory           *mCPUHistory;
    ChannelHistory       *mChannelHistory;
    CodecHistory         *mCodecHistory;
    
    bool                  mConnecting;
    bool                  mConnected;
    bool                  mPaused;

    QLabel               *mStatusTextLabel;
    QLabel               *mStatusLabel;
    QLabel               *mIpAddressTextLabel;
    QLineEdit            *mIpAddressText;
    QLabel               *mPortTextLabel;
    QLineEdit            *mPortText;
    QPushButton          *mConnectButton;
    QPushButton          *mPauseButton;
    QHBoxLayout          *mTopControlLayout;
    ProfilerDSPNetGraph  *mDSPNetGraph;
    QSplitter            *mGraphSplitter;
    ProfilerLineGraph    *mLineGraph;
    QVBoxLayout          *mFormLayout;

    void requestData(bool request);

  public slots:
    
    void slotConnect();
    void slotPause();
    void slotStatusChanged(QString status);

  signals:

    void signalWindowClose();
};

#endif // PROFILERFORM_H
