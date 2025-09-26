#include "fmod_types.h"
#include "../../src/fmod_settings.h"

#include "mdct.h"
#include "stack_alloc.h"

#ifdef FMOD_CELT_OPTIMISATIONS_SIMD


#define vmulComplex(rResult, iResult, r1, i1, r2, i2)						\
{																			\
    rResult = __vnmsubfp(i1, i2, __vmulfp(r1, r2)); 						\
    iResult = __vmaddfp(r1, i2, __vmulfp(r2, i1));							\
}

#define vmulComplexInPlace(r1, i1, r2, i2)									\
{																			\
    __vector4 vTemp = __vnmsubfp(i1, i2, __vmulfp(r1, r2));					\
    i1 = __vmaddfp(r1, i2, __vmulfp(r2, i1));								\
    r1 = vTemp;																\
}


// Radix-4 decimation-in-time FFT butterfly.
// This version assumes that all four elements of the butterfly are
// adjacent in a single vector.
//
// Compute the product of the complex input vector and the
// 4-element DFT matrix:
//     | 1  1  1  1 |    | (r1X,i1X) |
//     | 1 -j -1  j |    | (r1Y,i1Y) |
//     | 1 -1  1 -1 |    | (r1Z,i1Z) |
//     | 1  j -1 -j |    | (r1W,i1W) |
//
// This matrix can be decomposed into two simpler ones to reduce the
// number of additions needed. The decomposed matrices look like this:
//     | 1  0  1  0 |    | 1  0  1  0 |
//     | 0  1  0 -j |    | 1  0 -1  0 |
//     | 1  0 -1  0 |    | 0  1  0  1 |
//     | 0  1  0  j |    | 0  1  0 -1 |
//
// Combine as follows:
//          | 1  0  1  0 |   | (r1X,i1X) |         | (r1X + r1Z, i1X + i1Z) |
// Temp   = | 1  0 -1  0 | * | (r1Y,i1Y) |       = | (r1X - r1Z, i1X - i1Z) |
//          | 0  1  0  1 |   | (r1Z,i1Z) |         | (r1Y + r1W, i1Y + i1W) |
//          | 0  1  0 -1 |   | (r1W,i1W) |         | (r1Y - r1W, i1Y - i1W) |
//
//          | 1  0  1  0 |   | (rTempX,iTempX) |   | (rTempX + rTempZ, iTempX + iTempZ) |
// Result = | 0  1  0 -j | * | (rTempY,iTempY) | = | (rTempY + iTempW, iTempY - rTempW) |
//          | 1  0 -1  0 |   | (rTempZ,iTempZ) |   | (rTempX - rTempZ, iTempX - iTempZ) |
//          | 0  1  0  j |   | (rTempW,iTempW) |   | (rTempY - iTempW, iTempY + rTempW) |
static FMOD_INLINE void ButterflyDIT4_1 (__vector4* r1, __vector4* i1)
{
    // sign and permutation constants for radix-4 butterflies
    const static __vector4 vDFT4SignBits1 = { 0.0f, -0.0f,  0.0f, -0.0f };
    const static __vector4 vDFT4SignBits2 = { 0.0f,  0.0f, -0.0f, -0.0f };
    const static __vector4 vDFT4SignBits3 = { 0.0f, -0.0f, -0.0f,  0.0f };
    const static unsigned __declspec(align(16)) viPermute_Z1W2Z1W2[] = { 0x08090a0b, 0x1c1d1e1f, 0x08090a0b, 0x1c1d1e1f };
    __vector4 v4Permute_Z1W2Z1W2 = *(const __vector4*)viPermute_Z1W2Z1W2;


    // calculating Temp
    __vector4 rTemp = __vaddfp( __vpermwi(*r1, VPERMWI_CONST(0, 0, 1, 1)),                           // [r1X| r1X|r1Y| r1Y] +
                              __vxor(__vpermwi(*r1, VPERMWI_CONST(2, 2, 3, 3)), vDFT4SignBits1) ); // [r1Z|-r1Z|r1W|-r1W]
    __vector4 iTemp = __vaddfp( __vpermwi(*i1, VPERMWI_CONST(0, 0, 1, 1)),                           // [i1X| i1X|i1Y| i1Y] +
                              __vxor(__vpermwi(*i1, VPERMWI_CONST(2, 2, 3, 3)), vDFT4SignBits1) ); // [i1Z|-i1Z|i1W|-i1W]

    // calculating Result
    __vector4 rZiWrZiW = __vperm(rTemp, iTemp, v4Permute_Z1W2Z1W2);
    __vector4 iZrWiZrW = __vperm(iTemp, rTemp, v4Permute_Z1W2Z1W2);
    *r1 = __vaddfp( __vpermwi(rTemp, VPERMWI_CONST(0, 1, 0, 1)), // [rTempX| rTempY| rTempX| rTempY] +
               __vxor(rZiWrZiW, vDFT4SignBits2) );          // [rTempZ| iTempW|-rTempZ|-iTempW]
    *i1 = __vaddfp( __vpermwi(iTemp, VPERMWI_CONST(0, 1, 0, 1)), // [iTempX| iTempY| iTempX| iTempY] +
                   __vxor(iZrWiZrW, vDFT4SignBits3) );          // [iTempZ|-rTempW|-iTempZ| rTempW]
}

