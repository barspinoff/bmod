#include "dspnettree.h"

DSPNetTree::DSPNetTree(ProfilerNetwork *profilerNetwork)
{
    mProfilerNetwork    = profilerNetwork;
    mCreatedNodeList    = new QHash<int, DSPNetNode*>();
    mCurrentDataNode    = NULL;
    mDSPNetHead         = NULL;
    mDSPNetCPUUsage     = 0;
    mMaxNumChannels     = 0;

    connect(profilerNetwork, SIGNAL(packetReady()), this, SLOT(slotPacketArrived()));
}


DSPNetTree::~DSPNetTree()
{
    deleteCreatedNodes();
    
    if (mCreatedNodeList)
    {
        delete(mCreatedNodeList);
        mCreatedNodeList = NULL;
    }
}

//////////////////////////////////////////////////////////////////////////////
// Tree Management
//////////////////////////////////////////////////////////////////////////////

void DSPNetTree::processData()
{   
    // Cleanup ready for a new DSP network
    deleteCreatedNodes();

    // Create a new DSP network    
    mCurrentDataNode = (FMOD::ProfileDspRawNode*)mRawData.constData();
    mDSPNetHead = createNodes();
    mRawData.clear();

    if (mDSPNetHead)
    {
        // Notify any slots that a new tree is available
        emit dspNetTreeUpdated();
    }
}


DSPNetNode* DSPNetTree::createNodes()
{
    DSPNetNode *newNode = NULL;

    if (mCreatedNodeList->contains(mCurrentDataNode->id))
    {
        newNode = mCreatedNodeList->value(mCurrentDataNode->id);

        mCurrentDataNode++;
    }
    else
    {
        int numInputs = mCurrentDataNode->numInputs;

        if (!validPacket(mCurrentDataNode))
        {
            // Invalid packet...
            return NULL;
        }

        newNode = new DSPNetNode();
        newNode->setId(mCurrentDataNode->id);
        newNode->setName(mCurrentDataNode->name);
        newNode->setIsActive(mCurrentDataNode->active);
        newNode->setIsBypass(mCurrentDataNode->bypass);
        newNode->setTreeLevel(mCurrentDataNode->treeLevel);
	    newNode->setInclusiveCPUTime(mCurrentDataNode->exclusiveCPUTime);	// Store own usage here, add inputs usage below
	    newNode->setExclusiveCPUTime(mCurrentDataNode->exclusiveCPUTime);
        newNode->setNumChannels(mCurrentDataNode->numChannels);

        for (unsigned int chan = 0; chan < DSPNetNode::MAX_CHANNEL_VOLUMES; chan++)
        {
            float volume = unpackVolume(chan, mCurrentDataNode->peakVolume);
            
            newNode->setChannelVolume(chan, volume);
        }

        mCurrentDataNode++;

        while (numInputs--)
        {
            bool        isInputDupe     = false;
            DSPNetNode *newNodeInput    = NULL;

            if (mCreatedNodeList->contains(mCurrentDataNode->id))
            {
                isInputDupe = true;
            }
            
            newNodeInput = createNodes();
            if (!newNodeInput)
            {
                // Invalid packet...
                return NULL;
            }

            newNode->addInput(newNodeInput);

		    // Add the inclusive CPU time of each input to the node's inclusive CPU time, ignoring usage of dupe nodes
		    if (!isInputDupe)
            {
                newNode->setInclusiveCPUTime(newNode->getInclusiveCPUTime() + newNodeInput->getInclusiveCPUTime());
            }
        }
        
        mCreatedNodeList->insert(newNode->getId(), newNode);
    }

    return newNode;
}

inline bool isNullTerminated(const char *string, unsigned int length)
{   
    for (unsigned int i = 0; i < length; i++)
    {
        if (string[i] == '\0')
        {
            return true;
        }
    }
    
    return false;
}

