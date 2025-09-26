#include "progress_monitor.hpp"

#include <QDir>

#define DEBUG_PROGRESS 0

#if DEBUG_PROGRESS
#  define PROGRESS_MONITOR_ASSERT Q_ASSERT
#else
#  define PROGRESS_MONITOR_ASSERT
#endif

namespace FSBANK
{

    
float ProgressMonitor::progress()
{
    if (mWriting)
    {
        return -1.f;
    }
    else
    {
        float subsoundFactor = 1.f / mSubsoundCount;
        float prog = mCompleted.count() * subsoundFactor;

        float partialSum = 0.f;

        foreach(const FSBANK_PROGRESSITEM* item, mProcessing)
        { 
            float partial = (item->state / (float)FSBANK_STATE_FINISHED);
            PROGRESS_MONITOR_ASSERT(partial < 1.f);
            partial = partial > 1.f ? 1.f : partial; //this shouldn't happen but has once!
            partialSum += partial;
        }
        prog += partialSum * subsoundFactor;
        PROGRESS_MONITOR_ASSERT(prog    <= 1.f);
        prog = prog > 1.f ? 1.f : prog; //this shouldn't happen

        return prog;
    }
}

void ProgressMonitor::prepare(int subsoundCount)
{
#if defined(_DEBUG) && OUTPUT_PROGRESSITEMS//PAS temp testing
    {
        FILE * f =fopen("C:\\progress_items.txt", "a+");
        fprintf(f, "\n"
                   "=========================\n"
                   "new build [%3d subsounds]\n"
                   "=========================\n", subsoundCount);
        fclose(f);
    }
#endif

    //clean up old build
    mCompleted.clear();
    foreach(const FSBANK_PROGRESSITEM *item, mProcessing)
    {
        PROGRESS_MONITOR_ASSERT(FSBank_ReleaseProgressItem(item) == FSBANK_OK);
    }
    mProcessing.clear();
    mQueued.clear();
    mWriting = false;

    mSubsoundCount = subsoundCount;
    for (int i = 0; i < mSubsoundCount; ++i)
    {
        mQueued.push_back(i);
    }
}

void ProgressMonitor::updateInternal(const BuildContext *context)
{
    PROGRESS_MONITOR_ASSERT(mSubsoundCount == context->numSubsounds());

    const FSBANK_PROGRESSITEM *item = NULL;
    FSBANK_RESULT result = FSBank_FetchNextProgressItem(&item);
    PROGRESS_MONITOR_ASSERT(result == FSBANK_OK);
    while (item != NULL)
    {
        processProgressItem(item, context);
        
        FSBANK_RESULT result = FSBank_FetchNextProgressItem(&item);
        PROGRESS_MONITOR_ASSERT(result == FSBANK_OK);
    }
}

QString ProgressMonitor::getFileNameStrings(BuildContext::LibSubsoundPtr libSubsound)
{
    //get the file name
    QString fileNames;
    for (unsigned int i = 0; i < libSubsound->numFileNames; ++i)
    {
        QString filePath = QDir::cleanPath(QString::fromUtf16((const ushort *)libSubsound->fileNames[i]));

        int lastSlash = filePath.lastIndexOf('/');
        if (i != 0) { fileNames.append(", "); }

        if (lastSlash != -1) 
            { fileNames.append( filePath.rightRef(filePath.length() - lastSlash - 1) ); }
        else                 
            { fileNames.append( filePath ); }
    }
    return fileNames;
}


void ProgressMonitor::processProgressItem(const FSBANK_PROGRESSITEM *item, const BuildContext *context)
{    
    class ItemCleanup
    {
    public:
        ItemCleanup(const FSBANK_PROGRESSITEM *item) : mItem(item) { }
        ~ItemCleanup() { if (mItem != NULL) PROGRESS_MONITOR_ASSERT(FSBank_ReleaseProgressItem(mItem) == FSBANK_OK); }
        void swap(const FSBANK_PROGRESSITEM *item) { mItem = item; }
        void disable() { swap(NULL); }
    private:
        const FSBANK_PROGRESSITEM *mItem;
    };

    const SubsoundIndex NO_SUBSOUND = -1;
    const ThreadIndex CALLER_THREAD = -1;

    ItemCleanup itemCleanup(item);
    const SubsoundIndex   subsoundIndex = item->subSoundIndex;
    const ThreadIndex     threadIndex   = item->threadIndex;
    const FSBANK_STATE    state         = item->state;
    const void           *stateData     = item->stateData;
    
    PROGRESS_MONITOR_ASSERT(subsoundIndex < mSubsoundCount);
    PROGRESS_MONITOR_ASSERT(state <= FSBANK_STATE_WARNING);
    
#if defined(DEBUG) && OUTPUT_PROGRESSITEMS//PAS temp testing
    {
        FILE * f =fopen("C:\\progress_items.txt", "a+");
        fprintf(f, "[%1d] (thread %1d) %s\n", subsoundIndex, threadIndex, stateToString(state));
        fclose(f);
    }
#endif //PAS temp testing
        
    if (subsoundIndex == NO_SUBSOUND)
    {
        if (state == FSBANK_STATE_WRITING)
        {
            mWriting = true;
            PRINT_CRIT("Writing out FSB file");
        }
        
        if (state == FSBANK_STATE_FAILED)
        {
            PRINT_ERR("Soundbank failed: %s",
                      ((FSBANK_STATEDATA_FAILED*)stateData)->errorString );
        }
        return;
    }

    // Remove any old records of this item
    bool wasQueued = mQueued.removeAll(subsoundIndex) != 0;
    if (mProcessing.contains(threadIndex))
    {
        PROGRESS_MONITOR_ASSERT(FSBank_ReleaseProgressItem(mProcessing[threadIndex]) == FSBANK_OK);
    }
    mProcessing.remove(threadIndex);

    //Make sure it's not already queued
    PROGRESS_MONITOR_ASSERT(!mQueued.contains(subsoundIndex));

    //Make sure it's not already processing
    foreach(const FSBANK_PROGRESSITEM *processingItem, mProcessing)
    {
        PROGRESS_MONITOR_ASSERT(processingItem->subSoundIndex != subsoundIndex);
        PROGRESS_MONITOR_ASSERT(processingItem->threadIndex != threadIndex);
    }

    // Make sure it's not already completed
    if (mCompleted.contains(subsoundIndex) && 
        state != FSBANK_STATE_FAILED /*hack!*/)
    {
        PROGRESS_MONITOR_ASSERT(false);
        mCompleted.removeAll(subsoundIndex);
    }

    // Process progress item
    BuildContext::LibSubsoundPtr libSubsound = context->subsound(subsoundIndex);
    if (state == FSBANK_STATE_FAILED)
    {
        mCompleted.push_back(subsoundIndex);
        PRINT_ERR("Subsound %d (%ls) failed: %s", 
                subsoundIndex,
                getFileNameStrings(libSubsound).utf16(),
                static_cast<const FSBANK_STATEDATA_FAILED*>(stateData)->errorString );
    }
    else
    {
        const char *status = NULL;
        if (state == FSBANK_STATE_FINISHED)
        {
            status = "cached";
            PROGRESS_MONITOR_ASSERT(!mCompleted.contains(subsoundIndex));
            if (!mCompleted.contains(subsoundIndex))
            {
                mCompleted.push_back(subsoundIndex);
            }
            PROGRESS_MONITOR_ASSERT(mCompleted.count() <= mSubsoundCount);
        }
        else
        {
            status = "processing";
            itemCleanup.disable();
            mProcessing[threadIndex] = item;
        }

        if (wasQueued)
        {
            PRINT_CRIT("%d: (%ls) [%s]", 
                        subsoundIndex, 
                        getFileNameStrings(libSubsound).utf16(),
                        status );
        }
    }
}


const char* ProgressMonitor::stateToString(FSBANK_STATE state)
{
    switch(state)
    {
    case FSBANK_STATE_DECODING:
        return "decoding";
    case FSBANK_STATE_ANALYSING:
        return "analysing";
    case FSBANK_STATE_PREPROCESSING:
        return "preprocessing";
    case FSBANK_STATE_ENCODING:
        return "encoding";
    case FSBANK_STATE_WRITING:
        return "writing";
    case FSBANK_STATE_FINISHED:
        return "finished";
    case FSBANK_STATE_FAILED:
        return "failed";
    default:
        PROGRESS_MONITOR_ASSERT(false);
        return "";
    }
}






}