// Radix-4 decimation-in-time FFT butterfly.
// This version assumes that elements of the butterfly are
// in different vectors, so that each vector in the input
// contains elements from four different butterflies.
// The four separate butterflies are processed in parallel.
//
// The calculations here are the same as the ones in the single-vector
// radix-4 DFT, but instead of being done on a single vector (X,Y,Z,W)
// they are done in parallel on sixteen independent complex values.
// There is no interdependence between the vector elements:
// | 1  0  1  0 |    | (rIn0,iIn0) |               | (rIn0 + rIn2, iIn0 + iIn2) |
// | 1  0 -1  0 | *  | (rIn1,iIn1) |  =   Temp   = | (rIn0 - rIn2, iIn0 - iIn2) |
// | 0  1  0  1 |    | (rIn2,iIn2) |               | (rIn1 + rIn3, iIn1 + iIn3) |
// | 0  1  0 -1 |    | (rIn3,iIn3) |               | (rIn1 - rIn3, iIn1 - iIn3) |
//
//          | 1  0  1  0 |   | (rTemp0,iTemp0) |   | (rTemp0 + rTemp2, iTemp0 + iTemp2) |
// Result = | 0  1  0 -j | * | (rTemp1,iTemp1) | = | (rTemp1 + iTemp3, iTemp1 - rTemp3) |
//          | 1  0 -1  0 |   | (rTemp2,iTemp2) |   | (rTemp0 - rTemp2, iTemp0 - iTemp2) |
//          | 0  1  0  j |   | (rTemp3,iTemp3) |   | (rTemp1 - iTemp3, iTemp1 + rTemp3) |
static FMOD_INLINE void ButterflyDIT4_4 (__vector4* r0,
                                    __vector4* r1,
                                    __vector4* r2,
                                    __vector4* r3,
                                    __vector4* i0,
                                    __vector4* i1,
                                    __vector4* i2,
                                    __vector4* i3,
                                    const __vector4* FMOD_RESTRICT pUnityTableReal,
                                    const __vector4* FMOD_RESTRICT pUnityTableImaginary,
                                    const unsigned uStride, const int fLast)
{

    __vector4 rTemp0, rTemp1, rTemp2, rTemp3, rTemp4, rTemp5, rTemp6, rTemp7;
    __vector4 iTemp0, iTemp1, iTemp2, iTemp3, iTemp4, iTemp5, iTemp6, iTemp7;


    // calculating Temp
    rTemp0 = __vaddfp(*r0, *r2);          iTemp0 = __vaddfp(*i0, *i2);
    rTemp2 = __vaddfp(*r1, *r3);          iTemp2 = __vaddfp(*i1, *i3);
    rTemp1 = __vsubfp(*r0, *r2);          iTemp1 = __vsubfp(*i0, *i2);
    rTemp3 = __vsubfp(*r1, *r3);          iTemp3 = __vsubfp(*i1, *i3);
    rTemp4 = __vaddfp(rTemp0, rTemp2);  iTemp4 = __vaddfp(iTemp0, iTemp2);
    rTemp5 = __vaddfp(rTemp1, iTemp3);  iTemp5 = __vsubfp(iTemp1, rTemp3);
    rTemp6 = __vsubfp(rTemp0, rTemp2);  iTemp6 = __vsubfp(iTemp0, iTemp2);
    rTemp7 = __vsubfp(rTemp1, iTemp3);  iTemp7 = __vaddfp(iTemp1, rTemp3);

    // calculating Result
    // vmulComplex(rTemp0, iTemp0, rTemp0, iTemp0, pUnityTableReal[0], pUnityTableImaginary[0]); // first one is always trivial
    vmulComplexInPlace(rTemp5, iTemp5, pUnityTableReal[uStride], pUnityTableImaginary[uStride]);
    vmulComplexInPlace(rTemp6, iTemp6, pUnityTableReal[uStride*2], pUnityTableImaginary[uStride*2]);
    vmulComplexInPlace(rTemp7, iTemp7, pUnityTableReal[uStride*3], pUnityTableImaginary[uStride*3]);
    if (fLast) {
        ButterflyDIT4_1(&rTemp4, &iTemp4);
        ButterflyDIT4_1(&rTemp5, &iTemp5);
        ButterflyDIT4_1(&rTemp6, &iTemp6);
        ButterflyDIT4_1(&rTemp7, &iTemp7);
    }


    *r0 = rTemp4;    *i0 = iTemp4;
    *r1 = rTemp5;    *i1 = iTemp5;
    *r2 = rTemp6;    *i2 = iTemp6;
    *r3 = rTemp7;    *i3 = iTemp7;
}

