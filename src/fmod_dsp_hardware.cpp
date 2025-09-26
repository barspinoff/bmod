#include "fmod_dsp_hardware.h"

#ifdef FMOD_SUPPORT_HARDWARE_DSPS

#include "fmod_channeli.h"
#include "fmod_channelgroupi.h"
#include <assert.h>

namespace FMOD
{

/*
[
    [DESCRIPTION]
    Store the root node in the hardware channel / channel group hierarchy where this
    DSP node is 'logically attached'

    [REMARKS]
]
*/
FMOD_RESULT DSPHardware::setHardwareInterface(ChannelI *channel, ChannelGroupI *channelGroup)
{
    assert(channel || channelGroup);
    assert(!(channel && channelGroup));

    FMOD_RESULT result = remove();
    CHECK_RESULT(result);

    mRootChannel = channel;
    mRootChannelGroup = channelGroup;

    if (mRootChannel)
    {
        mDSPHardwareNode.addBefore(&mRootChannel->mDSPHardwareHead);
    }
    else if (mRootChannelGroup)
    {
        mDSPHardwareNode.addBefore(&mRootChannelGroup->mDSPHardwareHead);
    }

    mDSPHardwareNode.setData(this);

    return FMOD_OK;
}


/*
[
    [DESCRIPTION]
    Remove association between this DSP and the channel / channel group hierarchy

    [REMARKS]
]
*/
FMOD_RESULT DSPHardware::remove()
{
    FMOD_RESULT result = FMOD_OK;

    mDSPHardwareNode.removeNode();

    if (mRootChannel)
    {
        result = mRootChannel->removeDSP(this);
        CHECK_RESULT(result);

        mRootChannel = NULL;
    }
    else if (mRootChannelGroup)
    {
        mRootChannelGroup->removeDSP(this);
        mRootChannelGroup = NULL;
    }
    
    return FMOD_OK;
}


/*
[
    [DESCRIPTION]
    Free up any resources allocated by this DSP including itself

    [REMARKS]
]
*/
FMOD_RESULT DSPHardware::release(bool freethis)
{
    FMOD_RESULT result = remove();
    CHECK_RESULT(result);

    if (mDescription.release)
    {
        result = mDescription.release((FMOD_DSP_STATE *)this);
        CHECK_RESULT(result);
    }

    if (freethis)
    {
        FMOD_Memory_Free(this);
    }

    return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER
/*
[
    [DESCRIPTION]
    Describe any memory allocations made by this class

    [REMARKS]
]
*/
FMOD_RESULT DSPHardware::getMemoryUsedImpl(MemoryTracker *tracker)
{
    FMOD_RESULT result = DSPI::getMemoryUsedImpl(tracker);
    CHECK_RESULT(result);

    return FMOD_OK;
}
#endif

}   /* namespace FMOD */

#endif  /* FMOD_SUPPORT_HARDWARE_DSPS */
