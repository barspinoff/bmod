#include "build_context.hpp"

#include "sound_bank.hpp"
#include "settings.hpp"


#if COPY_QSTRINGS
void createCopy(const char **dest, const QString& src)
{
    int len = src.length();
    Q_ASSERT(len > 0);
    wchar_t *tempstr = new wchar_t[(len + 1) * sizeof(wchar_t)];
    src.toWCharArray(tempstr);
    tempstr[len] = L'\0';
//    Q_ASSERT( !src.compare(tempstr) );
    *dest = (const char *)tempstr;
}
void createCopyA(const char **dest, const QString& src)
{
    int len = src.length();
    Q_ASSERT(len > 0);
    char *tempstr = new char[(len + 1) * sizeof(char)];
    strcpy(tempstr, src.toAscii().constData());
    tempstr[len] = '\0';
//    Q_ASSERT( !src.compare(tempstr) );
    *dest = (const char *)tempstr;
}

#endif



namespace FSBANK
{


/*
    LibSubsound
*/
BuildContext::LibSubsound::LibSubsound() 
{ 
    fileNames = NULL;
    numFileNames = 0;
    speakerMap = FSBANK_SPEAKERMAP_DEFAULT;
    overrideFlags = FSBANK_BUILD_DEFAULT;
    overrideQuality = 0;
    desiredSampleRate = 0.0f;
    percentOptimizedRate = 0.0f;
}

void BuildContext::LibSubsound::init(const SoundBank *const bank, const Subsound *const subsound)
{
    numFileNames = subsound->count();
    Q_ASSERT(0 < numFileNames);

	// gather file names
    const char** tempFileNames = new const char*[numFileNames];
    for (unsigned int i = 0; i < numFileNames; ++i)
    {
#if COPY_QSTRINGS
        createCopy( &tempFileNames[i], subsound->at(i)->wholePath() );
#else
        tempFileNames[i] = subsound->at(i)->toAscii().constData();
#endif
    }
	fileNames = tempFileNames;

    overrideQuality = subsound->overrideQuality();
    desiredSampleRate = subsound->desiredSampleRate();

    speakerMap = subsound->speakerMap();
    
    // verify that only 'per subsound' flags have been overriden
    Q_ASSERT((subsound->buildFlagOverridesMask() & (~FSBANK_BUILD_OVERRIDE_MASK)) == 0);

    /*
        fsbank lib expects these flags to represent which bits to toggle rather
        than overrides. There is some bit twidling required to get them in the
        right form.
    */
    Flags<FSBANK_BUILDFLAGS> buildFlagToggle = bank->profile().buildFlags();
    buildFlagToggle.mask(subsound->buildFlagOverridesMask());
    buildFlagToggle.toggle(subsound->buildFlagOverrides());

    overrideFlags = buildFlagToggle;
}


BuildContext::LibSubsound::~LibSubsound()
{
    if (fileNames)
    {
#if COPY_QSTRINGS
        for (unsigned int i = 0; i < numFileNames; ++i)
        {
            Q_ASSERT(fileNames[i] != NULL);
            delete [] fileNames[i];
        }
#endif
        delete [] fileNames;
    }
}

BuildContext::BuildContext() : mOutputFileName(NULL), mEncryptionKey(NULL), mSubsoundArray(NULL)
{
}

BuildContext::~BuildContext()
{
    clear();
}

bool BuildContext::clear()
{
    delete [] mSubsoundArray;
    mSubsoundArray = NULL;

    delete mEncryptionKey;
    mEncryptionKey = NULL;

    delete mOutputFileName;
    mOutputFileName = NULL;

    return true;
}

bool BuildContext::construct(const SoundBank* const bank)
{
    if (!clear())
    {
        return false;
    }

    mNumSubsounds = bank->count();
    mSubsoundArray = new LibSubsound[mNumSubsounds];

    mFormat = bank->profile().format();
    // use bitwise or because some flags may already be set!
    mBuildFlags |= bank->profile().buildFlags();
    mQuality = bank->profile().quality();

    for (unsigned int i = 0; i < mNumSubsounds; ++i)
    {
        mSubsoundArray[i].init(bank, bank->at(i));
    }

    if (!bank->encryptionKey().isEmpty())
    {
#if COPY_QSTRINGS
        createCopyA(&mEncryptionKey, bank->encryptionKey());
#else    
        mEncryptionKey = mEncryptionKey.toAscii().constData();
#endif
    }
    else
    {
        mEncryptionKey = NULL;
    }
    
#if COPY_QSTRINGS
    createCopy(&mOutputFileName, bank->outputFilePath());
#else    
    mOutputFileName = bank->mOutputFileName.toAscii().constData()
#endif

    return true;
}





} //FSBANK