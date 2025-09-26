#ifndef PROGRESS_MONITOR_H
#define PROGRESS_MONITOR_H

#include "build_context.hpp"

#include "logger.hpp"

#include <QList>
#include <QMap>



#define OUTPUT_PROGRESSITEMS 0 //debug only - write out each progress item to file




namespace FSBANK
{
    class ProgressMonitor
    {
        void compile_time_assertions()
        {
            COMPILE_TIME_ASSERT(FSBANK_STATE_DECODING      < FSBANK_STATE_WRITING);
            COMPILE_TIME_ASSERT(FSBANK_STATE_ANALYSING     < FSBANK_STATE_WRITING);
            COMPILE_TIME_ASSERT(FSBANK_STATE_PREPROCESSING < FSBANK_STATE_WRITING);
            COMPILE_TIME_ASSERT(FSBANK_STATE_ENCODING      < FSBANK_STATE_WRITING);
        }

    public:
        ProgressMonitor() : mSubsoundCount(0)
        { }

        ~ProgressMonitor()
        {
            mCompleted.clear();
            mProcessing.clear();
            mQueued.clear();
        }

        float progress();

        void update(const BuildContext *context) { updateInternal(context); }

        void prepare(int subsoundCount);

    private:
        void updateInternal(const BuildContext *context);

        QString getFileNameStrings(BuildContext::LibSubsoundPtr libSubsound);


        void processProgressItem(const FSBANK_PROGRESSITEM *item, const BuildContext *context);
        const char* stateToString(FSBANK_STATE state);

        static const int DEFAULT_BUFFER_SIZE = 2048;
        typedef int SubsoundIndex;
        typedef int ThreadIndex;

        QList<SubsoundIndex> mCompleted;
        typedef QMap<ThreadIndex, const FSBANK_PROGRESSITEM*> Processing;

        int mSubsoundCount;
        Processing mProcessing;
        QList<SubsoundIndex> mQueued;
        bool mWriting;
    };



} //FSBANK

#endif PROGRESS_MONITOR_H