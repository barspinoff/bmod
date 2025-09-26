#ifndef _FMOD_DSP_HARDWARE_H
#define _FMOD_DSP_HARDWARE_H

#include "fmod_settings.h"

#ifdef FMOD_SUPPORT_HARDWARE_DSPS

#include "fmod_dspi.h"

namespace FMOD
{   
    class DSPHardware : public DSPI
    {
        DECLARE_MEMORYTRACKER_NONVIRTUAL

    public:

        virtual FMOD_RESULT setHardwareInterface(ChannelI *channel, ChannelGroupI *channelGroup);
        virtual FMOD_RESULT remove();
        virtual FMOD_RESULT release(bool freethis = true);

    protected:

        ChannelI *mRootChannel;
        ChannelGroupI *mRootChannelGroup;
        LinkedListNode mDSPHardwareNode;
    };
}

#endif  /* FMOD_SUPPORT_HARDWARE_DSPS */

#endif  /* _FMOD_DSP_HARDWARE_H */
