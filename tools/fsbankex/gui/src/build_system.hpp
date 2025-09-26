#ifndef BUILD_SYSTEM_H
#define BUILD_SYSTEM_H

#include "progress_monitor.hpp"
#include "build_context.hpp"
#include "utility_classes.hpp"
#include "logger.hpp"

#include "fsbank_errors.h"

#include <QReadWriteLock>
#include <QList>


class BuildContext;
class SoundBank;

namespace FSBANK
{
    class BuildQueue
    {
    public:
        void enqueue(BuildContext *context, bool alreadyLocked = false)
        {
            QWriteLocker wl(alreadyLocked ? NULL : &mLock);
            mData.push_back(context);
        }

        BuildContext* first(bool alreadyLocked = false)
        {
            QReadLocker rl(alreadyLocked ? NULL : &mLock);
            if (mData.isEmpty())
            {
                return NULL;
            }
            return mData.first();
        }
        
        void erase(BuildContext *context, bool alreadyLocked = false)
        {
            QWriteLocker wl(alreadyLocked ? NULL : &mLock);
#if 1
            int index = mData.indexOf(context);
            mData.removeAt(index);
#else
            //only allow deletion from front of queue
            BuildContext *first;
            first = mData.first();
            Q_ASSERT(first == context);
            mData.removeFirst();
#endif
        }

        int length(bool alreadyLocked = false)
        {
            QReadLocker rl(alreadyLocked ? NULL : &mLock);
            return mData.count();
        }

        QReadWriteLock* lock() { return &mLock; }

    private:
        QReadWriteLock mLock;
        QList<BuildContext*> mData;
    };

    class BuildSystem : public QObject, public Singleton<BuildSystem>
    {
        Q_OBJECT

    public:
        BuildSystem();
        ~BuildSystem() { releaseLib(); }

        void setThreadCount(unsigned int threadCount);
        unsigned int threadCount() { return mThreadCount; }

        void setGenerateCodeHeader(bool generateCodeHeader);
        bool generateCodeHeader() { return mInitFlags.get(FSBANK_INIT_CREATEINCLUDEHEADER); }

        void setFSBVersion(FSBANK_FSBVERSION version);

        void enqueueBuild(const SoundBank *bank);
        bool update(); /* poll this function when a build is in progress! */        
        void cancelBuild();

        bool isBuilding() { return mIsBuilding; }

        float buildProgress() { return mProgressMonitor.progress(); }

        // init flag modifiers
        void setIgnoreErrors(bool value)
        {
            if (mInitFlags.get(FSBANK_INIT_IGNOREERRORS) != value)
            {
                mRequiresReinit = true; 
                mInitFlags.set(FSBANK_INIT_IGNOREERRORS, value);
            }
        }

        void setCreateIncludeHeader(bool value)
        {
            if (mInitFlags.get(FSBANK_INIT_CREATEINCLUDEHEADER) != value)
            { 
                mRequiresReinit = true; 
                mInitFlags.set(FSBANK_INIT_CREATEINCLUDEHEADER, value); 
            }
        }

        void setDontLoadCacheFiles(bool value)
        { 
            if (mInitFlags.get(FSBANK_INIT_DONTLOADCACHEFILES) != value)
            { 
                mRequiresReinit = true; 
                mInitFlags.set(FSBANK_INIT_DONTLOADCACHEFILES, value); 
            }
        }

    signals:
        void buildStateChanged();

    private:
        void initLib();
        void releaseLib();
        void processNext(bool alreadyLocked = false);

        ProgressMonitor mProgressMonitor;
        BuildQueue mBuildQueue;

        typedef Flags<FSBANK_INITFLAGS> InitFlags;
        InitFlags mInitFlags;
        QString mCacheDir;
        bool mInitialized;
        bool mRequiresReinit;
        bool mIsBuilding;

        unsigned int mThreadCount;
        FSBANK_FSBVERSION mFSBVersion;
    };



} //FSBANK

#endif //BUILD_SYSTEM_H