////
// DESCRIPTION:
//  4-sample FFT.
//
// PARAMETERS:
//  pReal      - [inout] real components, must have at least uCount elements
//  pImaginary - [inout] imaginary components, must have at least uCount elements
//  uCount     - [in]    number of FFT iterations
//
// RETURN VALUE:
//  void
////
static FMOD_INLINE void FFT4 (__vector4* FMOD_RESTRICT pReal, __vector4* FMOD_RESTRICT pImaginary, const unsigned uCount)
{
	unsigned uIndex;
    for (uIndex=0; uIndex<uCount; ++uIndex) {
        ButterflyDIT4_1(pReal + uIndex, pImaginary + uIndex);
    }
}



  ////
  // DESCRIPTION:
  //  8-sample FFT.
  //
  // PARAMETERS:
  //  pReal      - [inout] real components, must have at least uCount*2 elements
  //  pImaginary - [inout] imaginary components, must have at least uCount*2 elements
  //  uCount     - [in]    number of FFT iterations
  //
  // RETURN VALUE:
  //  void
  ////
static FMOD_INLINE void FFT8 (__vector4* FMOD_RESTRICT pReal, __vector4* FMOD_RESTRICT pImaginary, const unsigned uCount)
{
	unsigned uIndex;
    static __vector4 wr1 = {  1.0f,  0.70710677f,  0.0f, -0.70710677f };
    static __vector4 wi1 = {  0.0f, -0.70710677f, -1.0f, -0.70710677f };
    static __vector4 wr2 = { -1.0f, -0.70710677f,  0.0f,  0.70710677f };
    static __vector4 wi2 = {  0.0f,  0.70710677f,  1.0f,  0.70710677f };


    for (uIndex=0; uIndex<uCount; ++uIndex) {
        __vector4* FMOD_RESTRICT pR = pReal      + uIndex*2;
        __vector4* FMOD_RESTRICT pI = pImaginary + uIndex*2;
        __vector4 r, i;

        __vector4 oddsR  = { pR[0].vector4_f32[1], pR[0].vector4_f32[3], pR[1].vector4_f32[1], pR[1].vector4_f32[3] };
        __vector4 evensR = { pR[0].vector4_f32[0], pR[0].vector4_f32[2], pR[1].vector4_f32[0], pR[1].vector4_f32[2] };
        __vector4 oddsI  = { pI[0].vector4_f32[1], pI[0].vector4_f32[3], pI[1].vector4_f32[1], pI[1].vector4_f32[3]  };
        __vector4 evensI = { pI[0].vector4_f32[0], pI[0].vector4_f32[2], pI[1].vector4_f32[0], pI[1].vector4_f32[2]  };
        ButterflyDIT4_1(&oddsR, &oddsI);
        ButterflyDIT4_1(&evensR, &evensI);

        vmulComplex(r, i, oddsR, oddsI, wr1, wi1);
        pR[0] = __vaddfp(evensR, r);
        pI[0] = __vaddfp(evensI, i);

        vmulComplex(r, i, oddsR, oddsI, wr2, wi2);
        pR[1] = __vaddfp(evensR, r);
        pI[1] = __vaddfp(evensI, i);
    }
}



  ////
  // DESCRIPTION:
  //  16-sample FFT.
  //
  // PARAMETERS:
  //  pReal      - [inout] real components, must have at least uCount*4 elements
  //  pImaginary - [inout] imaginary components, must have at least uCount*4 elements
  //  uCount     - [in]    number of FFT iterations
  //
  // RETURN VALUE:
  //  void
  ////
static FMOD_INLINE void FFT16 (__vector4* FMOD_RESTRICT pReal, __vector4* FMOD_RESTRICT pImaginary, const unsigned uCount)
{
	unsigned uIndex;
    __vector4 aUnityTableReal[4]      = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.92387950f, 0.70710677f, 0.38268343f, 1.0f, 0.70710677f, -4.3711388e-008f, -0.70710677f, 1.0f, 0.38268343f, -0.70710677f, -0.92387950f };
    __vector4 aUnityTableImaginary[4] = { -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.38268343f, -0.70710677f, -0.92387950f, -0.0f, -0.70710677f, -1.0f, -0.70710677f, -0.0f, -0.92387950f, -0.70710677f, 0.38268343f };


    for (uIndex=0; uIndex<uCount; ++uIndex) {
        ButterflyDIT4_4(&pReal[uIndex*4],
                        &pReal[uIndex*4 + 1],
                        &pReal[uIndex*4 + 2],
                        &pReal[uIndex*4 + 3],
                        &pImaginary[uIndex*4],
                        &pImaginary[uIndex*4 + 1],
                        &pImaginary[uIndex*4 + 2],
                        &pImaginary[uIndex*4 + 3],
                        aUnityTableReal,
                        aUnityTableImaginary,
                        1, 1);
    }
}



  ////
  // DESCRIPTION:
  //  2^N-sample FFT.
  //
  // REMARKS:
  //  For FFTs length 16 and below, call FFT16(), FFT8(), or FFT4().
  //
  // PARAMETERS:
  //  pReal       - [inout] real components, must have at least (uLength*uCount)/4 elements
  //  pImaginary  - [inout] imaginary components, must have at least (uLength*uCount)/4 elements
  //  pUnityTable - [in]    unity table, must have at least uLength*uCount elements, see FFTInitializeUnityTable()
  //  uLength     - [in]    FFT length in samples, must be a power of 2 > 16
  //  uCount      - [in]    number of FFT iterations
  //
  // RETURN VALUE:
  //  void
  ////
