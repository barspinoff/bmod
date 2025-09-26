#ifndef DSPNETNODE_H
#define DSPNETNODE_H

#include <QString>
#include <QList>

class DSPNetNode
{
  public:

    static const unsigned int   MAX_CHANNEL_VOLUMES = 16;
      
    DSPNetNode();
    ~DSPNetNode();
      
    void                        setId(unsigned long long id);
    void                        setName(QString name);
    void                        setIsActive(bool active);
    void                        setIsBypass(bool bypass);
    void                        setTreeLevel(unsigned int treeLevel);
	void                        setInclusiveCPUTime(unsigned int inclusiveCPUTime);
	void                        setExclusiveCPUTime(unsigned int exclusiveCPUTime);
    void                        setNumChannels(unsigned int numChannels);
    void                        setChannelVolume(unsigned int index, float volume);
    void                        addInput(DSPNetNode *node);
    void                        addOutput(DSPNetNode *node);

    unsigned long long          getId() const;
    QString                     getName() const;
    bool                        getIsActive() const;
    bool                        getIsBypass() const;
    unsigned int                getTreeLevel() const;
	unsigned int                getInclusiveCPUTime() const;
	unsigned int                getExclusiveCPUTime() const;
    unsigned int                getNumChannels() const;
    float                       getChannelVolume(unsigned int index) const;    
    unsigned int                getNumInputs() const;
    unsigned int                getNumOutputs() const;
    DSPNetNode *                getInput(unsigned int index) const;
    DSPNetNode *                getOutput(unsigned int index) const;

  private:

    unsigned long long          mId;
    QString                     mName;
    bool                        mIsActive;
    bool                        mIsBypass;
    unsigned int                mTreeLevel;
	unsigned int  		        mInclusiveCPUTime;
	unsigned int                mExclusiveCPUTime;
    unsigned int                mNumChannels;
    float                       mChannelVolumes[MAX_CHANNEL_VOLUMES];
    
    QList<DSPNetNode *>        *mInputList;
    QList<DSPNetNode *>        *mOutputList;
};

inline void DSPNetNode::setId(unsigned long long id)
{
    mId = id;
}

inline void DSPNetNode::setName(QString name)
{
    mName = name;
}

inline void DSPNetNode::setIsActive(bool active)
{
    mIsActive = active;
}

inline void DSPNetNode::setIsBypass(bool bypass)
{
    mIsBypass = bypass;
}

inline void DSPNetNode::setTreeLevel(unsigned int treeLevel)
{
    mTreeLevel = treeLevel;
}

inline void DSPNetNode::setInclusiveCPUTime(unsigned int inclusiveCPUTime)
{
    mInclusiveCPUTime = inclusiveCPUTime;
}

inline void DSPNetNode::setExclusiveCPUTime(unsigned int exclusiveCPUTime)
{
    mExclusiveCPUTime = exclusiveCPUTime;
}

inline void DSPNetNode::setNumChannels(unsigned int numChannels)
{
    mNumChannels = numChannels;
}

inline void DSPNetNode::addInput(DSPNetNode *node)
{
    mInputList->append(node);
}

inline void DSPNetNode::addOutput(DSPNetNode *node)
{
    mOutputList->append(node);
}

inline unsigned long long DSPNetNode::getId() const
{
    return mId;
}

inline QString DSPNetNode::getName() const
{
    return mName;
}

inline bool DSPNetNode::getIsActive() const
{
    return mIsActive;
}

inline bool DSPNetNode::getIsBypass() const
{
    return mIsBypass;
}

inline unsigned int DSPNetNode::getTreeLevel() const
{
    return mTreeLevel;
}

inline unsigned int DSPNetNode::getInclusiveCPUTime() const
{
    return mInclusiveCPUTime;
}

inline unsigned int DSPNetNode::getExclusiveCPUTime() const
{
    return mExclusiveCPUTime;
}

inline unsigned int DSPNetNode::getNumChannels() const
{
    return mNumChannels;
}

inline unsigned int DSPNetNode::getNumInputs() const
{
    return mInputList->count();
}

inline unsigned int DSPNetNode::getNumOutputs() const
{
    return mOutputList->count();
}

#endif // DSPNETNODE_H
