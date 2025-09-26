#include "profilerlinegraph.h"

ProfilerLineGraph::ProfilerLineGraph(CPUHistory *cpuHistory, ChannelHistory *channelHistory, CodecHistory *codecHistory, QWidget* parent, Qt::WindowFlags flags)
    : QWidget(parent, flags)
{
    mLineGraph         = new LineGraph();
    mLineGraphLayout   = new QVBoxLayout();
    mLineGraphFrame    = new QFrame();
    mLineGraphControl  = new LineGraphControl(mLineGraph, cpuHistory, channelHistory, codecHistory, this);
    mWidgetLayout      = new QVBoxLayout();

    connect(mLineGraph, SIGNAL(optionsClicked()), this, SLOT(slotShowGraphControl()));

    mLineGraphLayout->setContentsMargins(0, 0, 0, 0);
    mLineGraphLayout->addWidget(mLineGraph);

    mLineGraphFrame->setFrameStyle(QFrame::Panel | QFrame::Sunken);
    mLineGraphFrame->setLayout(mLineGraphLayout);

    mWidgetLayout->setContentsMargins(0, 0, 0, 0);
    mWidgetLayout->addWidget(mLineGraphFrame);

    this->setLayout(mWidgetLayout);
}

ProfilerLineGraph::~ProfilerLineGraph()
{

}

void ProfilerLineGraph::slotShowGraphControl()
{
    mLineGraphControl->show();
    mLineGraphControl->raise();
    mLineGraphControl->activateWindow();
}
