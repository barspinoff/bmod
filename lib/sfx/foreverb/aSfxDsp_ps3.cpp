#include <stdio.h>

#include "aSfxDsp.hpp"
#include "3dl2.h"

#include <stdlib.h>
#include <string.h>	// for memmove and memcpy

#include "../../../src/fmod_memory.h"
#include "../../../src/fmod_types.h"

#ifdef PLATFORM_PS3_SPU
    #include <cell/dma.h>
    #include <spu_intrinsics.h>
    #include "fmod_common_spu.h"
    #include "fmod_spu_printf.h"

    #define USESPUINTRINSICS
#endif

#define ADD_ANTI_DENORMALS_TO_INPUT

#define SfxDataMove(source, dest, bytes)	memmove(dest, source, (unsigned)bytes)

//-----------------------------------------------------------------------------

#ifndef PLATFORM_PS3_SPU

int ASfxDsp::init(float rate)
{
	int delayLine;
	int error = 0;

//	mLateDelays = NULL;
	mEarlyLateDelay = NULL;
//	mEarlyDelay = NULL;
//	mAllpassDelays = NULL; 
	
	ZeroWritePointers();
	
	mEarlyLateSec[0] = 0.040f;
	mEarlyLateSamples[0] = (int)(mEarlyLateSec[0] * rate);
	SetLate_EarlyLateDelayTaps(0.060f, kEarlyLateNextLengthSec, kEarlyLateDelayRatio, rate);


    for (delayLine=0; delayLine<kNumEarlyLateDelayTaps; delayLine++)
	{
		mOldEarlyLateSamples[delayLine] = mEarlyLateSamples[delayLine];
	}

	SetEarlyDelay(kEarlyFirstDelaySec, kEarlyDelayRatio, rate);
	SetAllpassDelays(rate);	
	SetLateDelays(LOWEST_DELAY_LINE_LENGTH_SEC, DELAY_LINE_RATIO, LOWEST_DELAY_LINE_LENGTH_B_SEC, DELAY_LINE_RATIO_B, rate);

	for (delayLine=0; delayLine<kNumLateReverbDelays; delayLine++)
	{
		mOldLateDelayLenSamples[delayLine] = mLateDelayLenSamples[delayLine];
		mLateChanged[delayLine] = false;
		mDecayHFChanged[delayLine] = false;
    }

	if ((error = AllocateLateDelays(kNumLateReverbDelays, mLateDelayLenSec, rate)))	// assignment, not comparison!
	{
		return error;
	}
	
	if ((error = AllocateEarlyLateDelay(mEarlyLateSec, rate)))
	{
		return error;
	}
	
	if ((error = AllocateAllpassDelays(kNumAllpassDelays, mAllpassDelayLenSec, rate)))
	{
		return error;
	}
	
	if ((error = AllocateEarlyDelay(mEarlyDelayLenSec[kNumEarlyDelayTaps-1], rate)))
	{
		return error;
	}

	mNumAllocatedInBuffSamples = 0;
	
	mInBuff = 0;

	for (delayLine=0; delayLine<kNumLateReverbDelays; delayLine++)
	{
		mOldFeedback[delayLine] = mPrevFeedback[delayLine] = mLatchFeedback[delayLine] = mFeedback[delayLine] = 0.32f;	
		mLatchDecayHF[delayLine] = mPrevDecayHF[delayLine] = mOldDecayHF[delayLine] = mDecayHF[delayLine] = 0.40f;			
		mLatchOneMinusDecayHF[delayLine] = 1.0f - mDecayHF[delayLine];
	}

	mHadamard = 1.0f;  
	mOldRoomHF = mPrevRoomHF = mLatchRoomHF = mRoomHF = 0.98f;	
	mRoomHFChanged = false;

    memset(&mRoomLFcoeffs, 0, sizeof(struct coeff2ndorder));
	
    mRoomLFcoeffs.a0 = 1.0f;
    mRoomLF = 0.0f;

	mDiffusionScale = 0.25f;	// 0.3535;	// cos^4(PI/4)
	mAllpassGain = 0.63f;	// ?
	mPrevLRgain = mOldLRgain = mLatchLRgain = mLRgain = 0.0f;	// ?
	mLRgainChanged = false;
	mPrevERgain = mOldERgain = mLatchERgain = mERgain = 0.0f;		// ?
	mERgainChanged = false;
	ClearReverbInternalBuffers();
	
	return 0;
}

void ASfxDsp::close()
{
/*
	if (mInBuff)
	{
		FMOD_Memory_Free(mInBuff);
	}
	mInBuff = NULL;
*/

	DeallocateLateDelays();
	DeallocateEarlyLateDelay();
    DeallocateAllpassDelays();
    DeallocateEarlyDelay();
}


int ASfxDsp::AllocateLateDelays(int numDelays, float *delaySec, float sampleRate)
{
	int delaySamples;
	
	DeallocateLateDelays();		// But if it hasn't changed, we may want to skip all this...

	for (int delayLine=0; delayLine<kNumLateReverbDelays; delayLine++)
	{
		delaySamples = (int)(delaySec[delayLine] * sampleRate) + 1;
	
		delaySamples = NextPowerOf2(delaySamples);

		// Allocate delay
		
		if ((mLateDelaysMemory[delayLine] = (float*) FMOD_Memory_Calloc((delaySamples * sizeof(float)) + 16 + 16)) == NULL)
		{
			return REVERB_LATE_ALLOCATION_ERR;
		}
        mLateDelays[delayLine] = (float *)(((unsigned long)mLateDelaysMemory[delayLine] + 15) & ~15);
		
		mLateDelaySamplesAllocated[delayLine] = delaySamples;
		mLateMask[delayLine] = delaySamples - 1;
		mLateWritePointer[delayLine] = 0;	
	}
	
	return 0;
}

int ASfxDsp::AllocateEarlyLateDelay(float *delaySec, float sampleRate)
{
	// Allocate it to the max Ref & Rev delays, so we don't have to reallocate it if the delays change.
	float maxDelaySec = I3DL2LISTENER_MAXREFLECTIONSDELAY + I3DL2LISTENER_MAXREVERBDELAY
				+ delaySec[kNumEarlyLateDelayTaps-1] - delaySec[kNumEarly_EarlyLateDelayTaps];

	int delaySamples = (int)(maxDelaySec * sampleRate) + 1;
	
	delaySamples = NextPowerOf2(delaySamples);
	
	DeallocateEarlyLateDelay();		// But if it hasn't changed, we may want to skip all this...
	
	// Allocate delay
	
	if ((mEarlyLateDelayMemory = (float*) FMOD_Memory_Calloc((delaySamples * sizeof(float)) + 16)) == NULL)
	{
		return REVERB_EARLYLATE_ALLOCATION_ERR;
	}
	mEarlyLateDelay = (float *)(((unsigned long)mEarlyLateDelayMemory + 15) & ~15);

	mEarlyLateSamplesAllocated = delaySamples;
	mEarlyLateMask = delaySamples - 1;
	
	return 0;
}