static void FFT (__vector4* FMOD_RESTRICT pReal, __vector4* FMOD_RESTRICT pImaginary, const __vector4* FMOD_RESTRICT pUnityTable, const unsigned uLength, const unsigned uCount)
{
    const __vector4* FMOD_RESTRICT pUnityTableReal      = pUnityTable;
    const __vector4* FMOD_RESTRICT pUnityTableImaginary = pUnityTable + (uLength>>2);
    const unsigned uTotal              = uCount * uLength;
    const unsigned uTotal_vectors      = uTotal >> 2;
    const unsigned uStage_vectors      = uLength >> 2;
    const unsigned uStage_vectors_mask = uStage_vectors - 1;
    const unsigned uStride        = uLength >> 4; // stride between butterfly elements
    const unsigned uStrideMask    = uStride - 1;
    const unsigned uStride2       = uStride * 2;
    const unsigned uStride3       = uStride * 3;
    const unsigned uStrideInvMask = ~uStrideMask;
	unsigned uIndex;


    for (uIndex=0; uIndex<(uTotal_vectors>>2); ++uIndex) {
        const unsigned n = ((uIndex & uStrideInvMask) << 2) + (uIndex & uStrideMask);
        ButterflyDIT4_4(&pReal[n],
                        &pReal[n + uStride],
                        &pReal[n + uStride2],
                        &pReal[n + uStride3],
                        &pImaginary[n ],
                        &pImaginary[n + uStride],
                        &pImaginary[n + uStride2],
                        &pImaginary[n + uStride3],
                        pUnityTableReal      + (n & uStage_vectors_mask),
                        pUnityTableImaginary + (n & uStage_vectors_mask),
                        uStride, 0);
    }


    if (uLength > 16*4) {
        FFT(pReal, pImaginary, pUnityTable+(uLength>>1), uLength>>2, uCount*4);
    } else if (uLength == 16*4) {
        FFT16(pReal, pImaginary, uCount*4);
    } else if (uLength == 8*4) {
        FFT8(pReal, pImaginary, uCount*4);
    } else if (uLength == 4*4) {
        FFT4(pReal, pImaginary, uCount*4);
    }
}


static void FFTUnswizzle(__vector4* FMOD_RESTRICT pRealOutput, __vector4* FMOD_RESTRICT pImagOutput, const __vector4* FMOD_RESTRICT pRealInput, const __vector4* FMOD_RESTRICT pImagInput, const short* pBitRev, const unsigned uLog2Length)
{
    float*       FMOD_RESTRICT pfRealOutput = (float* FMOD_RESTRICT)pRealOutput;
    const float* FMOD_RESTRICT pfRealInput  = (const float* FMOD_RESTRICT)pRealInput;
    float*       FMOD_RESTRICT pfImagOutput = (float* FMOD_RESTRICT)pImagOutput;
    const float* FMOD_RESTRICT pfImagInput  = (const float* FMOD_RESTRICT)pImagInput;
    const unsigned uLength = (unsigned)(1 << uLog2Length);

	unsigned uIndex;
	for (uIndex=0; uIndex<uLength; ++uIndex) 
	{
		pfRealOutput[pBitRev[uIndex]] = pfRealInput[uIndex];
		pfImagOutput[pBitRev[uIndex]] = pfImagInput[uIndex];
	}
}


  ////
  // DESCRIPTION:
  //  This function applies a 2^N-sample inverse FFT.
  //  Audio is interleaved if multichannel.
  //
  // PARAMETERS:
  //  pReal         - [inout] real components, must have at least (1<<uLog2Length*uChannelCount)/4 elements
  //  pImaginary    - [out]   imaginary components, must have at least (1<<uLog2Length*uChannelCount)/4 elements
  //  pUnityTable   - [in]    unity table, must have at least (1<<uLog2Length) elements, see FFTInitializeUnityTable()
  //  uChannelCount - [in]    number of channels, must be > 0
  //  uLog2Length   - [in]    LOG (base 2) of FFT length in frames, must within [2, 10]
  //
  // RETURN VALUE:
  //  void
  ////
