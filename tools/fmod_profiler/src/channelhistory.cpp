#include "channelhistory.h"

//////////////////////////////////////////////////////////////////////////////
// ChannelHistory
//////////////////////////////////////////////////////////////////////////////

ChannelHistory::ChannelHistory(ProfilerNetwork *profilerNetwork)
{
    mProfilerNetwork  = profilerNetwork;
    mUsageList        = new QList<ChannelUsageSnapshot>;
    mMaximumValue     = 0;

    connect(profilerNetwork, SIGNAL(packetReady()), this, SLOT(slotPacketArrived()));
}

ChannelHistory::~ChannelHistory()
{
    if (mUsageList)
    {
        delete(mUsageList);
        mUsageList = NULL;
    }
}


QList<ChannelUsageSnapshot>* ChannelHistory::getHistoryList()
{
    return mUsageList;
}

int ChannelHistory::getMaximumValue()
{
    return mMaximumValue;
}

void ChannelHistory::slotPacketArrived()
{
    QByteArray     rawData;
    unsigned char  version          = -1;
    int            numNewSnapshots  = 0;
    
    // Process all the waiting updates
    while (mProfilerNetwork->getNumWaitingPackets(FMOD::FMOD_PROFILE_DATATYPE_CHANNEL, FMOD::FMOD_PROFILE_DATASUBTYPE_CHANNEL_TOTALS))
    {
        ChannelUsageSnapshot usageSnapshot;
        
        rawData  = mProfilerNetwork->getPacket(FMOD::FMOD_PROFILE_DATATYPE_CHANNEL, FMOD::FMOD_PROFILE_DATASUBTYPE_CHANNEL_TOTALS);
        version  = ((FMOD::ProfilePacketHeader*)rawData.constData())->version;

        // Process the header data (massage into current packet header version)
        switch (version)
        {
            case 0:
            {
                FMOD::ProfilePacketChannelTotals *versionedPacketHeader = (FMOD::ProfilePacketChannelTotals*)rawData.constData();

                usageSnapshot.hardware      = versionedPacketHeader->hardware;
                usageSnapshot.hardwareTotal = versionedPacketHeader->hardwareTotal;
                usageSnapshot.software      = versionedPacketHeader->software;
                usageSnapshot.softwareTotal = versionedPacketHeader->softwareTotal;
                usageSnapshot.emulated      = versionedPacketHeader->emulated;
                mMaximumValue               = versionedPacketHeader->maximum;
                
                break;
            }
            default:
            {
                // There may be another good version packet queued, so continue
                emit statusChanged("Connected. (Incompatible version detected, reduced functionality)");
                continue;
            }
        }

        {
            // Endian swap the data
            usageSnapshot.hardware      = qFromLittleEndian(usageSnapshot.hardware);
            usageSnapshot.hardwareTotal = qFromLittleEndian(usageSnapshot.hardwareTotal);
            usageSnapshot.software      = qFromLittleEndian(usageSnapshot.software);
            usageSnapshot.softwareTotal = qFromLittleEndian(usageSnapshot.softwareTotal);
            usageSnapshot.emulated      = qFromLittleEndian(usageSnapshot.emulated);
            mMaximumValue               = qFromLittleEndian(mMaximumValue);
        }

        usageSnapshot.real          = usageSnapshot.hardware + usageSnapshot.software;
        usageSnapshot.realTotal     = usageSnapshot.hardwareTotal + usageSnapshot.softwareTotal;
        usageSnapshot.emulatedTotal = mMaximumValue;
        usageSnapshot.playing       = usageSnapshot.real + usageSnapshot.emulated;
        usageSnapshot.playingTotal  = mMaximumValue;

        // Keep a rolling total of data
        mUsageList->append(usageSnapshot);
        if (mUsageList->count() > CHANNEL_HISTORY_BUFFER_SIZE)
        {
            mUsageList->removeFirst();
        }

        // Keep track of how many snapshots have arrived in this update
        numNewSnapshots++;
    }

    // If we have new data, process it
    if (numNewSnapshots)
    {
        // If we have more new snapshot than space, just cap at how many we saved
        if (numNewSnapshots > mUsageList->count())
        {
            numNewSnapshots = mUsageList->count();
        }
        
        // Notify any slots that new data has arrived
        emit historyUpdated(numNewSnapshots);
    }
}
