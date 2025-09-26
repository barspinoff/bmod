#ifndef PROFILERLINEGRAPH_H
#define PROFILERLINEGRAPH_H    

#include "channelhistory.h"
#include "codechistory.h"
#include "cpuhistory.h"
#include "linegraph.h"
#include "linegraphcontrol.h"
#include <QFrame>
#include <QVBoxLayout>

class ProfilerLineGraph : public QWidget
{
    Q_OBJECT

  private:

    LineGraph         *mLineGraph;
    QVBoxLayout       *mLineGraphLayout;
    QFrame            *mLineGraphFrame;
    LineGraphControl  *mLineGraphControl;
    QVBoxLayout       *mWidgetLayout;

  public:

    ProfilerLineGraph(CPUHistory *cpuHistory, ChannelHistory *channelHistory, CodecHistory *codecHistory, QWidget* parent = NULL, Qt::WindowFlags flags = 0);
    ~ProfilerLineGraph();

  private slots:
  
    void slotShowGraphControl();
};

#endif  // PROFILERLINEGRAPH_H