static void IFFT(__vector4* FMOD_RESTRICT pRealIn, __vector4* FMOD_RESTRICT pImaginaryIn, __vector4* FMOD_RESTRICT pRealOut, __vector4* FMOD_RESTRICT pImaginaryOut, const __vector4* FMOD_RESTRICT pUnityTable, const short* pBitRev, const unsigned uLog2Length)
{
	
	__declspec(align(16)) static const unsigned int NEG_BITS[] = {0x80000000, 0x80000000, 0x80000000, 0x80000000};
	const __vector4 neg = *(const __vector4*) NEG_BITS;
    const unsigned uLength = (unsigned)(1 << uLog2Length);
	unsigned u;
	
	
	for (u=0; u< (uLength>>2); u++)
	{
		pImaginaryIn[u] = __vxor(pImaginaryIn[u], neg);
	}

    if (uLength > 16) {
            FFT(pRealIn, pImaginaryIn, pUnityTable, uLength, 1);
    } else if (uLength == 16) {
            FFT16(pRealIn, pImaginaryIn, 1);
    } else if (uLength == 8) {
            FFT8(pRealIn, pImaginaryIn, 1);
    } else if (uLength == 4) {
            FFT4(pRealIn, pImaginaryIn, 1);
    }

	FFTUnswizzle(pRealOut, pImaginaryOut, pRealIn, pImaginaryIn, pBitRev, uLog2Length);
	
	for (u=0; u< (uLength>>2); u++)
	{
		pImaginaryOut[u] = __vxor(pImaginaryOut[u], neg);
	}
}