bool DSPNetTree::validPacket(const FMOD::ProfileDspRawNode *packet)
{
    if ((packet->active != 0 && packet->active != 1) ||             /* Active is boolean */
        (packet->bypass != 0 && packet->bypass != 1) ||             /* Bypass is boolean */
        (!isNullTerminated(packet->name, sizeof(packet->name))) ||  /* Name must be a null terminated string */
        (packet->numChannels > 16) ||                               /* NumChannels cannot exceed 16 */
        (packet->numInputs > 10000) ||                              /* NumInputs must be reasonable, 10000 inputs is insane */
        (packet->treeLevel > 128))                                  /* TreeLevel cannot exceed 128 levels, see FMOD_DSP_MAXTREEDEPTH in fmod_dspi.h */
    {
        emit statusChanged("Connected. (Corrupt packet detected, ignoring packet)");
        return false;
    }

    return true;
}


void DSPNetTree::deleteCreatedNodes()
{
    // Delete all created nodes
    foreach (DSPNetNode *node, *mCreatedNodeList)
    {
        delete(node);
    }

    // All nodes gone, clear the list
    mCreatedNodeList->clear();
}


float DSPNetTree::unpackVolume(unsigned int index, unsigned char volumeData[10])
{
    float           volume      = 0.0f;
    unsigned char   bitOffset   = index * 5;
    unsigned char   excessBits  = bitOffset % 8;
    unsigned char   arrayIndex  = 10 - (bitOffset / 8) - sizeof(short);
    short           peakValue   = qFromBigEndian(*((short *)&volumeData[arrayIndex]));

    peakValue = (peakValue >> excessBits) & 0x1F;
    
    // Channel is really silent (not mearly very quiet)
    if (peakValue == 0)
    {
        volume = 0.0f;
    }
    // Channel volume has clipped our maximum
    else if (peakValue == 31)
    {
        volume = 1.0f;
    }
    /* Convert from dB (1 to 30 represents -2 to -60 dB) */
    else
    {
        // Volume in linear scale 
//      volume = powf(10, -peakValue / 10.0f);
        // Volume in log scale
        volume = 1.0f - (peakValue / 30.0f);
    }
    
    return volume;
}


