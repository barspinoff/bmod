#include "dspnetnode.h"

DSPNetNode::DSPNetNode()
{
    mId				    = 0;
    mIsActive           = false;
    mIsBypass           = false;
    mTreeLevel		    = 0;
	mInclusiveCPUTime   = 0;
	mExclusiveCPUTime   = 0;
    
    mInputList  = new QList<DSPNetNode*>();
    mOutputList = new QList<DSPNetNode*>();
}

DSPNetNode::~DSPNetNode()
{
    if (mInputList)
    {
        delete(mInputList);
        mInputList = NULL;
    }

    if (mOutputList)
    {
        delete(mOutputList);
        mOutputList = NULL;
    }
}

void DSPNetNode::setChannelVolume(unsigned int index, float volume)
{
    if (index < MAX_CHANNEL_VOLUMES)
    {
        mChannelVolumes[index] = volume;
    }
}

DSPNetNode* DSPNetNode::getInput(unsigned int index) const
{
    DSPNetNode *node = NULL;

    if (index < (unsigned int)mInputList->count())
    {
        node = mInputList->at(index);
    }

    return node;
}

DSPNetNode* DSPNetNode::getOutput(unsigned int index) const
{
    DSPNetNode *node = NULL;

    if (index < (unsigned int)mOutputList->count())
    {
        node = mOutputList->at(index);
    }

    return node;
}

float DSPNetNode::getChannelVolume(unsigned int index) const
{
    float volume = 0.0f;

    if (index < MAX_CHANNEL_VOLUMES)
    {
        volume = mChannelVolumes[index];
    }

    return volume;
}
