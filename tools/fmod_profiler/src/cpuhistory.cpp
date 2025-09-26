#include "cpuhistory.h"

//////////////////////////////////////////////////////////////////////////////
// CPUHistory
//////////////////////////////////////////////////////////////////////////////

CPUHistory::CPUHistory(ProfilerNetwork *profilerNetwork)
{
    mProfilerNetwork  = profilerNetwork;
    mUsageList        = new QList<CPUUsageSnapshot>;

    connect(profilerNetwork, SIGNAL(packetReady()), this, SLOT(slotPacketArrived()));
}

CPUHistory::~CPUHistory()
{
    if (mUsageList)
    {
        delete(mUsageList);
        mUsageList = NULL;
    }
}


QList<CPUUsageSnapshot>* CPUHistory::getHistoryList()
{
    return mUsageList;
}

void CPUHistory::slotPacketArrived()
{
    QByteArray     rawData;
    unsigned char  version          = -1;
    int            numNewSnapshots  = 0;
    
    // Process all the waiting updates
    while (mProfilerNetwork->getNumWaitingPackets(FMOD::FMOD_PROFILE_DATATYPE_CPU, FMOD::FMOD_PROFILE_DATASUBTYPE_CPU_TOTALS))
    {
        CPUUsageSnapshot usageSnapshot;
        
        rawData  = mProfilerNetwork->getPacket(FMOD::FMOD_PROFILE_DATATYPE_CPU, FMOD::FMOD_PROFILE_DATASUBTYPE_CPU_TOTALS);
        version  = ((FMOD::ProfilePacketHeader*)rawData.constData())->version;

        // Process the header data (massage into current packet header version)
        switch (version)
        {
            case 0:
            {
                FMOD::ProfilePacketCpuTotalsV0 *versionedPacketHeader = (FMOD::ProfilePacketCpuTotalsV0*)rawData.constData();

                usageSnapshot.dsp      = versionedPacketHeader->dspUsage;
                usageSnapshot.stream   = versionedPacketHeader->streamUsage;
                usageSnapshot.update   = versionedPacketHeader->updateUsage;

                usageSnapshot.geometry = 0.0f;
                
                emit statusChanged("Connected. (Old version detected, reduced functionality)");
                break;
            }            
            case 1:
            {
                FMOD::ProfilePacketCpuTotals *versionedPacketHeader = (FMOD::ProfilePacketCpuTotals*)rawData.constData();

                usageSnapshot.dsp      = versionedPacketHeader->dspUsage;
                usageSnapshot.stream   = versionedPacketHeader->streamUsage;
                usageSnapshot.geometry = versionedPacketHeader->geometryUsage;
                usageSnapshot.update   = versionedPacketHeader->updateUsage;
                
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
            unsigned int *tempSwap  = NULL;

            tempSwap                = (unsigned int*)&usageSnapshot.dsp;
            *tempSwap               = qFromLittleEndian(*tempSwap);
            usageSnapshot.dsp       = *(float*)tempSwap;
        
            tempSwap                = (unsigned int*)&usageSnapshot.stream;
            *tempSwap               = qFromLittleEndian(*tempSwap);
            usageSnapshot.stream    = *(float*)tempSwap;
        
            tempSwap                = (unsigned int*)&usageSnapshot.geometry;
            *tempSwap               = qFromLittleEndian(*tempSwap);
            usageSnapshot.geometry  = *(float*)tempSwap;

            tempSwap                = (unsigned int*)&usageSnapshot.update;
            *tempSwap               = qFromLittleEndian(*tempSwap);
            usageSnapshot.update    = *(float*)tempSwap;
        }

        usageSnapshot.total = usageSnapshot.dsp + usageSnapshot.stream + usageSnapshot.geometry + usageSnapshot.update;

        // Keep a rolling total of data
        mUsageList->append(usageSnapshot);
        if (mUsageList->count() > CPU_HISTORY_BUFFER_SIZE)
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
