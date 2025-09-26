#ifndef SOUND_BANK_HPP
#define SOUND_BANK_HPP

#include "abstract_item.hpp"
#include "utility_classes.hpp"
#include "logger.hpp" //PAS1

#include "fsbank.h"

#include <QFile>
#include <QList>
#include <String>

class QXmlStreamWriter;

namespace FSBANK
{
    class XmlStreamIterator;



class SourceFile : public AbstractItem
{
    friend class AbstractItemContainer<SourceFile>;
public:
    ~SourceFile() 
    { 
#ifdef _GUI
        PRINT_DEBUG("source file %d destructed", row() ); //PAS1
#endif
    } 
    static const float BYTES_TO_KILOBYTES;

    bool serialize(QXmlStreamWriter *writer) const;
    bool deserialize(XmlStreamIterator &itr);

    void setFile(const QFile& file, int samplerate, int channelCount, int lengthMs, FMOD_SOUND_FORMAT format);

    QString wholePath() const { return mLocation + '/' + mName + '.' + mExtension; }

    /*
        QTreeView interface
    */
    int childCount() const { return 0; }
    AbstractItem *child(int row) const { return NULL; }
    
    /* column data */
    virtual const QString&    fileName()         const { return mName; }
    virtual const QString&    fileType()         const { return mExtension; }
    virtual float             fileSizeCurrent()  const { return mSize; }
    virtual const QString&    fileLocation()     const { return mLocation; }
    virtual int               sampleRate()       const { return mSampleRate; }
    virtual int               length_ms()        const { return mLengthMs; }
    virtual int               channelCount()     const { return mChannelCount; }

    virtual FMOD_SOUND_FORMAT format()           const { return mFormat; }

    //invalid functions!
    int rowOf(const AbstractItem *child) const { Q_ASSERT(false); return 0; }
    void appendChild(AbstractItem *child) { Q_ASSERT(false); }
private:
    SourceFile(AbstractItem *parent) : 
       AbstractItem(parent, RTTI_SOURCEFILE), 
       mSize(0), 
       mSampleRate(0), 
       mLengthMs(0),
       mChannelCount(0),
       mFormat(FMOD_SOUND_FORMAT_NONE)
    { }

    QString mLocation;
    QString mName;
    QString mExtension;
    float   mSize;
    int     mSampleRate;
    int     mLengthMs;
    int     mChannelCount;
    FMOD_SOUND_FORMAT mFormat;
};


class Subsound : public AbstractItemContainer<SourceFile>
{
    friend class SoundBank;
public:
    Subsound(AbstractItem *parent) : AbstractItemContainer(parent, RTTI_SUBSOUND), 
        mSpeakerMap(FSBANK_SPEAKERMAP_DEFAULT), mDesiredSampleRate(0.0f), mOverrideQuality(0.0f)
    { }

    ~Subsound() 
    {
#ifdef _GUI 
        PRINT_DEBUG("subsound %d destructed", row() ); 
#endif
    } 
    
    bool serialize(QXmlStreamWriter *writer) const;
    bool deserialize(XmlStreamIterator &itr);

    /* Add a source file to this subsound */
    bool addFile(const QString& path);

    /* If the subsound contains multiple source files it is considered interleaved*/
    bool isInterleaved() const { return (size() > 1); }

    /* Override the quality for this subsound */
    void setOverrideQuality(float quality) { mOverrideQuality = quality; }
    float overrideQuality() const { return mOverrideQuality; }

    void setDesiredSampleRate(float sampleRate) { mDesiredSampleRate = sampleRate; }
    float desiredSampleRate() const { return mDesiredSampleRate; }

    /* Override a flag for this specific subsound */
    inline void overrideBuildFlag(FSBANK_BUILDFLAGS flag, bool value)
    {
        if (!mBuildFlagOverridesMask.get(flag))
        {
            makeDirty();
            mBuildFlagOverridesMask.set(flag, true);
        }
        if (mBuildFlagOverrides.get(flag) != value)
        {
            makeDirty();
            mBuildFlagOverrides.set(flag, value);
        }
    }

    inline bool getBuildFlagOverride(FSBANK_BUILDFLAGS flag)
    {
        Q_ASSERT(mBuildFlagOverridesMask.get(flag));
        return mBuildFlagOverrides.get(flag);
    }

    inline void setSpeakerMap(FSBANK_SPEAKERMAP map)
    {
        if (mSpeakerMap != map)
        {
            makeDirty();
            mSpeakerMap = map;
        }
    }

    //todo: improve this build flags interface.
    void setDontLoop(bool value)           { overrideBuildFlag(FSBANK_BUILD_DONTLOOP, value); }
    void setXMAFilterHiFreq(bool value)    { overrideBuildFlag(FSBANK_BUILD_FILTERHIGHFREQ, value); }
    void setXMADisableSeeking(bool value)  { overrideBuildFlag(FSBANK_BUILD_DISABLESEEKING, value); }
    void setOptimizeSampleRate(bool value) { overrideBuildFlag(FSBANK_BUILD_OPTIMIZESAMPLERATE, value); }
    void setDontInterleave(bool value)     { overrideBuildFlag(FSBANK_BUILD_DONTINTERLEAVE, value); }
    void setDisableSyncPoints(bool value)  { overrideBuildFlag(FSBANK_BUILD_DISABLESYNCPOINTS, value); }    
    
