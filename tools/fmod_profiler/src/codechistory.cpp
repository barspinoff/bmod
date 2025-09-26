#include "codechistory.h"

//////////////////////////////////////////////////////////////////////////////
// CodecHistory
//////////////////////////////////////////////////////////////////////////////

CodecHistory::CodecHistory(ProfilerNetwork *profilerNetwork)
{
    mProfilerNetwork  = profilerNetwork;
    mUsageList        = new QList<CodecUsageSnapshot>;
    mMaximumValue     = 0;

    connect(profilerNetwork, SIGNAL(packetReady()), this, SLOT(slotPacketArrived()));
}

CodecHistory::~CodecHistory()
{
    if (mUsageList)
    {
        delete(mUsageList);
        mUsageList = NULL;
    }
}


QList<CodecUsageSnapshot>* CodecHistory::getHistoryList()
{
    return mUsageList;
}

int CodecHistory::getMaximumValue()
{
    return mMaximumValue;
}

void CodecHistory::slotPacketArrived()
{
    QByteArray     rawData;
    unsigned char  version          = -1;
    int            numNewSnapshots  = 0;
    
    // Process all the waiting updates
    while (mProfilerNetwork->getNumWaitingPackets(FMOD::FMOD_PROFILE_DATATYPE_CODEC, FMOD::FMOD_PROFILE_DATASUBTYPE_CODEC_TOTALS))
    {
        CodecUsageSnapshot usageSnapshot;
        
        rawData  = mProfilerNetwork->getPacket(FMOD::FMOD_PROFILE_DATATYPE_CODEC, FMOD::FMOD_PROFILE_DATASUBTYPE_CODEC_TOTALS);
        version  = ((FMOD::ProfilePacketHeader*)rawData.constData())->version;

        // Process the header data (massage into current packet header version)
        switch (version)
        {
            case 0:
            {
                FMOD::ProfilePacketCodecTotals *versionedPacketHeader = (FMOD::ProfilePacketCodecTotals*)rawData.constData();

                usageSnapshot.mpeg          = versionedPacketHeader->mpeg;
                usageSnapshot.mpegTotal     = versionedPacketHeader->mpegTotal;
                usageSnapshot.adpcm         = versionedPacketHeader->adpcm;
                usageSnapshot.adpcmTotal    = versionedPacketHeader->adpcmTotal;
                usageSnapshot.xma           = versionedPacketHeader->xma;
                usageSnapshot.xmaTotal      = versionedPacketHeader->xmaTotal;
                usageSnapshot.raw           = versionedPacketHeader->raw;
                usageSnapshot.rawTotal      = versionedPacketHeader->rawTotal;
                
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
            usageSnapshot.mpeg          = qFromLittleEndian(usageSnapshot.mpeg);
            usageSnapshot.mpegTotal     = qFromLittleEndian(usageSnapshot.mpegTotal);
            usageSnapshot.adpcm         = qFromLittleEndian(usageSnapshot.adpcm);
            usageSnapshot.adpcmTotal    = qFromLittleEndian(usageSnapshot.adpcmTotal);
            usageSnapshot.xma           = qFromLittleEndian(usageSnapshot.xma);
            usageSnapshot.xmaTotal      = qFromLittleEndian(usageSnapshot.xmaTotal);
            usageSnapshot.raw           = qFromLittleEndian(usageSnapshot.raw);
            usageSnapshot.rawTotal      = qFromLittleEndian(usageSnapshot.rawTotal);
        }

        mMaximumValue = 0;
        mMaximumValue = (usageSnapshot.mpegTotal  > mMaximumValue) ? usageSnapshot.mpegTotal  : mMaximumValue;
        mMaximumValue = (usageSnapshot.adpcmTotal > mMaximumValue) ? usageSnapshot.adpcmTotal : mMaximumValue;
        mMaximumValue = (usageSnapshot.xmaTotal   > mMaximumValue) ? usageSnapshot.xmaTotal   : mMaximumValue;
        mMaximumValue = (usageSnapshot.rawTotal   > mMaximumValue) ? usageSnapshot.rawTotal   : mMaximumValue;

        // Keep a rolling total of data
        mUsageList->append(usageSnapshot);
        if (mUsageList->count() > CODEC_HISTORY_BUFFER_SIZE)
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