int ASfxDsp::AllocateAllpassDelays(int numDelays, float *delaySec, float sampleRate)
{
	int		delaySamples;
	
	DeallocateAllpassDelays();		// But if it hasn't changed, we may want to skip all this...

	for (int delayLine=0; delayLine<kNumAllpassDelays; delayLine++)
	{
		delaySamples = (int)(delaySec[delayLine] * sampleRate) + 1;
		delaySamples = NextPowerOf2(delaySamples);
        if (delaySamples > 512)
        {
            delaySamples = 512;
        }
		
		mAllpassSamplesAllocated[delayLine] = delaySamples;
		mAllpassMask[delayLine] = delaySamples - 1;
		mAllpassWritePointer[delayLine] = 0;		// Do this here?
	}
	
	return 0;
}

int ASfxDsp::AllocateEarlyDelay(float delaySec, float sampleRate)
{
	int delaySamples = (int)(delaySec * sampleRate) + 1;
	
	delaySamples = NextPowerOf2(delaySamples);

	DeallocateEarlyDelay();		// But if it hasn't changed, we may want to skip all this...
	
	mEarlyDelaySamplesAllocated = delaySamples;
	mEarlyMask = delaySamples - 1;
	
	return 0;
}

int	ASfxDsp::NextPowerOf2(int delaySamples)
{
	return 1 << ((int)(FMOD_LOG((float)delaySamples) / FMOD_LOG(2.0f)) + 1);
}


void ASfxDsp::DeallocateLateDelays()
{
//	if (mLateDelays)
	{
		for (int delayLine=0; delayLine<kNumLateReverbDelays; delayLine++)
		{
			if (mLateDelaysMemory[delayLine])
			{
				FMOD_Memory_Free(mLateDelaysMemory[delayLine]);
			}

			mLateDelays[delayLine] = mLateDelaysMemory[delayLine] = NULL;
		}
		
//		FMOD_Memory_Free (mLateDelays);
	}
	
//	mLateDelays = NULL;
}

void ASfxDsp::DeallocateAllpassDelays()
{
/*
	if (mAllpassDelays)
	{
		for (int delayLine=0; delayLine<kNumAllpassDelays; delayLine++)
		{
			if (mAllpassDelays[delayLine])
			{
				FMOD_Memory_Free(mAllpassDelays[delayLine]);
			}

			mAllpassDelays[delayLine] = NULL;
		}
		
		FMOD_Memory_Free (mAllpassDelays);
	}
	
	mAllpassDelays = NULL;
*/
}

void ASfxDsp::DeallocateEarlyDelay()
{
/*
	if (mEarlyDelay)
	{
		FMOD_Memory_Free(mEarlyDelay);
	}
	
	mEarlyDelay = NULL;
*/
}

void ASfxDsp::DeallocateEarlyLateDelay()
{
	if (mEarlyLateDelayMemory)
	{
		FMOD_Memory_Free(mEarlyLateDelayMemory);
	}
	
	mEarlyLateDelay = mEarlyLateDelayMemory = NULL;
}

//-----------------------------------------------------------------------------
//#pragma export(UpdateBufferSize)
int ASfxDsp::UpdateBufferSize(int newMaxBlockSize)
{
	// nothing to do if the maximum number of samples per processing block hasn't changed
	if (newMaxBlockSize == mNumAllocatedInBuffSamples)
    {
		return 0;	// buffer size wasn't changed
    }

	// update with the new value
	mNumAllocatedInBuffSamples = newMaxBlockSize;
    
    /*
    FMOD_OS_CriticalSection_Enter(mSystem->mDSPCrit);

	// (re)allocate audio buffers in mInBuff
	if (mInBuffMemory != NULL)
	{
		FMOD_Memory_Free(mInBuffMemory);
	}
	
	mInBuffMemory = (float*) FMOD_Memory_Alloc((newMaxBlockSize * sizeof(float)) + 16); 
    if (!mInBuffMemory)
    {
        FMOD_OS_CriticalSection_Leave(mSystem->mDSPCrit);
        return REVERB_INBUFF_ALLOCATION_ERR;
    }
    mInBuff = (float *)FMOD_ALIGNPOINTER(mInBuffMemory, 16);

    FMOD_OS_CriticalSection_Leave(mSystem->mDSPCrit);
    */

    mInBuff = (float *)FMOD_ALIGNPOINTER(mInBuffMemory, 16);

	return 0;	// buffer size changed
}

//-----------------------------------------------------------------------------
//#pragma export (ASfxDsp::ClearBuffers)
void ASfxDsp::ClearBuffers()
{
	ClearInBuff();
	ClearReverbInternalBuffers();
}


//-----------------------------------------------------------------------------
void ASfxDsp::ClearInBuff()
{
//	if (mInBuff != NULL)
	{
		// CHANGE THIS TO A BLOCK MOVE
		for (int i=0; i < mNumAllocatedInBuffSamples; i++)
		{
			mInBuff[i] = 0.0f;
		}
	}
}


//-----------------------------------------------------------------------------
void ASfxDsp::ClearReverbInternalBuffers()
{
	int delayLine;
	
	if (mLateDelays)
	{
		for (delayLine=0; delayLine<kNumLateReverbDelays; delayLine++)
		{
			if (mLateDelays[delayLine])
			{
				// CHANGE THESE TO BLOCK MOVES FOR BETTER EFFICIENCY
				for (int samp=0; samp<mLateDelaySamplesAllocated[delayLine]; samp++)	
				{
					mLateDelays[delayLine][samp] = 0.0f;
				}
			}
		}
	}
	
	// Clear earlyLate delay line.
	// Replace this with a block move.
	int samp;
    for (samp=0; samp<mEarlyLateSamplesAllocated; samp++)
	{
		mEarlyLateDelay[samp] = 0.0f;
	}
	
	// Clear early delay line.
	// Replace this with a block move.
	for (samp=0; samp<mEarlyDelaySamplesAllocated; samp++)
	{
		mEarlyDelay[samp] = 0.0f;
	}
	
	// Clear allpass delays
	for (delayLine=0; delayLine<kNumAllpassDelays; delayLine++)
	{
		for (int samp=0; samp<mAllpassSamplesAllocated[delayLine]; samp++)
		{
			mAllpassDelays[delayLine][samp] = 0.0f;
		}
	}
	
   mMatrix   = mMatrixMem;
   mzDecayHF = mzDecayHFMem;
   mInBuff = (float *)FMOD_ALIGNPOINTER(mInBuffMemory, 16);

	// Zero the internal variables
   memset(mzDecayHF, 0, kNumLateReverbDelays * sizeof(float));
   memset(mMatrix, 0, kNumMatrixStages * kNumLateReverbDelays * sizeof(float));
   mzRoomHF0 = 0.0f;
   mzRoomHF1 = 0.0f;
   mzRoomLF0 = 0.0f;
   mzRoomLF1 = 0.0f;
}


#endif //PLATFORM_PS3_SPU


