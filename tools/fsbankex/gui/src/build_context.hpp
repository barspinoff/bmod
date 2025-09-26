#ifndef BUILD_CONTEXT_HPP
#define BUILD_CONTEXT_HPP


#include "utility_functions.hpp"

#include "fsbank.h"

#include "fmod_stringw.h"

#include <QThread>


namespace FSBANK
{    
    class SoundBank;
    class Subsound;


    class BuildContext : public QThread
    {
    public:
        BuildContext(const SoundBank *const bank) :
            mCompleted(false),
            mResult(FSBANK_OK),
            mBuildFlags(FSBANK_BUILD_DEFAULT),
            mSubsoundArray(NULL),
            mOutputFileName(NULL),
            mEncryptionKey(NULL)
        {
            construct(bank);
        }

        ~BuildContext();

        bool clear();
        bool completed() const { return mCompleted; }
        FSBANK_RESULT getResult() { return mResult; }

    private:
        
        /*
            LibSubsound
            size *MUST* match that of FSBANK_SUBSOUND

            *** DO NOT add any member data or vitrual functions! ***
        */
        struct LibSubsound : public FSBANK_SUBSOUND
        {
            LibSubsound();
            void init(const SoundBank* const bank, const Subsound* const subsound);
            ~LibSubsound();
            inline void compileTimeAssertions()
            {
                COMPILE_TIME_ASSERT( sizeof(LibSubsound) == sizeof(FSBANK_SUBSOUND) );
            }
        };

    public:
        typedef const LibSubsound* LibSubsoundPtr;
        LibSubsoundPtr subsound(unsigned int index) const
        {
            Q_ASSERT(index < mNumSubsounds);
            return &mSubsoundArray[index];
        }
        int numSubsounds() const { return mNumSubsounds; }

        const FSBANK_SUBSOUND* subSoundArray()  const { return mSubsoundArray; }
        const char*            outputFileName() const { return mOutputFileName; }
        const char*            encryptionKey()  const { return mEncryptionKey; }

        inline void buildFSB() { start(); }

        void cancel() 
        { 
            FSBANK_RESULT result = FSBank_BuildCancel();
        }

    private:

        BuildContext();
        bool construct(const SoundBank *const bank);


        void run()
        {
            mResult = FSBank_Build(mSubsoundArray, mNumSubsounds, mFormat, mBuildFlags, mQuality, mEncryptionKey, mOutputFileName);
            mCompleted = true;
        }

        FSBANK_RESULT mResult;
        LibSubsound *mSubsoundArray;

        const char *mOutputFileName;
        const char *mEncryptionKey;
        unsigned int mNumSubsounds;
        FSBANK_FORMAT mFormat;
        FSBANK_BUILDFLAGS mBuildFlags;
        unsigned int mQuality;
        bool mCompleted;
    };


}

#endif //BUILD_CONTEXT_HPP