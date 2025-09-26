#include "fmod_settings.h"

#include "fmod_time.h"
#include "fmod_os_misc.h"


namespace FMOD
{

/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
TimeStamp::TimeStamp()
{
    mIn = 0;
    mOut = 0;
    mTotalIn = 0;
    mTotalOut = 0;
    mPaused = false;
    mPausedIn = 0;
    mPausedOut = 0;
    mPausedTotal = 0;
    mPausedRefCount = 0;
    mTiming = false;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT TimeStamp::stampIn()
{
	FMOD_OS_Time_GetUs(&mIn);

    mTiming = true;

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT TimeStamp::stampOut(int damppercentage)
{
	unsigned int  val;
	float         total,smoothedtotal;
    float         dampratio = (float)damppercentage / 100;

	FMOD_OS_Time_GetUs(&val);

	mOut      = val;
	mTotalOut = val;

    if (mTotalOut < mTotalIn)
    {
        total = 0;
    }
    else
    {
	    total = (float)(mTotalOut - mTotalIn);
    }
    
	/*
        Smooth total
    */
    mAvTotal = (float)(mAvTotal * dampratio);
	mAvTotal += total;											
	smoothedtotal = (float)(mAvTotal * (1.0f - dampratio));

	/*
        Smooth cpu usage
    */
	mPercent = mPercent * dampratio;
    if (mOut > mIn)
    {
        unsigned int delta = mOut - mIn - mPausedTotal;

	    mPercent += (((float)delta * 100.0f / smoothedtotal) );
    }

	mCPUUsage = mPercent * (1.0f - dampratio);

	mTotalIn = val;
    
    mPausedTotal = 0;
    mPausedRefCount = 0;;
    mTiming = false;

	return FMOD_OK;
}


/*
	[DESCRIPTION]
    Returns the current system time value in milliseconds.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Calls the nanosecond counter and divides by 1000.
    May wrap regularly on certain platforms, only to be used on very short deltas.

	[SEE_ALSO]
*/
FMOD_RESULT TimeStamp::getCPUUsage(float *cpuusage)
{
    if (!cpuusage)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *cpuusage = mCPUUsage;

    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Returns the current system time value in milliseconds.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Calls the nanosecond counter and divides by 1000.
    May wrap regularly on certain platforms, only to be used on very short deltas.

	[SEE_ALSO]
*/
FMOD_RESULT TimeStamp::setPaused(bool paused)
{
    if (!mTiming)
    {
        return FMOD_OK;
    }

    if (paused)
    {
        if (!mPausedRefCount)
        {
	        FMOD_OS_Time_GetUs(&mPausedIn);
        }
        mPausedRefCount++;
    }
    else if (!paused)
    {
        mPausedRefCount--;
        if (!mPausedRefCount)
        {
	        FMOD_OS_Time_GetUs(&mPausedOut);

            if (mPausedOut > mPausedIn)
            {
                mPausedTotal += (mPausedOut - mPausedIn);
            }
        }
    }

    mPaused = paused;

    return FMOD_OK;
}

}