#define USETEMPBUFFERS

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~ DoDSPProcessing ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void ASfxDsp::DoDSPProcessing (float *inAudio, float *outAudio, int channels, unsigned int l_sampframes, float rate, float drymix, unsigned short speakermask)
{
	unsigned int	i;
	int				ch;	
	float           eruOut[kNumEarlyDelayTaps + 1];
	float			val;
    float           oldVal;
	int				delayLine, delayTap;
	unsigned int	sampframes = (unsigned int)l_sampframes;
	unsigned int	sampframesmi = 0;	// sampframes - i
	float			invSampframes = 1.0f / (float)sampframes;
    float          *inbuffmram = mInBuff; 

    mMatrix   = mMatrixMem;
    mzDecayHF = mzDecayHFMem;
    mInBuff   = (float *)FMOD_ALIGNPOINTER(mInBuffMemory, 16);

#ifdef ADD_ANTI_DENORMALS_TO_INPUT
#define VERY_SMALL_BUT_NOT_DENORMAL_VALUE	(1.0e-15f)

    #ifdef USESPUINTRINSICS
    if (channels == 8)
    {
        vector float v_smallval1 = {  VERY_SMALL_BUT_NOT_DENORMAL_VALUE,  VERY_SMALL_BUT_NOT_DENORMAL_VALUE,  VERY_SMALL_BUT_NOT_DENORMAL_VALUE,  VERY_SMALL_BUT_NOT_DENORMAL_VALUE };
        vector float v_smallval2 = { -VERY_SMALL_BUT_NOT_DENORMAL_VALUE, -VERY_SMALL_BUT_NOT_DENORMAL_VALUE, -VERY_SMALL_BUT_NOT_DENORMAL_VALUE, -VERY_SMALL_BUT_NOT_DENORMAL_VALUE };

        vector float *v_src  = (vector float *)inAudio;
        vector float *v_dest = (vector float *)outAudio;  

        for (i = 0; i < sampframes / 4; i++)
        {
            v_dest[0] = spu_add(v_src[0], v_smallval1);
            v_dest[1] = spu_add(v_src[1], v_smallval1);
            v_dest[2] = spu_add(v_src[2], v_smallval2);
            v_dest[3] = spu_add(v_src[3], v_smallval2);
            v_dest[4] = spu_add(v_src[4], v_smallval1);
            v_dest[5] = spu_add(v_src[5], v_smallval1);
            v_dest[6] = spu_add(v_src[6], v_smallval2);
            v_dest[7] = spu_add(v_src[7], v_smallval2);

            v_src +=8;
            v_dest+=8;
        }
    }
    else
    #endif
    {
	    // mix very quiet noise (-300 dB) into the input signal to hopefully avoid any denormal values
	    for (ch=0; ch < channels; ch++)
	    {
		    for (i=0; i < sampframes; i += 2)
            {
			    outAudio[ch + channels * i] = inAudio[ch + channels * i] + VERY_SMALL_BUT_NOT_DENORMAL_VALUE;
            }
		    for (i=1; i < sampframes; i += 2)
            {
			    outAudio[ch + channels * i] = inAudio[ch + channels * i] - VERY_SMALL_BUT_NOT_DENORMAL_VALUE;
            }
	    }
    }
#undef VERY_SMALL_BUT_NOT_DENORMAL_VALUE
#endif

	// Copy input into our input buffer. This may be faster than doing it inside the big loop.
	BlockProcessInput(sampframes, channels, outAudio, rate);	

	// Adjust the EarlyLate read pointers in case Ref or Rev delays have changed
	for (delayTap=0; delayTap<kNumEarlyLateDelayTaps; delayTap++)
	{
		mEarlyLateReadPointer[delayTap] = (mEarlyLateSamples[delayTap] + mEarlyLateWritePointer - 1) & mEarlyLateMask;
		mEarlyLateReadPointer[delayTap] &= ~3;

        if (mEarlyLateSamples[delayTap] == mOldEarlyLateSamples[delayTap])
		{
			mEarlyLateChanged[delayTap] = false;
		}
		else	// If the delay has changed, we need to do two reads and crossfade them.
		{
			mEarlyLateChanged[delayTap] = true;
			mOldEarlyLateReadPointer[delayTap] = (mOldEarlyLateSamples[delayTap] + mEarlyLateWritePointer - 1) & mEarlyLateMask;
			mOldEarlyLateSamples[delayTap] = mEarlyLateSamples[delayTap];	// For next time...
		}
    }
	// Deal with interpolations and crossfades
	for (delayLine=0; delayLine<kNumLateReverbDelays; delayLine++)
	{
		// Adjust the Late read pointers in case late delay sizes have changed
		mLateReadPointer[delayLine] = (mLateDelayLenSamples[delayLine] + mLateWritePointer[delayLine] - 1) 
										& mLateMask[delayLine];
		mLateReadPointerB[delayLine] = (mLateDelayLenBSamples[delayLine] + mLateWritePointer[delayLine] - 1) 
										& mLateMask[delayLine];
		if (mLateDelayLenSamples[delayLine] == mOldLateDelayLenSamples[delayLine])
		{
			mLateChanged[delayLine] = false;
		}
		else	// If the late delays changed, we need to do two reads and crossfade them.
		{
			mLateChanged[delayLine] = true;
			mOldLateReadPointer[delayLine] = (mOldLateDelayLenSamples[delayLine] + mLateWritePointer[delayLine] - 1) 
										& mLateMask[delayLine];
			mOldLateDelayLenSamples[delayLine] = mLateDelayLenSamples[delayLine];	// For next time...
		}
		
		mLatchFeedback[delayLine] = mFeedback[delayLine];		// Latch it in case it changes in the interim.
		
		if (mLatchFeedback[delayLine] == mOldFeedback[delayLine])
		{
			mPrevFeedback[delayLine] = mLatchFeedback[delayLine];	// Use it for our crossfade (in case mFeedback hasn't changed)
		}
		else
		{
			if (!mLateChanged[delayLine])	// if we haven't made these changes above
			{
				mLateChanged[delayLine] = true;
				mOldLateReadPointer[delayLine] = (mOldLateDelayLenSamples[delayLine] + mLateWritePointer[delayLine] - 1) & mLateMask[delayLine];
				// We do this inside the 'if', because mOldLateDelayLenSamples gets changed above, 
				// which would change mOldLateReadPointer back to mLateReadPointer.
			}
			
			mPrevFeedback[delayLine] = mOldFeedback[delayLine];	// For our crossfade
			mOldFeedback[delayLine] = mLatchFeedback[delayLine];		// For next time...
		}
		
		mLatchDecayHF[delayLine] = mDecayHF[delayLine];		// Latch it for our interpolation.
		mLatchOneMinusDecayHF[delayLine] = 1.0f - mLatchDecayHF[delayLine];
		
		if (mLatchDecayHF[delayLine] == mOldDecayHF[delayLine])
		{
			mDecayHFChanged[delayLine] = false;
		}
		else
		{
			mDecayHFChanged[delayLine] = true;
			mPrevDecayHF[delayLine] = mOldDecayHF[delayLine];	// For our interpolation
			mOldDecayHF[delayLine] = mLatchDecayHF[delayLine];	// For next time...
		}
	}

	mLatchLRgain = mLRgain;
	
	if (mLatchLRgain == mOldLRgain)
	{
		mLRgainChanged = false;
	}
	else
	{
		mLRgainChanged = true;
		mPrevLRgain = mOldLRgain;		// For our interpolation
		mOldLRgain = mLatchLRgain;		// For next time
	}

	mLatchERgain = mERgain;
	
	if (mLatchERgain == mOldERgain)
	{
		mERgainChanged = false;
	}
	else
	{
		mERgainChanged = true;
		mPrevERgain = mOldERgain;		// For our interpolation
		mOldERgain = mLatchERgain;		// For next time
	}

	mLatchRoomHF = mRoomHF;
	
	if (mLatchRoomHF == mOldRoomHF)
	{
		mRoomHFChanged = false;
	}
	else
	{
		mRoomHFChanged = true;
		mPrevRoomHF = mOldRoomHF;		// For our interpolation
		mOldRoomHF = mLatchRoomHF;		// For next time
	}

    /*
	mLatchRoomLF = mRoomLF;
	
	if (mLatchRoomLF == mOldRoomLF)
	{
		mRoomLFChanged = false;
	}
	else
	{
		mRoomLFChanged = true;
		mPrevRoomLF = mOldRoomLF;		// For our interpolation
		mOldRoomLF = mLatchRoomLF;		// For next time
	}
    */

#ifdef USETEMPBUFFERS
    float tempbuff1_m[(8*260) + 4];  // 8.1k (+4 for misaligned reads)
    float tempbuff3_m[(8*260) + 4];  // 8.1k
    float tempbuff4_m[(1*256) + 4];  // 1k
    volatile float *tempbuff[8];
    volatile float *tempbuff2[9];
    volatile float *tempbuff3[8];
    volatile float *tempbuff4;
    int   offset;

    memset(tempbuff1_m, 0, ((8*260) + 4) * sizeof(float));
    memset(tempbuff3_m, 0, ((8*260) + 4) * sizeof(float));  // 8.1k
    memset(tempbuff4_m, 0, ((1*256) + 4) * sizeof(float));  // 1k
    memset(mTempbuff,   0, ((9*256) + 4 ) * sizeof(float));

    for (i = 0; i < 8; i++)
    {
        tempbuff[i]  = (float *)FMOD_ALIGNPOINTER((unsigned int)&tempbuff1_m[i * 260], 16);
        tempbuff3[i] = (float *)FMOD_ALIGNPOINTER((unsigned int)&tempbuff3_m[i * 260], 16);
    }  
    for (i = 0; i < 9; i++)
    {
        tempbuff2[i] = (float *)FMOD_ALIGNPOINTER((unsigned int)&mTempbuff[i * 256], 16);
    }  
    tempbuff4 = (float *)FMOD_ALIGNPOINTER((unsigned int)&tempbuff4_m, 16);

#ifdef PLATFORM_PS3_SPU
    uint32_t dmawaitmask = 0;
    uint32_t dmacmdtag   = 0;
#endif
    
    //////////////////////////////////
    //             READ             //
    //////////////////////////////////

    // mEarlyLateDelay
    for (i=0; i < kNumEarlyLateDelayTaps; i++)
    {
        // mEarlyLateDelay
        int prevoff = (mEarlyLateReadPointer[i] - sampframes) & mEarlyLateMask;
        if (prevoff > mEarlyLateReadPointer[i])
        {
            #ifdef PLATFORM_PS3_SPU
            cellDmaGet((void *)&tempbuff2[i][0],                                     (uint64_t)(mEarlyLateDelay + prevoff), (sampframes - mEarlyLateReadPointer[i]) * sizeof(float), dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;

            cellDmaGet((void *)&tempbuff2[i][sampframes - mEarlyLateReadPointer[i]], (uint64_t)(mEarlyLateDelay + 0),       mEarlyLateReadPointer[i]  * sizeof(float),               dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
            #else

            memcpy((void *)&tempbuff2[i][0],                                     mEarlyLateDelay + prevoff, (sampframes - mEarlyLateReadPointer[i]) * sizeof(float));    // DMA READ
            memcpy((void *)&tempbuff2[i][sampframes - mEarlyLateReadPointer[i]], mEarlyLateDelay + 0,                     mEarlyLateReadPointer[i]  * sizeof(float));    // DMA READ           
            #endif
        }
        else
        {
            #ifdef PLATFORM_PS3_SPU           
            cellDmaGet((void *)&tempbuff2[i][0], (uint64_t)(mEarlyLateDelay + prevoff), sampframes * sizeof(float), dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
            #else            
            memcpy((void *)&tempbuff2[i][0], mEarlyLateDelay + prevoff, sampframes * sizeof(float)); // DMA READ            
            #endif
        }        
    }

    //////////////////////////////////
    //             READ             //
    //////////////////////////////////

    // mLateDelays (mLateReadPointer[delayLine])
    for (delayLine=0; delayLine<mNumLateReverbDelays; delayLine++)
    {
        int latereadoff = mLateReadPointer[delayLine] + 1;
        int prevoff = ((latereadoff - sampframes) - 4) & mLateMask[delayLine];

        if (prevoff > latereadoff)
        {
            #ifdef PLATFORM_PS3_SPU
            cellDmaGet((void *)&tempbuff[delayLine][0],                              (uint64_t)(mLateDelays[delayLine] + prevoff), ((sampframes - latereadoff) + 4) * sizeof(float), dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
            cellDmaGet((void *)&tempbuff[delayLine][(sampframes - latereadoff) + 4], (uint64_t)(mLateDelays[delayLine] + 0),                      latereadoff       * sizeof(float), dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
            #else
            memcpy((void *)&tempbuff[delayLine][0],                              mLateDelays[delayLine] + prevoff, ((sampframes - latereadoff) + 4) * sizeof(float));    // DMA READ
            memcpy((void *)&tempbuff[delayLine][(sampframes - latereadoff) + 4], mLateDelays[delayLine] + 0,                      latereadoff       * sizeof(float));    // DMA READ
            #endif
        }
        else
        {
            #ifdef PLATFORM_PS3_SPU
            cellDmaGet((void *)&tempbuff[delayLine][0], (uint64_t)(mLateDelays[delayLine] + prevoff), (sampframes + 4) * sizeof(float), dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
            #else
            memcpy((void *)&tempbuff[delayLine][0], mLateDelays[delayLine] + prevoff, (sampframes + 4) * sizeof(float));    // DMA READ
            #endif
        }
    }

    #ifdef PLATFORM_PS3_SPU
    cellDmaWaitTagStatusAll(dmawaitmask);
    dmawaitmask = dmacmdtag = 0;   
    #endif


    //////////////////////////////////
    //             READ             //
    //////////////////////////////////

    // mLateDelays (mLateReadPointerB[ch])
    for (ch=0; ch<channels; ch++)
    {
        int latereadB = mLateReadPointerB[ch] + 1;
        int prevoff = ((latereadB - sampframes) - 4) & mLateMask[ch];       
        if (prevoff > latereadB)
        {
            #ifdef PLATFORM_PS3_SPU
            cellDmaGet((void *)&tempbuff3[ch][0],                          (uint64_t)(mLateDelays[ch] + prevoff), ((sampframes - latereadB) + 4) * sizeof(float), dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
            cellDmaGet((void *)&tempbuff3[ch][sampframes - latereadB + 4], (uint64_t)(mLateDelays[ch] + 0),                      latereadB       * sizeof(float), dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
            #else
            memcpy((void *)&tempbuff3[ch][0],                          mLateDelays[ch] + prevoff, ((sampframes - latereadB) + 4) * sizeof(float));  // DMA
            memcpy((void *)&tempbuff3[ch][sampframes - latereadB + 4], mLateDelays[ch] + 0,                      latereadB       * sizeof(float));  // DMA
            #endif
        }
        else
        {
            #ifdef PLATFORM_PS3_SPU
            cellDmaGet((void *)&tempbuff3[ch][0], (uint64_t)(mLateDelays[ch] + prevoff), (sampframes + 4) * sizeof(float), dmacmdtag, TID, RID);
            dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
            #else
            memcpy((void *)&tempbuff3[ch][0], mLateDelays[ch] + prevoff, (sampframes + 4) * sizeof(float));                  // DMA
            #endif           
        }
    }
     
    #ifdef PLATFORM_PS3_SPU
    cellDmaWaitTagStatusAll(dmawaitmask);
    dmawaitmask = dmacmdtag = 0;   
    #endif

    offset = sampframes;
#endif

	// Now start the Big DSP Loop...
	for (i=0; i< sampframes; i++)	// for each sample
	{
#ifdef USETEMPBUFFERS
        offset--;
#endif

		sampframesmi = sampframes - i;
        val = (float)mInBuff[i];
					
		// Room HF low-pass filters
		float roomHF;
		
		if (mRoomHFChanged)
		{
			roomHF = ((mPrevRoomHF * sampframesmi) + (mLatchRoomHF * i)) * invSampframes;
		}
		else
		{
			roomHF = mLatchRoomHF;
		}
		
        /*
        Room LF - 2nd order high pass filter, don't interpolate yet

        if(mRoomLFChanged)
        {
			roomLF = ((mPrevRoomLF * sampframesmi) + (mLatchRoomLF * i)) * invSampframes;
        }
        else
        {
			roomLF = mLatchRoomLF;
        }
        */

		float oneMinusRoomHF = 1.0f - roomHF;
		
		mzRoomHF0 = val*roomHF + mzRoomHF0*oneMinusRoomHF;
		mzRoomHF1 = mzRoomHF0*roomHF + mzRoomHF1*oneMinusRoomHF;
		
        float fout;
        if(mRoomLF != 0.0f)
        {
            fout = mzRoomHF1 * mRoomLFcoeffs.a0 + mzRoomLF0;
            mzRoomLF0  = mzRoomHF1 * mRoomLFcoeffs.a1 + mzRoomLF1 + fout * mRoomLFcoeffs.b1;
            mzRoomLF1  = mzRoomHF1 * mRoomLFcoeffs.a2 + fout * mRoomLFcoeffs.b2;
        }
        else
        {
            fout = mzRoomHF1;
        }

		// Insert Delay here
		mEarlyLateWritePointer = --mEarlyLateWritePointer & mEarlyLateMask;
#ifdef USETEMPBUFFERS
		tempbuff4[offset] = fout;
#else
		mEarlyLateDelay[mEarlyLateWritePointer] = fout;                                    // <<<<<<< WRITE (channel 0)
#endif				

		// ================== Early Reflections ================== 
		
		mEarlyLateReadPointer[0] = --mEarlyLateReadPointer[0] & mEarlyLateMask;
		float	input, output, ERgain;

#ifdef USETEMPBUFFERS
        /*
            As we're writing to 1 tempbuff, and other tempbuffs are reading, update the contents of the other tempbuffs.
        */
        int count;
        for (count = 0; count < kNumEarlyLateDelayTaps; count++)
        {
             int distance;
             
             if (!count)
             {
                distance = (mEarlyLateReadPointer[0] - mEarlyLateWritePointer) & mEarlyLateMask;
             }
             else
             {
                distance = (mEarlyLateReadPointer[count] - 1 - mEarlyLateWritePointer) & mEarlyLateMask;    /* mEarlyLateReadPointer[count] hasnt moved yet. */
             }
            
             if (distance < 256)
             {
                int offset2 = 255 - distance - i;

                if (offset2 >= 0 && offset2 < 256)
                {
                    tempbuff2[count][offset2] = tempbuff4[offset];
                }
             }
        }
#endif
		
		if (mERgainChanged)
		{
			ERgain = ((mPrevERgain * sampframesmi) + (mLatchERgain * i)) * invSampframes;
		}
		else
		{
			ERgain = mLatchERgain;
		}
		
#ifdef USETEMPBUFFERS
		input = tempbuff2[0][offset] * ERgain;
#else
		input = mEarlyLateDelay[mEarlyLateReadPointer[0]] * ERgain;                             // <<<<<<<< READ (channel 1)
#endif

        /*
		if (mEarlyLateChanged[0])	// Crossfade the old and new reads
		{
			mOldEarlyLateReadPointer[0] = --mOldEarlyLateReadPointer[0] & mEarlyLateMask;
			float oldInput;

            #ifdef PLATFORM_PS3_SPU
            
            unsigned int temp = cellDmaGetUint32((uint64_t)&mEarlyLateDelay[mOldEarlyLateReadPointer[0]], 0, 0, 0);
            oldInput          = *((float *)&temp);
            oldInput          = oldInput * ERgain;

            #else

			oldInput = mEarlyLateDelay[mOldEarlyLateReadPointer[0]] * ERgain;                                // <<<<<<<< READ

            #endif

			input = ((oldInput * sampframesmi) + (input * i)) * invSampframes;
		}
        */
      
		// 2 Allpasses in series

		for (delayLine=0; delayLine<kNumAllpassDelays; delayLine++)
		{
			mAllpassWritePointer[delayLine] = --mAllpassWritePointer[delayLine] & mAllpassMask[delayLine];		
			mAllpassReadPointer[delayLine]  = --mAllpassReadPointer[delayLine]  & mAllpassMask[delayLine];
			output = mAllpassDelays[delayLine][mAllpassReadPointer[delayLine]] - input * mAllpassGain;		// feedforward loop			
			mAllpassDelays[delayLine][mAllpassWritePointer[delayLine]] = input + output * mAllpassGain;	    // feedback loop
			input = output;
		}
		
		// Early Delay FIR
		
		eruOut[0] = output;

		mEarlyWritePointer = --mEarlyWritePointer & mEarlyMask;
		mEarlyDelay[mEarlyWritePointer] = output;

		for (delayTap=0; delayTap<kNumEarlyDelayTaps; delayTap++)
		{
			mEarlyReadPointer[delayTap] = --mEarlyReadPointer[delayTap] & mEarlyMask;
			eruOut[delayTap+1] = mEarlyDelay[mEarlyReadPointer[delayTap]];
		}

		// ================== Late Reverb ====================
		
		// This assumes mNumLateReverbDelays = kNumLate_EarlyLateDelayTaps.
		for (delayLine=0; delayLine<mNumLateReverbDelays; delayLine++)
		{
			delayTap = kNumEarly_EarlyLateDelayTaps + delayLine;
			
			mEarlyLateReadPointer[delayTap] = --mEarlyLateReadPointer[delayTap] & mEarlyLateMask;

#ifdef USETEMPBUFFERS
			val = tempbuff2[delayTap][offset];
#else
			val = mEarlyLateDelay[mEarlyLateReadPointer[delayTap]];	                                            // <<<<<<<< READ
#endif
			if (mEarlyLateChanged[delayTap])	// Crossfade the old and new reads
			{
				mOldEarlyLateReadPointer[delayTap] = --mOldEarlyLateReadPointer[delayTap] & mEarlyLateMask;

                #ifdef PLATFORM_PS3_SPU
                
                unsigned int temp = cellDmaGetUint32((uint64_t)&mEarlyLateDelay[mOldEarlyLateReadPointer[delayTap]], 0, 0, 0);
                oldVal            = *((float *)&temp);

                #else

				oldVal = mEarlyLateDelay[mOldEarlyLateReadPointer[delayTap]];                                   // <<<<<<<< READ

                #endif

				val = ((oldVal * sampframesmi) + (val * i)) * invSampframes;
			}

			if (mLRgainChanged)
			{
				float LRgain = ((mPrevLRgain * sampframesmi) + (mLatchLRgain * i)) * invSampframes;
				val *= LRgain;
			}
			else
			{
				val *= mLatchLRgain;
			}

			mLateReadPointer[delayLine] = --mLateReadPointer[delayLine] & mLateMask[delayLine];

			if (mLateChanged[delayLine])	// Crossfade
			{
				mOldLateReadPointer[delayLine] = --mOldLateReadPointer[delayLine] & mLateMask[delayLine];

                #ifdef PLATFORM_PS3_SPU
      
                unsigned int temp = cellDmaGetUint32((uint64_t)&mLateDelays[delayLine][mOldLateReadPointer[delayLine]], 0, 0, 0);
                float latedelays  = *((float *)&temp);

                oldVal = mPrevFeedback[delayLine] * latedelays;

                temp       = cellDmaGetUint32((uint64_t)&mLateDelays[delayLine][mLateReadPointer[delayLine]], 0, 0, 0);
                latedelays = *((float *)&temp);

                float thisVal = mLatchFeedback[delayLine] * latedelays;

                #else

                oldVal = mPrevFeedback[delayLine] * mLateDelays[delayLine][mOldLateReadPointer[delayLine]];
                float thisVal = mLatchFeedback[delayLine] * mLateDelays[delayLine][mLateReadPointer[delayLine]];

                #endif

				val += (((oldVal * sampframesmi) + (thisVal * i)) * invSampframes);
			}
			else
			{

#ifdef USETEMPBUFFERS
				val += (mLatchFeedback[delayLine] * tempbuff[delayLine][offset + 3]);       /* +3 because we dma'ed in offset-3 for alignment. */
#else
				val += (mLatchFeedback[delayLine] * mLateDelays[delayLine][mLateReadPointer[delayLine]]);               // <<<<<<<<< READ
#endif
			}

			// Gain to compensate for one matrix gain, based on the diffusion.
			val *= mDiffusionScale;
			
			// Low-pass filter for HF Decay ratio
			if (mDecayHFChanged[delayLine])
			{
				// Interpolate decayHF
				float decayHF = ((mPrevDecayHF[delayLine] * sampframesmi) + (mLatchDecayHF[delayLine] * i)) * invSampframes;
				float oneMinusDecayHF = 1.0f - decayHF;
				mzDecayHF[delayLine] = val * decayHF + mzDecayHF[delayLine] * oneMinusDecayHF;
			}
			else
			{
				mzDecayHF[delayLine] = val * mLatchDecayHF[delayLine] + mzDecayHF[delayLine] * mLatchOneMinusDecayHF[delayLine];
			}
			
			mLateWritePointer[delayLine] = --mLateWritePointer[delayLine] & mLateMask[delayLine];			
		}   

        #ifdef USESPUINTRINSICS
        vector float  v_hadamard1 = { mHadamard,  -mHadamard,  mHadamard, -mHadamard };
        vector float  v_hadamard2 = { mHadamard,   mHadamard, -mHadamard, -mHadamard };
        vector float  v_hadamard3 = { mHadamard,   mHadamard,  mHadamard,  mHadamard };
        vector float  v_hadamard4 = { -mHadamard, -mHadamard, -mHadamard, -mHadamard };
        vector float *v_matrix    = (vector float *)mMatrix;
        vector float *v_decayhf   = (vector float *)mzDecayHF;

        vector unsigned char v_pattern1 = {4,5,6,7   ,0,1,2,3,     12,13,14,15,  8,9,10,11};
        vector unsigned char v_pattern2 = {8,9,10,11 ,12,13,14,15, 0,1,2,3,      4,5,6,7};
        #endif

        #ifdef USESPUINTRINSICS
        v_matrix[0] = spu_madd(v_hadamard1, spu_shuffle(v_decayhf[0], v_decayhf[0], v_pattern1), v_decayhf[0]);
        v_matrix[1] = spu_madd(v_hadamard1, spu_shuffle(v_decayhf[1], v_decayhf[1], v_pattern1), v_decayhf[1]);
        #else
		mMatrix[0 * kNumLateReverbDelays + 0] = mzDecayHF[0] + mzDecayHF[1] * mHadamard;
		mMatrix[0 * kNumLateReverbDelays + 1] = mzDecayHF[1] - mzDecayHF[0] * mHadamard;
		mMatrix[0 * kNumLateReverbDelays + 2] = mzDecayHF[2] + mzDecayHF[3] * mHadamard;
		mMatrix[0 * kNumLateReverbDelays + 3] = mzDecayHF[3] - mzDecayHF[2] * mHadamard;
		mMatrix[0 * kNumLateReverbDelays + 4] = mzDecayHF[4] + mzDecayHF[5] * mHadamard;
		mMatrix[0 * kNumLateReverbDelays + 5] = mzDecayHF[5] - mzDecayHF[4] * mHadamard;
		mMatrix[0 * kNumLateReverbDelays + 6] = mzDecayHF[6] + mzDecayHF[7] * mHadamard;
		mMatrix[0 * kNumLateReverbDelays + 7] = mzDecayHF[7] - mzDecayHF[6] * mHadamard;
        #endif

        #ifdef USESPUINTRINSICS
        v_matrix[2] = spu_madd(v_hadamard2, spu_shuffle(v_matrix[0], v_matrix[0], v_pattern2), v_matrix[0]);
        v_matrix[3] = spu_madd(v_hadamard2, spu_shuffle(v_matrix[1], v_matrix[1], v_pattern2), v_matrix[1]);
        #else
		mMatrix[1 * kNumLateReverbDelays + 0] = mMatrix[0 * kNumLateReverbDelays + 0] + mMatrix[0 * kNumLateReverbDelays + 2] * mHadamard;
		mMatrix[1 * kNumLateReverbDelays + 1] = mMatrix[0 * kNumLateReverbDelays + 1] + mMatrix[0 * kNumLateReverbDelays + 3] * mHadamard;
		mMatrix[1 * kNumLateReverbDelays + 2] = mMatrix[0 * kNumLateReverbDelays + 2] - mMatrix[0 * kNumLateReverbDelays + 0] * mHadamard;
		mMatrix[1 * kNumLateReverbDelays + 3] = mMatrix[0 * kNumLateReverbDelays + 3] - mMatrix[0 * kNumLateReverbDelays + 1] * mHadamard;
		mMatrix[1 * kNumLateReverbDelays + 4] = mMatrix[0 * kNumLateReverbDelays + 4] + mMatrix[0 * kNumLateReverbDelays + 6] * mHadamard;
		mMatrix[1 * kNumLateReverbDelays + 5] = mMatrix[0 * kNumLateReverbDelays + 5] + mMatrix[0 * kNumLateReverbDelays + 7] * mHadamard;
		mMatrix[1 * kNumLateReverbDelays + 6] = mMatrix[0 * kNumLateReverbDelays + 6] - mMatrix[0 * kNumLateReverbDelays + 4] * mHadamard;
		mMatrix[1 * kNumLateReverbDelays + 7] = mMatrix[0 * kNumLateReverbDelays + 7] - mMatrix[0 * kNumLateReverbDelays + 5] * mHadamard;
        #endif

        #ifdef USESPUINTRINSICS
        v_matrix[4] = spu_madd(v_hadamard3, v_matrix[3], v_matrix[2]);
        v_matrix[5] = spu_madd(v_hadamard4, v_matrix[2], v_matrix[3]);
        #else
		mMatrix[2 * kNumLateReverbDelays + 0] = mMatrix[1 * kNumLateReverbDelays + 0] + mMatrix[1 * kNumLateReverbDelays + 4] * mHadamard;
		mMatrix[2 * kNumLateReverbDelays + 1] = mMatrix[1 * kNumLateReverbDelays + 1] + mMatrix[1 * kNumLateReverbDelays + 5] * mHadamard;
		mMatrix[2 * kNumLateReverbDelays + 2] = mMatrix[1 * kNumLateReverbDelays + 2] + mMatrix[1 * kNumLateReverbDelays + 6] * mHadamard;
		mMatrix[2 * kNumLateReverbDelays + 3] = mMatrix[1 * kNumLateReverbDelays + 3] + mMatrix[1 * kNumLateReverbDelays + 7] * mHadamard;
		mMatrix[2 * kNumLateReverbDelays + 4] = mMatrix[1 * kNumLateReverbDelays + 4] - mMatrix[1 * kNumLateReverbDelays + 0] * mHadamard;
		mMatrix[2 * kNumLateReverbDelays + 5] = mMatrix[1 * kNumLateReverbDelays + 5] - mMatrix[1 * kNumLateReverbDelays + 1] * mHadamard;
		mMatrix[2 * kNumLateReverbDelays + 6] = mMatrix[1 * kNumLateReverbDelays + 6] - mMatrix[1 * kNumLateReverbDelays + 2] * mHadamard;
		mMatrix[2 * kNumLateReverbDelays + 7] = mMatrix[1 * kNumLateReverbDelays + 7] - mMatrix[1 * kNumLateReverbDelays + 3] * mHadamard;
        #endif

		// Write to the lateDelays
#ifdef USETEMPBUFFERS
		tempbuff2[0][offset] = mMatrix[2 * kNumLateReverbDelays + 1];                       // temp2 has been read from, should be ok to write to now (reuse of memory!)
		tempbuff2[1][offset] = mMatrix[2 * kNumLateReverbDelays + 2];
		tempbuff2[2][offset] = mMatrix[2 * kNumLateReverbDelays + 3];
		tempbuff2[3][offset] = mMatrix[2 * kNumLateReverbDelays + 4];
		tempbuff2[4][offset] = mMatrix[2 * kNumLateReverbDelays + 5];
		tempbuff2[5][offset] = mMatrix[2 * kNumLateReverbDelays + 6];
		tempbuff2[6][offset] = mMatrix[2 * kNumLateReverbDelays + 7];
		tempbuff2[7][offset] = mMatrix[2 * kNumLateReverbDelays + 0];

#else
		mLateDelays[0][mLateWritePointer[0]] = mMatrix[2 * kNumLateReverbDelays + 1];       // <<<<<<<<<<< WRITE
		mLateDelays[1][mLateWritePointer[1]] = mMatrix[2 * kNumLateReverbDelays + 2];       // <<<<<<<<<<< WRITE
		mLateDelays[2][mLateWritePointer[2]] = mMatrix[2 * kNumLateReverbDelays + 3];       // <<<<<<<<<<< WRITE
		mLateDelays[3][mLateWritePointer[3]] = mMatrix[2 * kNumLateReverbDelays + 4];       // <<<<<<<<<<< WRITE
		mLateDelays[4][mLateWritePointer[4]] = mMatrix[2 * kNumLateReverbDelays + 5];       // <<<<<<<<<<< WRITE
		mLateDelays[5][mLateWritePointer[5]] = mMatrix[2 * kNumLateReverbDelays + 6];       // <<<<<<<<<<< WRITE
		mLateDelays[6][mLateWritePointer[6]] = mMatrix[2 * kNumLateReverbDelays + 7];       // <<<<<<<<<<< WRITE
		mLateDelays[7][mLateWritePointer[7]] = mMatrix[2 * kNumLateReverbDelays + 0];       // <<<<<<<<<<< WRITE
#endif

#ifdef USETEMPBUFFERS
        /*
            As we're writing to 1 tempbuff, and another tempbuff is reading, update the contents of the other tempbuff.
        */
        {
            int count, distance;

            for (count = 0; count < channels; count++)
            {            
                distance = ((mLateReadPointerB[count] - 1) - mLateWritePointer[count]) & mLateMask[count];
                if (distance < 256)
                {
                    int offset2 = (255 - distance) - i + 3;

                    if (offset2 >= 0 && offset2 < 260)
                    {
                        tempbuff3[count][offset2] = tempbuff2[count][offset];                       
                    }
                }
            }

            for (count = 0; count < 8; count++)
            {
                 distance = (mLateReadPointer[count] - mLateWritePointer[count]) & mLateMask[count];
                 if (distance < 260)
                 {
                    int offset2 = (255 - distance) - i + 3;

                    if (offset2 >= 0 && offset2 < 260)
                    {
                        tempbuff[count][offset2] = tempbuff2[count][offset];
                    }
                }
            }
        }
#endif

		for (ch=0; ch<channels; ch++)		// for each channel
		{
   			if (!((1 << ch) & speakermask))
			{
				outAudio[i*channels+ch] = inAudio[i*channels+ch];
			}
			else
			{		
				float lruSum = 0.0f;				
				float eruSum = 0.0f;
				int nextDelay = ch;

				for (int delay=0; delay<(kNumLateReverbDelays/channels); delay++)
				{
					mLateReadPointerB[nextDelay] = --mLateReadPointerB[nextDelay] & mLateMask[nextDelay];
	
#ifdef USETEMPBUFFERS
					lruSum += tempbuff3[nextDelay][offset + 3];
#else
					lruSum += mLateDelays[nextDelay][mLateReadPointerB[nextDelay]];                            // <<<<<<<<<<<< READ
#endif				
					lruSum = lruSum > 1.0f ? 1.0f : lruSum < -1.0f ? -1.0f : lruSum;    /* Just in case. */

					eruSum += eruOut[nextDelay];
					nextDelay += channels;
				}

	            if (drymix == 0.0f)
                {
				    outAudio[i*channels+ch] = eruSum + lruSum;	
                }
                else
                {
                    outAudio[i*channels+ch] = (inAudio[i*channels+ch] * drymix) + eruSum + lruSum;	
                }  
			}				
						         		            
		}	// end for each channel
    }

#ifdef USETEMPBUFFERS
    
    //////////////////////////////////
    //             WRITE            //
    //////////////////////////////////

    // mEarlyLateDelay
    #ifdef PLATFORM_PS3_SPU
    dmawaitmask = dmacmdtag = 0;   

    cellDmaPut((void *)tempbuff4, (uint64_t)(mEarlyLateDelay + mEarlyLateWritePointer), sampframes * sizeof(float), dmacmdtag, TID, RID);
    dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
    #else   
    memcpy(mEarlyLateDelay + mEarlyLateWritePointer, (void *)tempbuff4, sampframes * sizeof(float));                 // DMA WRITE (should be aligned)    
    #endif

    for (i=0; i < 8; i++)
    {
        #ifdef PLATFORM_PS3_SPU
        cellDmaPut((void *)tempbuff2[i], (uint64_t)&mLateDelays[i][mLateWritePointer[i]], sampframes * sizeof(float), dmacmdtag, TID, RID);
        dmawaitmask |= 1 << dmacmdtag; dmacmdtag++;
        #else
        memcpy(&mLateDelays[i][mLateWritePointer[i]], (void *)tempbuff2[i], sampframes * sizeof(float));                 // DMA WRITE (should be aligned)
        #endif
    }

    #ifdef PLATFORM_PS3_SPU
    cellDmaWaitTagStatusAll(dmawaitmask);
    #endif
#endif

    /*
        Reset back to MRAM address
    */
    mInBuff = inbuffmram;

}	// end DoDSPProcessing


// Copy input into our input buffer. This may be faster than doing it inside the big loop (?).
void ASfxDsp::BlockProcessInput(unsigned int sampframes, int channels, float *inAudio, float rate)
{
	unsigned int	i;
	int		ch;

	if (channels == 1)            // mono   
	{
       SfxDataMove(inAudio, mInBuff, sampframes*sizeof(float));
	}
    else if (channels == 6)
    {
        float *inptr = inAudio;
        float *outptr = mInBuff;

        for (i = 0; i < sampframes / 4; i++)    // for each sample
        {
            outptr[0] = inptr[0]  + inptr[1]  + inptr[2]  + inptr[3]  + inptr[4]  + inptr[5];
            outptr[1] = inptr[6]  + inptr[7]  + inptr[8]  + inptr[9]  + inptr[10] + inptr[11];
            outptr[2] = inptr[12] + inptr[13] + inptr[14] + inptr[15] + inptr[16] + inptr[17];
            outptr[3] = inptr[18] + inptr[19] + inptr[20] + inptr[21] + inptr[22] + inptr[23];
            inptr  += 24;
            outptr += 4;
        }
    }
    else if (channels == 8)
    {
        float *inptr = inAudio;
        float *outptr = mInBuff;

        for (i = 0; i < sampframes / 4; i++)    // for each sample
        {
            outptr[0] = inptr[0]  + inptr[1]  + inptr[2]  + inptr[3]  + inptr[4]  + inptr[5]  + inptr[6]  + inptr[7];
            outptr[1] = inptr[8]  + inptr[9]  + inptr[10] + inptr[11] + inptr[12] + inptr[13] + inptr[14] + inptr[15];
            outptr[2] = inptr[16] + inptr[17] + inptr[18] + inptr[19] + inptr[20] + inptr[21] + inptr[22] + inptr[23];
            outptr[3] = inptr[24] + inptr[25] + inptr[26] + inptr[27] + inptr[28] + inptr[29] + inptr[30] + inptr[31];
            inptr  += 32;
            outptr += 4;

        }
    }
	else 
	{
    	int ch;

    	for (i=0; i<sampframes; i++)    // for each sample
		{
			mInBuff[i] = 0.0f;
			for (ch=0; ch<channels; ++ch)        // for each channel
			{
				mInBuff[i] += inAudio[i*channels+ch];	// *** Would it be more efficient to reverse the loops? ***
			}
           // mInBuff[i] /= (float)channels;	// Don't average them!
		}          
	}
}	// end BlockProcessInput()


#ifndef PLATFORM_PS3_SPU

void ASfxDsp::SetLate_EarlyLateDelayTaps(float refPlusRevDelaySec, float nextLengthSec, float delayRatio, float rate)	
{
    mEarlyLateSec[kNumEarly_EarlyLateDelayTaps] = refPlusRevDelaySec;       // Tap 1 = Ref+Rev delay
    int earlyLateSamples = (int)(refPlusRevDelaySec * rate);       
    if (earlyLateSamples == 0)
    {
        earlyLateSamples++;             // Avoid long wrap-around delay.
    }
    mEarlyLateSamples[kNumEarly_EarlyLateDelayTaps] = earlyLateSamples;
	
	// Set the remaining EarlyLate delay taps (2 - 8)		
	for (int delayTap=kNumEarly_EarlyLateDelayTaps+1; delayTap<kNumEarlyLateDelayTaps; delayTap++)
	{
		mEarlyLateSec[delayTap] = refPlusRevDelaySec + nextLengthSec;
		mEarlyLateSamples[delayTap] = (int)(mEarlyLateSec[delayTap] * rate);
		nextLengthSec *= delayRatio;
	}
}

void ASfxDsp::SetAllpassDelays(float rate)
{
	mAllpassDelayLenSec[0] = kAllpassDelayLenSec0;
	mAllpassDelayLenSec[1] = kAllpassDelayLenSec1;

	for (int delayLine = 0; delayLine<kNumAllpassDelays; delayLine++)
	{
		mAllpassDelayLenSamples[delayLine] = (int)(mAllpassDelayLenSec[delayLine] * rate);
		mAllpassReadPointer[delayLine] = mAllpassDelayLenSamples[delayLine] - 1;
	}
}

void ASfxDsp::SetEarlyDelay(float nextLengthSec, float delayRatio, float rate)
{	
	// Set the early delay taps (0 - 6)
	for (int delayLine=0; delayLine<kNumEarlyDelayTaps; delayLine++)
	{
		mEarlyDelayLenSec[delayLine] = nextLengthSec;
		mEarlyDelayLenSamples[delayLine] = (int)(nextLengthSec * rate);
		nextLengthSec *= delayRatio;

		mEarlyReadPointer[delayLine] = mEarlyDelayLenSamples[delayLine] - 1;
	}
}

void ASfxDsp::SetLateDelays(float nextLengthSec, float delayRatio, float nextLengthBSec, float delayRatioB, float rate)
{
	float	nextLengthSamples;

	float	nextLengthBSamples = nextLengthBSec * rate;
	
	for (int delayLine=0; delayLine<kNumLateReverbDelays; delayLine++)
	{
		// Set main delay line lengths
		mLateDelayLenSec[delayLine] = nextLengthSec;
		nextLengthSamples = nextLengthSec * rate;
		mLateDelayLenSamples[delayLine] = (int)(nextLengthSamples + 0.5f);	
        mLateDelayLenSamples[delayLine] &= ~3;

		nextLengthSec *= delayRatio;
		mLateReadPointer[delayLine] = (mLateDelayLenSamples[delayLine] + mLateWritePointer[delayLine] - 1) 
										& mLateMask[delayLine];
        mLateReadPointer[delayLine] &= ~3;


		// Set delay line lengths for B reads
		mLateDelayLenBSamples[delayLine] = (int)(nextLengthBSamples + 0.5f);	// Short delays to keep outputs from cancelling.
        mLateDelayLenBSamples[delayLine] &= ~3;

		nextLengthBSamples *= delayRatioB;
		mLateReadPointerB[delayLine] = (mLateDelayLenBSamples[delayLine] + mLateWritePointer[delayLine] - 1) 
										& mLateMask[delayLine];
        mLateReadPointerB[delayLine] &= ~3;
	}
}

void ASfxDsp::ZeroWritePointers()
{
	int delayLine;
	
	mEarlyWritePointer = 0;	
	mEarlyLateWritePointer = 0;	
	
	for (delayLine=0; delayLine<kNumAllpassDelays; delayLine++)
	{
		mAllpassWritePointer[delayLine] = 0;
	}
	
	for (delayLine=0; delayLine<kNumLateReverbDelays; delayLine++)
	{
		mLateWritePointer[delayLine] = 0;
	}
}

#endif // PLATFORM_PS3_SPU
