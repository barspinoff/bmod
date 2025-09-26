#include "fsbank_system.h"

FSBANK_RESULT FB_API FSBank_MemoryInit(FSBANK_MEMORY_ALLOCCALLBACK userAlloc, FSBANK_MEMORY_REALLOCCALLBACK userRealloc, FSBANK_MEMORY_FREECALLBACK userFree)
{
    return FSBANK::FSBankSystem::getInstance().memoryInit(userAlloc, userRealloc, userFree);
}

FSBANK_RESULT FB_API FSBank_Init(FSBANK_FSBVERSION version, FSBANK_INITFLAGS flags, unsigned int numSimultaneousJobs, const char *cacheDirectory)
{
    return FSBANK::FSBankSystem::getInstance().init(version, flags, numSimultaneousJobs, cacheDirectory);
}

FSBANK_RESULT FB_API FSBank_Release()
{
    return FSBANK::FSBankSystem::getInstance().release();
}

FSBANK_RESULT FB_API FSBank_Build(const FSBANK_SUBSOUND *subSounds, unsigned int numSubSounds, FSBANK_FORMAT encodeFormat, FSBANK_BUILDFLAGS buildFlags, unsigned int quality, const char *encryptKey, const char *outputFileName)
{
    return FSBANK::FSBankSystem::getInstance().build(subSounds, numSubSounds, encodeFormat, buildFlags, quality, encryptKey, outputFileName);
}

FSBANK_RESULT FB_API FSBank_BuildCancel()
{
    FSBANK::FSBankSystem::getInstance().setBuildCancel();
    return FSBANK_OK;
}

FSBANK_RESULT FB_API FSBank_FetchNextProgressItem(const FSBANK_PROGRESSITEM **progressItem)
{
    return FSBANK::FSBankSystem::getInstance().fetchNextProgressItem(progressItem);
}

FSBANK_RESULT FB_API FSBank_ReleaseProgressItem(const FSBANK_PROGRESSITEM *progressItem)
{
    return FSBANK::FSBankSystem::getInstance().releaseProgressItem(progressItem);
}

FSBANK_RESULT FB_API FSBank_MemoryGetStats(unsigned int *currentAllocated, unsigned int *maximumAllocated)
{
    return FSBANK::FSBankSystem::getInstance().memoryGetStats(currentAllocated, maximumAllocated);
}