void DSPNetTree::slotPacketArrived()
{
    QByteArray     rawData;
    unsigned char  version = -1;
    
    // We are only interested in the most recent packet (discarding a few stacked up packets is fine)
    while (mProfilerNetwork->getNumWaitingPackets(FMOD::FMOD_PROFILE_DATATYPE_DSP, FMOD::FMOD_PROFILE_DATASUBTYPE_DSP_NETWORK))
    {
        rawData  = mProfilerNetwork->getPacket(FMOD::FMOD_PROFILE_DATATYPE_DSP, FMOD::FMOD_PROFILE_DATASUBTYPE_DSP_NETWORK);
        version  = ((FMOD::ProfilePacketHeader*)rawData.constData())->version;

        // Process the header data (massage into current packet header version)
        switch (version)
        {
            case 0:
            {
                FMOD::ProfilePacketDspNetworkV0 *versionedPacketHeader = (FMOD::ProfilePacketDspNetworkV0 *)rawData.constData();
                
                mDSPNetCPUUsage = 0;
                mMaxNumChannels = 0;
                
                rawData.remove(0, sizeof(FMOD::ProfilePacketDspNetworkV0));
                emit statusChanged("Connected. (Old version detected, reduced functionality)");
                break;
            }
            case 1:
            {
                FMOD::ProfilePacketDspNetworkV1 *versionedPacketHeader = (FMOD::ProfilePacketDspNetworkV1 *)rawData.constData();
                
                mDSPNetCPUUsage = versionedPacketHeader->dspCPUUsage;
                mMaxNumChannels = 0;
                
                rawData.remove(0, sizeof(FMOD::ProfilePacketDspNetworkV1));
                emit statusChanged("Connected. (Old version detected, reduced functionality)");
                break;
            }
            case 2:
            {
                FMOD::ProfilePacketDspNetwork *versionedPacketHeader = (FMOD::ProfilePacketDspNetwork*)rawData.constData();
                
                mDSPNetCPUUsage = versionedPacketHeader->dspCPUUsage;
                mMaxNumChannels = versionedPacketHeader->maxNumChannels;
                
                rawData.remove(0, sizeof(FMOD::ProfilePacketDspNetwork));
                break;
            }
            default:
            {
                // There may be another good version packet queued, so continue
                emit statusChanged("Connected. (Incompatible version detected, reduced functionality)");
                continue;
            }
        }       
        
        // Endian swap the data
        {
            unsigned int *tempSwap = NULL;
        
            tempSwap        = (unsigned int*)&mDSPNetCPUUsage;
            *tempSwap       = qFromLittleEndian(*tempSwap);
            mDSPNetCPUUsage = *(float*)tempSwap;

            mMaxNumChannels = qFromLittleEndian(mMaxNumChannels);   
        }
    }
           
    while (rawData.length())
    {
        FMOD::ProfileDspRawNode newNodeData;

        memset(&newNodeData, 0, sizeof(FMOD::ProfileDspRawNode));

        // Process the bulk node data (massage into current node version)
        switch (version)
        {        
            case 0:
            {
                FMOD::ProfileDspRawNodeV0 *rawNode = (FMOD::ProfileDspRawNodeV0 *)rawData.constData();
                
                newNodeData.id                  = rawNode->id;
                newNodeData.numInputs           = rawNode->numInputs;
                newNodeData.active              = rawNode->active;
                newNodeData.bypass              = 0;
                newNodeData.treeLevel           = (unsigned short)rawNode->treeLevel;
                newNodeData.exclusiveCPUTime    = 0;
                newNodeData.numChannels         = 0;

                memcpy(newNodeData.name, rawNode->name, sizeof(newNodeData.name));
                memset(newNodeData.peakVolume, 0, sizeof(newNodeData.peakVolume));

                rawData.remove(0, sizeof(FMOD::ProfileDspRawNodeV0));
                break;
            }        
            case 1:
            {
                FMOD::ProfileDspRawNodeV1 *rawNode = (FMOD::ProfileDspRawNodeV1 *)rawData.constData();
                
                newNodeData.id                  = rawNode->id;
                newNodeData.numInputs           = rawNode->numInputs;
                newNodeData.active              = rawNode->active;
                newNodeData.bypass              = 0;
                newNodeData.treeLevel           = (unsigned short)rawNode->treeLevel;
                newNodeData.exclusiveCPUTime    = (unsigned short)rawNode->exclusiveCPUTime;
                newNodeData.numChannels         = 0;

                memcpy(newNodeData.name, rawNode->name, sizeof(newNodeData.name));
                memset(newNodeData.peakVolume, 0, sizeof(newNodeData.peakVolume));

                rawData.remove(0, sizeof(FMOD::ProfileDspRawNodeV1));
                break;
            }
            case 2:
            {
                FMOD::ProfileDspRawNode *rawNode = (FMOD::ProfileDspRawNode *)rawData.constData();

                memcpy(&newNodeData, rawNode, sizeof(FMOD::ProfileDspRawNode));

                rawData.remove(0, sizeof(FMOD::ProfileDspRawNode));
                break;
            }
            default:
            {
                // We cannot process an unknown packet version, bail
                return;
            }
        }

        // Endian swap as needed
        newNodeData.id                  = qFromLittleEndian(newNodeData.id);
        newNodeData.numInputs           = qFromLittleEndian(newNodeData.numInputs);
        newNodeData.treeLevel           = qFromLittleEndian(newNodeData.treeLevel);
        newNodeData.exclusiveCPUTime    = qFromLittleEndian(newNodeData.exclusiveCPUTime);
        
        mRawData.append(QByteArray::fromRawData((char *)&newNodeData, sizeof(FMOD::ProfileDspRawNode)));
    }

    // Process if we have a new update ready
    if (mRawData.length())
    {
        processData();
    }
}
