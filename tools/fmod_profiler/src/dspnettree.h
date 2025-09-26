#ifndef DSPNETTREE_H
#define DSPNETTREE_H

#include <QObject>
#include <QByteArray>
#include <QHash>
#include "dspnetnode.h"
#include "profilernetwork.h"
#include "fmod_profile_dsp_pkt.h"

class DSPNetTree : public QObject
{
    Q_OBJECT

  public:

    DSPNetTree(ProfilerNetwork *profilerNetwork);
    ~DSPNetTree();

    DSPNetNode*                 getDSPNetNodeHead() const;
    float                       getDSPNetCPUUsage() const;
    unsigned int                getMaxNumChannels() const;

  private:

    void                        processData();
    DSPNetNode*                 createNodes();
    bool                        validPacket(const FMOD::ProfileDspRawNode *packet);
    void                        deleteCreatedNodes();
    float                       unpackVolume(unsigned int index, unsigned char volumeData[10]);

    ProfilerNetwork            *mProfilerNetwork;
    QByteArray                  mRawData;
    FMOD::ProfileDspRawNode    *mCurrentDataNode;
    QHash<int, DSPNetNode*>    *mCreatedNodeList;
    DSPNetNode                 *mDSPNetHead;
    float                       mDSPNetCPUUsage;
    unsigned int                mMaxNumChannels;

  public slots:
    
    void                        slotPacketArrived();

  signals:

    void                        dspNetTreeUpdated();
    void                        statusChanged(QString status);
};

inline DSPNetNode* DSPNetTree::getDSPNetNodeHead() const
{
    return mDSPNetHead;
}

inline float DSPNetTree::getDSPNetCPUUsage() const
{
    return mDSPNetCPUUsage;
}

inline unsigned int DSPNetTree::getMaxNumChannels() const
{
    return mMaxNumChannels;
}

#endif // DSPNETTREE_H