static const float FMOD_ALIGN16(fft_unitytable256) [640] = 
{
  1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,
  1.0000000,	  0.99969882,	  0.99879545,	  0.99729043,	  0.99518472,	  0.99247956,	  0.98917651,	  0.98527765,	  0.98078525,	  0.97570211,	  0.97003126,	  0.96377605,	  0.95694035,	  0.94952816,	  0.94154406,	  0.93299282,	  0.92387950,	  0.91420972,	  0.90398932,	  0.89322430,	  0.88192123,	  0.87008697,	  0.85772860,	  0.84485358,	  0.83146960,	  0.81758481,	  0.80320752,	  0.78834641,	  0.77301043,	  0.75720882,	  0.74095112,	  0.72424710,	  0.70710677,	  0.68954051,	  0.67155892,	  0.65317279,	  0.63439327,	  0.61523157,	  0.59569931,	  0.57580817,	  0.55557019,	  0.53499764,	  0.51410270,	  0.49289820,	  0.47139665,	  0.44961131,	  0.42755511,	  0.40524128,	  0.38268343,	  0.35989496,	  0.33688983,	  0.31368166,	  0.29028463,	  0.26671275,	  0.24298012,	  0.21910122,	  0.19509023,	  0.17096186,	  0.14673050,	  0.12241063,	 0.098017134,	 0.073564492,	 0.049067650,	 0.024541136,
  1.0000000,	  0.99879545,	  0.99518472,	  0.98917651,	  0.98078525,	  0.97003126,	  0.95694035,	  0.94154406,	  0.92387950,	  0.90398932,	  0.88192123,	  0.85772860,	  0.83146960,	  0.80320752,	  0.77301043,	  0.74095112,	  0.70710677,	  0.67155892,	  0.63439327,	  0.59569931,	  0.55557019,	  0.51410270,	  0.47139665,	  0.42755511,	  0.38268343,	  0.33688983,	  0.29028463,	  0.24298012,	  0.19509023,	  0.14673050,	 0.098017134,	 0.049067650,	 -0.00000000,	-0.049067739,	-0.098017223,	 -0.14673057,	 -0.19509032,	 -0.24298020,	 -0.29028472,	 -0.33688992,	 -0.38268352,	 -0.42755508,	 -0.47139683,	 -0.51410276,	 -0.55557036,	 -0.59569937,	 -0.63439327,	 -0.67155904,	 -0.70710677,	 -0.74095124,	 -0.77301049,	 -0.80320764,	 -0.83146966,	 -0.85772860,	 -0.88192135,	 -0.90398932,	 -0.92387962,	 -0.94154412,	 -0.95694035,	 -0.97003126,	 -0.98078531,	 -0.98917651,	 -0.99518472,	 -0.99879545,
  1.0000000,	  0.99729043,	  0.98917651,	  0.97570211,	  0.95694035,	  0.93299282,	  0.90398932,	  0.87008697,	  0.83146960,	  0.78834641,	  0.74095112,	  0.68954051,	  0.63439327,	  0.57580817,	  0.51410270,	  0.44961131,	  0.38268343,	  0.31368166,	  0.24298012,	  0.17096186,	 0.098017134,	 0.024541136,	-0.049067739,	 -0.12241071,	 -0.19509032,	 -0.26671284,	 -0.33688992,	 -0.40524134,	 -0.47139683,	 -0.53499770,	 -0.59569937,	 -0.65317285,	 -0.70710677,	 -0.75720882,	 -0.80320764,	 -0.84485364,	 -0.88192135,	 -0.91420978,	 -0.94154412,	 -0.96377605,	 -0.98078531,	 -0.99247950,	 -0.99879545,	 -0.99969882,	 -0.99518472,	 -0.98527765,	 -0.97003126,	 -0.94952816,	 -0.92387950,	 -0.89322418,	 -0.85772854,	 -0.81758469,	 -0.77301037,	 -0.72424704,	 -0.67155892,	 -0.61523157,	 -0.55557001,	 -0.49289820,	 -0.42755494,	 -0.35989511,	 -0.29028454,	 -0.21910091,	 -0.14673041,	-0.073564284,
-0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,
-0.00000000,	-0.024541229,	-0.049067676,	-0.073564567,	-0.098017141,	 -0.12241068,	 -0.14673047,	 -0.17096190,	 -0.19509032,	 -0.21910124,	 -0.24298020,	 -0.26671278,	 -0.29028466,	 -0.31368175,	 -0.33688986,	 -0.35989505,	 -0.38268346,	 -0.40524134,	 -0.42755508,	 -0.44961134,	 -0.47139674,	 -0.49289823,	 -0.51410276,	 -0.53499764,	 -0.55557024,	 -0.57580823,	 -0.59569931,	 -0.61523163,	 -0.63439333,	 -0.65317285,	 -0.67155898,	 -0.68954057,	 -0.70710677,	 -0.72424710,	 -0.74095118,	 -0.75720888,	 -0.77301043,	 -0.78834641,	 -0.80320752,	 -0.81758481,	 -0.83146966,	 -0.84485358,	 -0.85772866,	 -0.87008697,	 -0.88192129,	 -0.89322430,	 -0.90398932,	 -0.91420978,	 -0.92387950,	 -0.93299282,	 -0.94154406,	 -0.94952822,	 -0.95694035,	 -0.96377605,	 -0.97003126,	 -0.97570211,	 -0.98078531,	 -0.98527765,	 -0.98917651,	 -0.99247956,	 -0.99518472,	 -0.99729043,	 -0.99879545,	 -0.99969882,
-0.00000000,	-0.049067676,	-0.098017141,	 -0.14673047,	 -0.19509032,	 -0.24298020,	 -0.29028466,	 -0.33688986,	 -0.38268346,	 -0.42755508,	 -0.47139674,	 -0.51410276,	 -0.55557024,	 -0.59569931,	 -0.63439333,	 -0.67155898,	 -0.70710677,	 -0.74095118,	 -0.77301043,	 -0.80320752,	 -0.83146966,	 -0.85772866,	 -0.88192129,	 -0.90398932,	 -0.92387950,	 -0.94154406,	 -0.95694035,	 -0.97003126,	 -0.98078531,	 -0.98917651,	 -0.99518472,	 -0.99879545,	  -1.0000000,	 -0.99879545,	 -0.99518472,	 -0.98917651,	 -0.98078525,	 -0.97003126,	 -0.95694029,	 -0.94154406,	 -0.92387950,	 -0.90398932,	 -0.88192123,	 -0.85772860,	 -0.83146954,	 -0.80320752,	 -0.77301049,	 -0.74095106,	 -0.70710677,	 -0.67155886,	 -0.63439327,	 -0.59569913,	 -0.55557019,	 -0.51410276,	 -0.47139663,	 -0.42755505,	 -0.38268328,	 -0.33688980,	 -0.29028472,	 -0.24298008,	 -0.19509031,	 -0.14673033,	-0.098017097,	-0.049067486,
-0.00000000,	-0.073564567,	 -0.14673047,	 -0.21910124,	 -0.29028466,	 -0.35989505,	 -0.42755508,	 -0.49289823,	 -0.55557024,	 -0.61523163,	 -0.67155898,	 -0.72424710,	 -0.77301043,	 -0.81758481,	 -0.85772866,	 -0.89322430,	 -0.92387950,	 -0.94952822,	 -0.97003126,	 -0.98527765,	 -0.99518472,	 -0.99969882,	 -0.99879545,	 -0.99247950,	 -0.98078525,	 -0.96377605,	 -0.94154406,	 -0.91420972,	 -0.88192123,	 -0.84485352,	 -0.80320752,	 -0.75720882,	 -0.70710677,	 -0.65317285,	 -0.59569913,	 -0.53499746,	 -0.47139663,	 -0.40524122,	 -0.33688980,	 -0.26671273,	 -0.19509031,	 -0.12241070,	-0.049067486,	 0.024541385,	 0.098017268,	  0.17096199,	  0.24298024,	  0.31368178,	  0.38268343,	  0.44961151,	  0.51410288,	  0.57580835,	  0.63439339,	  0.68954062,	  0.74095118,	  0.78834647,	  0.83146977,	  0.87008697,	  0.90398937,	  0.93299276,	  0.95694035,	  0.97570223,	  0.98917651,	  0.99729049,
  1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	   1.0000000,	  0.99518472,	  0.98078525,	  0.95694035,	  0.92387950,	  0.88192123,	  0.83146960,	  0.77301043,	  0.70710677,	  0.63439327,	  0.55557019,	  0.47139665,	  0.38268343,	  0.29028463,	  0.19509023,	 0.098017134,	   1.0000000,	  0.98078525,	  0.92387950,	  0.83146960,	  0.70710677,	  0.55557019,	  0.38268343,	  0.19509023,	 -0.00000000,	 -0.19509032,	 -0.38268352,	 -0.55557036,	 -0.70710677,	 -0.83146966,	 -0.92387962,	 -0.98078531,	   1.0000000,	  0.95694035,	  0.83146960,	  0.63439327,	  0.38268343,	 0.098017134,	 -0.19509032,	 -0.47139683,	 -0.70710677,	 -0.88192135,	 -0.98078531,	 -0.99518472,	 -0.92387950,	 -0.77301037,	 -0.55557001,	 -0.29028454,
-0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	 -0.00000000,	-0.098017141,	 -0.19509032,	 -0.29028466,	 -0.38268346,	 -0.47139674,	 -0.55557024,	 -0.63439333,	 -0.70710677,	 -0.77301043,	 -0.83146966,	 -0.88192129,	 -0.92387950,	 -0.95694035,	 -0.98078531,	 -0.99518472,	 -0.00000000,	 -0.19509032,	 -0.38268346,	 -0.55557024,	 -0.70710677,	 -0.83146966,	 -0.92387950,	 -0.98078531,	  -1.0000000,	 -0.98078525,	 -0.92387950,	 -0.83146954,	 -0.70710677,	 -0.55557019,	 -0.38268328,	 -0.19509031,	 -0.00000000,	 -0.29028466,	 -0.55557024,	 -0.77301043,	 -0.92387950,	 -0.99518472,	 -0.98078525,	 -0.88192123,	 -0.70710677,	 -0.47139663,	 -0.19509031,	 0.098017268,	  0.38268343,	  0.63439339,	  0.83146977,	  0.95694035, 
};


