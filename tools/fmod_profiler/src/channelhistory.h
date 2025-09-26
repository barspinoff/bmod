#ifndef CHANNELHISTORY_H
#define CHANNELHISTORY_H

#include <QList>
#include <QObject>
#include <QtEndian>
#include "profilernetwork.h"
#include "fmod_profile_channel_pkt.h"

#define CHANNEL_HISTORY_BUFFER_SIZE 100

struct ChannelUsageSnapshot
{
    int hardware;
    int hardwareTotal;
    int software;
    int softwareTotal;
    int real;
    int realTotal;
    int emulated;
    int emulatedTotal;
    int playing;
    int playingTotal;
};

class ChannelHistory : public QObject
{
    Q_OBJECT

  private:

    ProfilerNetwork              *mProfilerNetwork;
    QList<ChannelUsageSnapshot>  *mUsageList;
    int                           mMaximumValue;

  private slots:

    void slotPacketArrived();

  public:

    ChannelHistory(ProfilerNetwork *profilerNetwork);
    ~ChannelHistory();

    QList<ChannelUsageSnapshot>* getHistoryList();
    int                          getMaximumValue();

  signals:

    void statusChanged(QString status);
    void historyUpdated(int numNewSnapshots);
};

#endif  // CHANNELHISTORY_H