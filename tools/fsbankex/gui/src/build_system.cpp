#include "build_system.hpp"

#include "sound_bank.hpp"
#include "utility_functions.hpp"

#include "fsbank_encoder.h"
#include <QSettings>


namespace FSBANK
{


BuildSystem::BuildSystem() : 
        mFSBVersion(FSBANK_FSBVERSION_FSB5),
        mInitFlags(FSBANK_INIT_GENERATEPROGRESSITEMS | FSBANK_INIT_UNICODE), 
        mInitialized(false), 
        mRequiresReinit(false), 
        mIsBuilding(false)
{
    mCacheDir = System::instance().getCacheDir();
    mThreadCount = System::instance().getThreadCount();

    if (System::instance().getGenerateCodeHeader())
    {
        mInitFlags.add(FSBANK_INIT_CREATEINCLUDEHEADER);
    }
}


void BuildSystem::setThreadCount(unsigned int threadCount) 
{
    if (mThreadCount != threadCount)
    {
        System::instance().setThreadCount(threadCount);
        mThreadCount = threadCount;
        mRequiresReinit = true;
    }
}


void BuildSystem::setGenerateCodeHeader(bool generateCodeHeader)
{
    if (mInitFlags.get(FSBANK_INIT_CREATEINCLUDEHEADER) != generateCodeHeader)
    {
        System::instance().setGenerateCodeHeader(generateCodeHeader);
        mInitFlags.set(FSBANK_INIT_CREATEINCLUDEHEADER, generateCodeHeader);
        mRequiresReinit = true;
    }
}


void BuildSystem::setFSBVersion(FSBANK_FSBVERSION version) 
{ 
    if (mFSBVersion != version)
    {
        mFSBVersion = version;
        mRequiresReinit = true;
    }
}


void BuildSystem::enqueueBuild(const SoundBank *bank)
{    
    if ( bank == NULL     ||
        !bank->validate()  )
    {
        return;
    }

    //disallow multiple builds
    if ( isBuilding() ) 
    {   
        PRINT_ERR("Build already in progress");
        return;
    }

    mIsBuilding = true;
    BuildContext *context = new BuildContext(bank);
    mBuildQueue.enqueue(context);
    emit buildStateChanged();
    processNext();
}


void BuildSystem::cancelBuild() 
{    
    QWriteLocker(mBuildQueue.lock());
    BuildContext *context = mBuildQueue.first(true);
    if (context)
    {
        context->cancel();
        mIsBuilding = false;
        emit buildStateChanged();
        PRINT_MSG("Build cancelled");
    }
    else
    {
        PRINT_INFO("No build to cancel");
    }
}        


bool BuildSystem::update() 
{
    //lock the queue for this entire function!
    QWriteLocker wl(mBuildQueue.lock());

    int numTasks = mBuildQueue.length(true);
    if (numTasks != 0)
    {
        //if the build completed delete the context and start next build
        BuildContext *context = mBuildQueue.first(true);
        if (context->completed())
        {
            // Make sure we have processed all the ProgressItems
            mProgressMonitor.update(context);

            FSBANK_RESULT result = context->getResult();
            if (result == FSBANK_OK)
            {
                PRINT_MSG("\nSoundbank built successfully: %ls",
                            context->outputFileName() );
            }
            else
            {
                PRINT_ERR("\nBuild failed: %s\n\t%ls",
                            context->outputFileName(),
                            FSBank_ErrorString(result) );
            }

            mBuildQueue.erase(context, true);
            delete context;
            mIsBuilding = false;
            emit buildStateChanged();
            processNext(true);
            --numTasks;
        }
        else
        {
            mProgressMonitor.update(context);
        }
    }

    //return true unless all builds are completed
    return (numTasks != 0); 
}


void BuildSystem::initLib()
{
    releaseLib();
    mCacheDir = System::instance().getCacheDir();
    FSBANK_RESULT result = FSBank_Init(mFSBVersion, mInitFlags, mThreadCount, (const char *)mCacheDir.utf16());
    Q_ASSERT(result == FSBANK_OK);
    if (result != FSBANK_OK)
    {
        PRINT_ERR( "Couldn't initialize FSBank Lib: %s", FSBank_ErrorString(result) );
        return;
    }

    mInitialized = true;
    mRequiresReinit = false;
}


void BuildSystem::releaseLib()
{
    if (mInitialized)
    {
        //todo: check this result!! (cant throw from destructor)
        FSBANK_RESULT result = FSBank_Release();
        if (result != FSBANK_OK)
        {
            PRINT_ERR( "An error occured while releasing the lib: %s", FSBank_ErrorString(result) );
        }
    }
}


void BuildSystem::processNext(bool alreadyLocked)
{
    if (mBuildQueue.length(alreadyLocked) != 0)
    {
        if ( !mInitialized || mRequiresReinit || mCacheDir.compare(System::instance().getCacheDir()) )
        {
            initLib();
        }
        if ( !mInitialized )
        {
            return;
        }
        PRINT_MSG("Build started\n");
        mProgressMonitor.prepare(mBuildQueue.first(alreadyLocked)->numSubsounds());
        mBuildQueue.first(alreadyLocked)->buildFSB();
    }
}


}  //FSBANK