static const unsigned int FMOD_ALIGN16(NEG_BITS) [] = {0x80000000, 0x80000000, 0x80000000, 0x80000000};
static const unsigned int FMOD_ALIGN16(PERM_REAL) [] = {0x00010203, 0x08090A0B, 0x10111213, 0x18191A1B};
static const unsigned int FMOD_ALIGN16(PERM_IMG) [] = {0x04050607, 0x0C0D0E0F, 0x14151617, 0x1C1D1E1F};
static const unsigned int FMOD_ALIGN16(PERM_IMG_REV) [] = {0x0C0D0E0F, 0x04050607, 0x1C1D1E1F, 0x14151617};
static const unsigned int FMOD_ALIGN16(PERM_REV) [] = {0x0C0D0E0F, 0x08090A0B, 0x04050607, 0x00010203};

void clt_mdct_backward(const mdct_lookup *l, float *in, float * FMOD_RESTRICT out, const float * FMOD_RESTRICT window, int overlap, int shift)
{
	int i;
	int N, N2, N4;
	float sine;
	__vector4 vsine, neg, perm_real, perm_img, perm_rev, perm_img_rev;
	VARDECL(float, f);
	VARDECL(float, f2);
	SAVE_STACK;
	N = l->n;
	N >>= shift;
	N2 = N>>1;
	N4 = N>>2;
	ALLOC(f, N2, float);
	ALLOC(f2, N2, float);

	sine = (float)2*FMOD_PI*(.125f)/N;
	vsine.x = sine;
	vsine = __vspltw(vsine, 0);
	neg = *((__vector4*) NEG_BITS);
	perm_real = *((__vector4*) PERM_REAL);
	perm_img = *((__vector4*) PERM_IMG);
	perm_rev = *((__vector4*) PERM_REV);
	perm_img_rev = *((__vector4*) PERM_IMG_REV);

	/* Pre-rotate */
	{	   
		/* Temp pointers to make it really clear to the compiler what we're doing */
		const float * FMOD_RESTRICT xp1 = in;
		const float * FMOD_RESTRICT xp2 = in+N2-1;
		float * FMOD_RESTRICT yp = f;
		const float *t = &l->trig[0];

		for(i=0;i<N4;i+=4) 
		{
			__vector4 yr, yi, tf, tb, outr, outi, lo, hi, x1, x2;
			tf =  __lvx(t,i*4);

			// NOTE: backwards access can't be aligned unless we duplicate the source array
			tb = __loadunalignedvector(t + (N4-i-3)); 
			tb = __vperm(tb, tb, perm_rev);

			x1 = __vperm(__lvx(xp1, 0), __lvx(xp1, 16), perm_real);
			x2 = __vperm(__lvx(xp2, -12), __lvx(xp2, -28), perm_img_rev);

			// TODO: madd & nmsub
			yr = __vsubfp(__vmulfp(x1, tb), __vmulfp(x2, tf));
			yi = __vsubfp(__vxor(neg, __vmulfp(x2, tb)), __vmulfp(x1, tf));

			outr = __vnmsubfp (yi, vsine, yr);
			outi = __vmaddfp(yr, vsine, yi);

			lo = __vmrghw(outr, outi);
			hi = __vmrglw(outr, outi);

			__stvx(outr, yp, 0);
			__stvx(outi, yp, N4*4);

			yp+=4;
			xp1+=8;
			xp2-=8;
		}
	}

	IFFT((__vector4*)f, (__vector4*)(f + N4),(__vector4*)f2, (__vector4*)(f2 + N4), (const __vector4*)fft_unitytable256, l->kfft[0]->bitrev, 8);

	/* Post-rotate */

	{
		float * FMOD_RESTRICT fp = f;
		float * FMOD_RESTRICT fp2 = f2;
		const float *t = &l->trig[0];

		for(i=0;i<N4;i+=4)
		{
			__vector4 lo, hi, re, im, yr, yi, tf, tb;

			tf = __lvx(t, i*4);
			tb = __loadunalignedvector(t + (N4-i-3));
			tb = __vperm(tb, tb, perm_rev);

			re = __lvx(fp2, 0);
			im = __lvx(fp2, N4*4);

			yr = __vsubfp(__vmulfp(re, tf), __vmulfp(im, tb));
			yi = __vaddfp(__vmulfp(im, tf), __vmulfp(re, tb));

			re = __vsubfp(yr, __vmulfp(yi, vsine));
			im = __vaddfp(yi, __vmulfp(yr, vsine));

			lo = __vmrghw(re, im);
			hi = __vmrglw(re, im);
			__stvx(lo, fp, 0);
			__stvx(hi, fp, 16);
			fp +=8;
			fp2 +=4;
		}
	}

	/* De-shuffle the components for the middle of the window only */
	{
		const float * FMOD_RESTRICT fp1 = f;
		const float * FMOD_RESTRICT fp2 = f+N2-1;
		float * FMOD_RESTRICT yp = f2;
		for(i = 0; i < N4; i+=4)
		{
			__vector4 lo, hi, re, im;
			re = __vperm(__lvx(fp1, 0), __lvx(fp1, 16), perm_real);
			im = __vperm(__lvx(fp2, -12), __lvx(fp2, -28),perm_img_rev);

			re = __vxor(neg, re);

			lo = __vmrghw(re, im);
			hi = __vmrglw(re, im);
			__stvx(lo, yp, 0);
			__stvx(hi, yp, 16);

			yp += 8;
			fp1 += 8;
			fp2 -= 8;
		}
	}
	out -= (N2-overlap)>>1;

	/* Mirror on both sides for TDAC */
	{
		float * FMOD_RESTRICT fp1 = f2+N4-1;
		float * FMOD_RESTRICT xp1 = out+N2-1;
		float * FMOD_RESTRICT yp1 = out+N4-overlap/2;
		const float * FMOD_RESTRICT wp1 = window;
		const float * FMOD_RESTRICT wp2 = window+overlap-1;

		for(i = 0; i< N4-overlap/2; i+=4)
		{
			__vector4 val;
			val = __lvx(fp1, -12);
			__stvx(val, xp1, -12);
			xp1-=4;
			fp1-=4;
		}

		for(; i < N4; i+=4)
		{
			__vector4 f1f, f1b, y1, x1, w1, w2;
			f1b = __lvx(fp1, -12);
			f1f = __vperm(f1b, f1b, perm_rev);

			y1 = __lvx(yp1, 0);
			x1 = __lvx(xp1, -12);
			w1 = __lvx(wp1, 0);
			w2 = __lvx(wp2, -12);

			y1 = __vsubfp(y1, __vmulfp(w1, f1f));
			x1 = __vaddfp(x1, __vmulfp(w2, f1b));

			__stvx(y1, yp1, 0);
			__stvx(x1, xp1, -12);

			yp1+=4;
			xp1-=4;
			fp1-=4;
			wp1+=4;
			wp2-=4;
		}
	}
	{
		float * FMOD_RESTRICT fp2 = f2+N4;
		float * FMOD_RESTRICT xp2 = out+N2;
		float * FMOD_RESTRICT yp2 = out+N-1-(N4-overlap/2);
		const float * FMOD_RESTRICT wp1 = window;
		const float * FMOD_RESTRICT wp2 = window+overlap-1;

		for(i = 0; i< N4-overlap/2; i+=4)
		{
			__vector4 val;
			val = __lvx(fp2, 0);
			__stvx(val, xp2, 0);
			xp2+=4;
			fp2+=4;
		}


		for(; i < N4; i+=4)
		{
			__vector4 f2f, f2b, y2, x2, w1, w2;
			f2f = __lvx(fp2, 0);
			f2b = __vperm(f2f, f2f, perm_rev);

			w1 = __lvx(wp1, 0);
			w2 = __lvx(wp2, -3);
			w1 = __vperm(w1, w1, perm_rev);
			w2 = __vperm(w2, w2, perm_rev);


			y2 = __vmulfp(w1, f2b);
			x2 = __vmulfp(w2, f2f);

			__stvx(y2, yp2, -3);
			__stvx(x2, xp2, 0);

			yp2-=4;
			xp2+=4;
			fp2+=4;
			wp1+=4;
			wp2-=4;
		}
	}

	RESTORE_STACK;
}

#endif // #ifdef FMOD_CELT_OPTIMISATIONS_SIMD