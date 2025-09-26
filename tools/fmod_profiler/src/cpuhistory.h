#ifndef CPUHISTORY_H
#define CPUHISTORY_H

#include <QList>
#include <QObject>
#include <QtEndian>
#include "profilernetwork.h"
#include "fmod_profile_cpu_pkt.h"

#define CPU_HISTORY_BUFFER_SIZE 100

struct CPUUsageSnapshot
{
    float dsp;
    float stream;
    float geometry;
    float update;
    float total;
};

class CPUHistory : public QObject
{
    Q_OBJECT

  private:

    ProfilerNetwork          *mProfilerNetwork;
    QList<CPUUsageSnapshot>  *mUsageList;

  private slots:

    void slotPacketArrived();

  public:

    CPUHistory(ProfilerNetwork *profilerNetwork);
    ~CPUHistory();

    QList<CPUUsageSnapshot>* getHistoryList();

  signals:

    void statusChanged(QString status);
    void historyUpdated(int numNewSnapshots);
};

#endif  // CPUHISTORY_H