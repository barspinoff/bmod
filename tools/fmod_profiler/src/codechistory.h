#ifndef CODECHISTORY_H
#define CODECHISTORY_H

#include <QList>
#include <QObject>
#include <QtEndian>
#include "profilernetwork.h"
#include "fmod_profile_codec_pkt.h"

#define CODEC_HISTORY_BUFFER_SIZE 100

struct CodecUsageSnapshot
{
    int mpeg;
    int mpegTotal;
    int adpcm;
    int adpcmTotal;
    int xma;
    int xmaTotal;
    int raw;
    int rawTotal;
};

class CodecHistory : public QObject
{
    Q_OBJECT

  private:

    ProfilerNetwork             *mProfilerNetwork;
    QList<CodecUsageSnapshot>   *mUsageList;
    int                          mMaximumValue;

  private slots:

    void slotPacketArrived();

  public:

    CodecHistory(ProfilerNetwork *profilerNetwork);
    ~CodecHistory();

    QList<CodecUsageSnapshot>*  getHistoryList();
    int                         getMaximumValue();

  signals:

    void statusChanged(QString status);
    void historyUpdated(int numNewSnapshots);
};

#endif  // CODECHISTORY_H