    bool dontLoop()           { return getBuildFlagOverride(FSBANK_BUILD_DONTLOOP); }
    bool XMAfilterHiFreq()    { return getBuildFlagOverride(FSBANK_BUILD_FILTERHIGHFREQ); }
    bool XMAdisableSeeking()  { return getBuildFlagOverride(FSBANK_BUILD_DISABLESEEKING); }
    bool optimizeSampleRate() { return getBuildFlagOverride(FSBANK_BUILD_OPTIMIZESAMPLERATE); }
    bool dontInterleave()     { return getBuildFlagOverride(FSBANK_BUILD_DONTINTERLEAVE); }
    bool disableSyncPoints()  { return getBuildFlagOverride(FSBANK_BUILD_DISABLESYNCPOINTS); }

    BuildFlags buildFlagOverrides() const     { return mBuildFlagOverrides; }
    BuildFlags buildFlagOverridesMask() const { return mBuildFlagOverridesMask; }

    SpeakerMap speakerMap() const { return mSpeakerMap; }

    /*
        Abstract Item Interface
    */    
    int childCount() const; // overridden to show source file data inline for banks with 1 source file!

    //column data
    virtual const QString& fileName()         const;
    virtual const QString& fileType()         const;
    virtual float          fileSizeCurrent()  const;
    virtual const QString& fileLocation()     const;
    virtual int            sampleRate()       const;
    virtual int            length_ms()        const;
    virtual int            channelCount()     const;
    virtual FMOD_SOUND_FORMAT format()        const;

private:
    void addFileInternal(const QString& path, int samplerate, int channelCount, int lengthMs, FMOD_SOUND_FORMAT format);

    BuildFlags mBuildFlagOverrides;
    BuildFlags mBuildFlagOverridesMask;
    SpeakerMap  mSpeakerMap;

    //todo: create interface for these values
    unsigned int            mOverrideQuality;
    float                   mDesiredSampleRate;
};


class SoundProfile : public Serializable
{
    friend class SoundBank;
    friend class Workspace;

public:
    static const int MIN_QUALITY = 0;
    static const int MAX_QUALITY = 100;
    static const int DEFAULT_QUALITY = 75;

    SoundProfile() : mFormat(FSBANK_FORMAT_PCM), mQuality(DEFAULT_QUALITY) 
    { }

    void clone(const SoundProfile& other)
    {
        //make sure all relevent members are being copied
        COMPILE_TIME_ASSERT( sizeof(SoundProfile) == (sizeof(mFormat) + sizeof(mQuality) + sizeof(mBuildFlags) + sizeof(Serializable)) );

        setMember(mFormat, other.mFormat);
        setMember(mQuality, other.mQuality);
        setMember(mBuildFlags, other.mBuildFlags);
    }

    bool serialize(QXmlStreamWriter *writer) const;
    bool deserialize(XmlStreamIterator &itr);

    void setFormat(const FSBANK_FORMAT format) { setMember(mFormat, format); }

    FSBANK_FORMAT format() const { return mFormat; }

    void setQuality(const int quality)         
    { 
        Q_ASSERT(MIN_QUALITY <= quality && quality <= MAX_QUALITY);
        setMember(mQuality, quality);
    }
    int quality() const { return mQuality; }

#if 1
    void setBuildFlag(FSBANK_BUILDFLAGS flag, bool value)
    {
        if (mBuildFlags.get(flag) != value)
        {
            makeDirty();
            mBuildFlags.set(flag, value);
        }
    }
#else
    BuildFlags& buildFlags() { return mBuildFlags; }
#endif

    const BuildFlags& buildFlags() const { return mBuildFlags; }

    bool validate() const;

private:
    FSBANK_FORMAT mFormat;
    int           mQuality;
    BuildFlags    mBuildFlags;
};


class SoundBank : public AbstractItemContainer<Subsound>
{
    friend class Workspace;
public:
    SoundBank(AbstractItem *parent) : AbstractItemContainer(parent, RTTI_SOUNDBANK)
    { }

    ~SoundBank() 
    {
#ifdef _GUI 
        PRINT_DEBUG("bank %d destructed", row() ); //PAS1
#endif
    } 

    virtual bool isModified() { return (isDirty() || mProfile.isDirty()); }

    bool serialize(QXmlStreamWriter *writer) const;
    bool deserialize(XmlStreamIterator &itr);

    bool validate() const;
    

    void unload();
    bool save(const QString& path);
     
    void setOutputFilePath(const QString& filePath);
    QString outputFilePath() const;
    
    void setEncryptionKey(const QString& key) { setMember(mEncryptionKey, key); }
    QString encryptionKey() const { return mEncryptionKey; }
    
    Subsound* addSubsound(QString path);
    Subsound* newEmptySubsound() { return newItem(); }

#if 0//feature not implemented
    bool containsSourceFileName(const QString& fileName); 
#endif

    //column data
    virtual const QString& fileName()          const { return mOutputName; }
    virtual const QString& fileLocation()      const { return mOutputLocation; }
    virtual const QString& fileType()          const { return mOutputExtension; }
    virtual int            subsoundQuality()   const { return mProfile.quality(); }
    
    SoundProfile& profile() { return mProfile; }
    const SoundProfile& profile() const { return mProfile; }

private:
    QString mOutputLocation;
    QString mOutputName;
    QString mOutputExtension;

    QString mEncryptionKey;
    
    SoundProfile mProfile;
};


} //FSBANK

#endif //SOUND_BANK_HPP
