#include "fmod_types.h"
#include "../../src/fmod_settings.h"

#include "mdct.h"
#include "stack_alloc.h"

#include "_kiss_fft_guts.h"

#ifdef FMOD_CELT_OPTIMISATIONS_SIMD


#define vmulComplex(rResult, iResult, r1, i1, r2, i2)			\
{																\
    rResult = si_fnms(i1, i2, si_fm(r1, r2)); 					\
    iResult = si_fma(r1, i2, si_fm(r2, i1));					\
}

#define vmulComplexInPlace(r1, i1, r2, i2)						\
{																\
    qword vTemp = si_fnms(i1, i2, si_fm(r1, r2));				\
    i1 = si_fma(r1, i2, si_fm(r2, i1));							\
    r1 = vTemp;													\
}

// sign and permutation constants for radix-4 butterflies
static const vec_float4 vDFT4SignBits1 = { 0.0f, -0.0f,  0.0f, -0.0f };
static const vec_float4 vDFT4SignBits2 = { 0.0f,  0.0f, -0.0f, -0.0f };
static const vec_float4 vDFT4SignBits3 = { 0.0f, -0.0f, -0.0f,  0.0f };
static const vec_uint4 vPermute_Z1W2Z1W2 = { 0x08090a0b, 0x1c1d1e1f, 0x08090a0b, 0x1c1d1e1f };
static const vec_uint4 vPermute_XXYY = { 0x00010203, 0x00010203, 0x04050607, 0x04050607 };
static const vec_uint4 vPermute_XYXY = { 0x00010203, 0x04050607, 0x00010203, 0x04050607 };
static const vec_uint4 vPermute_ZZWW = { 0x08090A0B, 0x08090A0B, 0x0C0D0E0F, 0x0C0D0E0F };

static FMOD_INLINE void ButterflyDIT4_1 (qword* r1, qword* i1)
{
    // calculating Temp
    qword rTemp = si_fa( si_shufb(*r1, *r1, (qword)vPermute_XXYY),                           // [r1X| r1X|r1Y| r1Y] +
                              si_xor(si_shufb(*r1, *r1, (qword)vPermute_ZZWW), (qword)vDFT4SignBits1) ); // [r1Z|-r1Z|r1W|-r1W]
    qword iTemp = si_fa( si_shufb(*i1, *i1, (qword)vPermute_XXYY),                           // [i1X| i1X|i1Y| i1Y] +
                              si_xor(si_shufb(*i1, *i1, (qword)vPermute_ZZWW), (qword)vDFT4SignBits1) ); // [i1Z|-i1Z|i1W|-i1W]

    // calculating Result
    qword rZiWrZiW = si_shufb(rTemp, iTemp, (qword) vPermute_Z1W2Z1W2);
    qword iZrWiZrW = si_shufb(iTemp, rTemp, (qword) vPermute_Z1W2Z1W2);
    *r1 = si_fa( si_shufb(rTemp, rTemp, (qword) vPermute_XYXY), // [rTempX| rTempY| rTempX| rTempY] +
               si_xor(rZiWrZiW, (qword)vDFT4SignBits2) );          // [rTempZ| iTempW|-rTempZ|-iTempW]
    *i1 = si_fa( si_shufb(iTemp, iTemp, (qword) vPermute_XYXY), // [iTempX| iTempY| iTempX| iTempY] +
                   si_xor(iZrWiZrW, (qword)vDFT4SignBits3) );          // [iTempZ|-rTempW|-iTempZ| rTempW]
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
static FMOD_INLINE void ButterflyDIT4_4 (qword* r0,
                                    qword* r1,
                                    qword* r2,
                                    qword* r3,
                                    qword* i0,
                                    qword* i1,
                                    qword* i2,
                                    qword* i3,
                                    const qword* FMOD_RESTRICT pUnityTableReal,
                                    const qword* FMOD_RESTRICT pUnityTableImaginary,
                                    const unsigned uStride, const int fLast)
{

    qword rTemp0, rTemp1, rTemp2, rTemp3, rTemp4, rTemp5, rTemp6, rTemp7;
    qword iTemp0, iTemp1, iTemp2, iTemp3, iTemp4, iTemp5, iTemp6, iTemp7;


    // calculating Temp
    rTemp0 = si_fa(*r0, *r2);          iTemp0 = si_fa(*i0, *i2);
    rTemp2 = si_fa(*r1, *r3);          iTemp2 = si_fa(*i1, *i3);
    rTemp1 = si_fs(*r0, *r2);          iTemp1 = si_fs(*i0, *i2);
    rTemp3 = si_fs(*r1, *r3);          iTemp3 = si_fs(*i1, *i3);
    rTemp4 = si_fa(rTemp0, rTemp2);  iTemp4 = si_fa(iTemp0, iTemp2);
    rTemp5 = si_fa(rTemp1, iTemp3);  iTemp5 = si_fs(iTemp1, rTemp3);
    rTemp6 = si_fs(rTemp0, rTemp2);  iTemp6 = si_fs(iTemp0, iTemp2);
    rTemp7 = si_fs(rTemp1, iTemp3);  iTemp7 = si_fa(iTemp1, rTemp3);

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
static FMOD_INLINE void FFT4 (qword* FMOD_RESTRICT pReal, qword* FMOD_RESTRICT pImaginary, const unsigned uCount)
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
static const vec_float4 wr1 = {  1.0f,  0.70710677f,  0.0f, -0.70710677f };
static const vec_float4 wi1 = {  0.0f, -0.70710677f, -1.0f, -0.70710677f };
static const vec_float4 wr2 = { -1.0f, -0.70710677f,  0.0f,  0.70710677f };
static const vec_float4 wi2 = {  0.0f,  0.70710677f,  1.0f,  0.70710677f };
static const qword MERGE_ODD = { 0x04, 0x05, 0x06, 0x07, 0x0C, 0x0D, 0x0E, 0x0F, 0x14, 0x15, 0x16, 0x17, 0x1C, 0x1D, 0x1E, 0x1F };
static const qword MERGE_EVEN = { 0x00, 0x01, 0x02, 0x03, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1A, 0x1B };

static FMOD_INLINE void FFT8 (qword* FMOD_RESTRICT pReal, qword* FMOD_RESTRICT pImaginary, const unsigned uCount)
{
	unsigned uIndex;

    for (uIndex=0; uIndex<uCount; ++uIndex) {
        qword* FMOD_RESTRICT pR = pReal      + uIndex*2;
        qword* FMOD_RESTRICT pI = pImaginary + uIndex*2;
        qword r, i;

        qword oddsR  = si_shufb(pR[0], pR[1], MERGE_ODD);
        qword evensR = si_shufb(pR[0], pR[1], MERGE_EVEN);
        qword oddsI  = si_shufb(pI[0], pI[1], MERGE_ODD);
        qword evensI = si_shufb(pI[0], pI[1], MERGE_EVEN);;

        ButterflyDIT4_1(&oddsR, &oddsI);
        ButterflyDIT4_1(&evensR, &evensI);

        vmulComplex(r, i, oddsR, oddsI, (qword)wr1, (qword)wi1);
        pR[0] = si_fa(evensR, r);
        pI[0] = si_fa(evensI, i);

        vmulComplex(r, i, oddsR, oddsI, (qword)wr2, (qword)wi2);
        pR[1] = si_fa(evensR, r);
        pI[1] = si_fa(evensI, i);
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
static FMOD_INLINE void FFT16 (qword* FMOD_RESTRICT pReal, qword* FMOD_RESTRICT pImaginary, const unsigned uCount)
{
	unsigned uIndex;
    qword aUnityTableReal[4]      = { (qword)(vec_float4)(1.0f, 1.0f, 1.0f, 1.0f), (qword)(vec_float4)(1.0f, 0.92387950f, 0.70710677f, 0.38268343f), (qword)(vec_float4)(1.0f, 0.70710677f, -4.3711388e-008f, -0.70710677f), (qword)(vec_float4)(1.0f, 0.38268343f, -0.70710677f, -0.92387950f) };
    qword aUnityTableImaginary[4] = { (qword)(vec_float4)(-0.0f, -0.0f, -0.0f, -0.0f), (qword)(vec_float4)(-0.0f, -0.38268343f, -0.70710677f, -0.92387950f), (qword)(vec_float4)(-0.0f, -0.70710677f, -1.0f, -0.70710677f), (qword)(vec_float4)(-0.0f, -0.92387950f, -0.70710677f, 0.38268343f) };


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
static void FFT (qword* FMOD_RESTRICT pReal, qword* FMOD_RESTRICT pImaginary, const qword* FMOD_RESTRICT pUnityTable, const unsigned uLength, const unsigned uCount)
{
    const qword* FMOD_RESTRICT pUnityTableReal      = pUnityTable;
    const qword* FMOD_RESTRICT pUnityTableImaginary = pUnityTable + (uLength>>2);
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


static void FFTUnswizzle(qword* FMOD_RESTRICT pRealOutput, qword* FMOD_RESTRICT pImagOutput, const qword* FMOD_RESTRICT pRealInput, const qword* FMOD_RESTRICT pImagInput, const short* pBitRev, const unsigned uLog2Length)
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
void IFFT(qword* FMOD_RESTRICT pRealIn, qword* FMOD_RESTRICT pImaginaryIn, qword* FMOD_RESTRICT pRealOut, qword* FMOD_RESTRICT pImaginaryOut, const qword* FMOD_RESTRICT pUnityTable, const short* pBitRev, const unsigned uLog2Length)
{
	
	static const unsigned int NEG_BITS[] = {0x80000000, 0x80000000, 0x80000000, 0x80000000};
	const qword neg = *(const qword*) NEG_BITS;
    const unsigned uLength = (unsigned)(1 << uLog2Length);
	unsigned u;
	
	
	for (u=0; u< (uLength>>2); u++)
	{
		pImaginaryIn[u] = si_xor(pImaginaryIn[u], neg);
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
		pImaginaryOut[u] = si_xor(pImaginaryOut[u], neg);
	}
}

static const float FMOD_ALIGN16(fft_unitytable256[640]) = 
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


static const unsigned int FMOD_ALIGN16(NEG_BITS[]) = {0x80000000, 0x80000000, 0x80000000, 0x80000000};
static const unsigned int FMOD_ALIGN16(PERM_REAL[]) = {0x00010203, 0x08090A0B, 0x10111213, 0x18191A1B};
static const unsigned int FMOD_ALIGN16(PERM_IMG[]) = {0x04050607, 0x0C0D0E0F, 0x14151617, 0x1C1D1E1F};
static const unsigned int FMOD_ALIGN16(PERM_IMG_REV[]) = {0x0C0D0E0F, 0x04050607, 0x1C1D1E1F, 0x14151617};
static const unsigned int FMOD_ALIGN16(PERM_REV[]) = {0x0C0D0E0F, 0x08090A0B, 0x04050607, 0x00010203};

static const vec_uint4 MERGE_LO = { 0x00010203, 0x10111213, 0x04050607, 0x14151617 };
static const vec_uint4 MERGE_HI = { 0x08090A0B, 0x18191A1B, 0x0C0D0E0F, 0x1C1D1E1F };

static FMOD_INLINE qword loadunaligned(const void FMOD_RESTRICT * ptr)
{
	qword lo, hi, mask, addr, offset;

	addr = si_from_ptr(ptr);
	offset = si_andi(addr, 0xF);
	lo = si_lqd(addr, 0);
	hi = si_lqd(addr, 16);

	lo = si_shlqby(lo, offset);
	hi = si_rotqmby(hi, si_ai(offset, -16));

	return si_or(lo, hi);
	
}

void clt_mdct_backward(const mdct_lookup *l, float *in, float * FMOD_RESTRICT out, const float * FMOD_RESTRICT window, int overlap, int shift)
{
	int i;
	int N, N2, N4;
	float sine;
	qword vsine, neg, perm_real, perm_img, perm_rev, perm_img_rev;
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
	vsine = si_from_float(sine);
	vsine = si_shufb(vsine, vsine, si_ila(0x10203));
	neg = *((qword*) NEG_BITS);
	perm_real = *((qword*) PERM_REAL);
	perm_img = *((qword*) PERM_IMG);
	perm_rev = *((qword*) PERM_REV);
	perm_img_rev = *((qword*) PERM_IMG_REV);

	/* Pre-rotate */
	{	   
		const qword * FMOD_RESTRICT xp1 = (qword*)in;
		const qword * FMOD_RESTRICT xp2 = (qword*)(in+N2-4);
		qword * FMOD_RESTRICT yrp = (qword*)f;
		qword * FMOD_RESTRICT yip = (qword*)(f+N4);
		const float *t = &l->trig[0];

		for(i=0;i<N4/4;i++) 
		{
			qword yr, yi, tf, tb, outr, outi, lo, hi, x1, x2;
			tf = ((qword*)t)[i];

			// NOTE: backwards access can't be aligned unless we duplicate the source array
			tb = loadunaligned(t + (N4-i*4-3)); 
			tb = si_shufb(tb, tb, perm_rev);

			x1 = si_shufb(xp1[0], xp1[1], perm_real);
			x2 = si_shufb(xp2[0], xp2[-1], perm_img_rev);

			// TODO: madd & nmsub
			yr = si_fs(si_fm(x1, tb), si_fm(x2, tf));
			yi = si_fs(si_xor(neg, si_fm(x2, tb)), si_fm(x1, tf));

			outr = si_fnms (yi, vsine, yr);
			outi = si_fma(yr, vsine, yi);

			*yrp = outr;
			*yip = outi;

			yrp++;
			yip++;
			xp1+=2;
			xp2-=2;
		}
	}

	IFFT((qword*)f, (qword*)(f + N4),(qword*)f2, (qword*)(f2 + N4), (const qword*)fft_unitytable256, l->kfft[0]->bitrev, 8);

	/* Post-rotate */

	{
		qword * FMOD_RESTRICT fp = (qword*)f;
		qword * FMOD_RESTRICT frp2 = (qword*)f2;
		qword * FMOD_RESTRICT fip2 = (qword*)(f2+N4);
		const float *t =  &l->trig[0];

		for(i=0;i<N4/4;i++)
		{
			qword lo, hi, re, im, yr, yi, tf, tb;

			tf = ((qword*)t)[i];
			tb = loadunaligned(t + (N4-(i*4)-3));
			tb = si_shufb(tb, tb, perm_rev);

			re = *frp2;
			im = *fip2;

			yr = si_fs(si_fm(re, tf), si_fm(im, tb));
			yi = si_fa(si_fm(im, tf), si_fm(re, tb));

			re = si_fs(yr, si_fm(yi, vsine));
			im = si_fa(yi, si_fm(yr, vsine));

			lo = si_shufb(re, im, (qword)MERGE_LO);
			hi = si_shufb(re, im, (qword)MERGE_HI);
			fp[0] = lo;
			fp[1] = hi;

			fp +=2;
			fip2++;
			frp2++;
		}
	}

	/* De-shuffle the components for the middle of the window only */
	{
		const qword * FMOD_RESTRICT fp1 = (qword*)f;
		const qword * FMOD_RESTRICT fp2 = (qword*)(f+N2-4);
		qword * FMOD_RESTRICT yp = (qword*)f2;
		for(i = 0; i < N4/4; i++)
		{
			qword lo, hi, re, im;
			re = si_shufb(fp1[0], fp1[1], perm_real);
			im = si_shufb(fp2[0], fp2[-1], perm_img_rev);

			re = si_xor(neg, re);

			lo = si_shufb(re, im, (qword)MERGE_LO);
			hi = si_shufb(re, im, (qword)MERGE_HI);
			yp[0] =  lo;
			yp[1] = hi;

			yp += 2;
			fp1 += 2;
			fp2 -= 2;
		}
	}
	out -= (N2-overlap)>>1;

	/* Mirror on both sides for TDAC */
	{
		qword * FMOD_RESTRICT fp1 = (qword*)(f2+N4-4);
		qword * FMOD_RESTRICT xp1 = (qword*)(out+N2-4);
		qword * FMOD_RESTRICT yp1 = (qword*)(out+N4-overlap/2);
		const qword * FMOD_RESTRICT wp1 = (qword*) window;
		const qword * FMOD_RESTRICT wp2 = (qword*)(window+overlap-4);

		for(i = 0; i< N4-overlap/2; i+=4)
		{
			qword val;
			val = *fp1;
			*xp1 = val;
			xp1--;
			fp1--;
		}

		for(; i < N4; i+=4)
		{
			qword f1f, f1b, y1, x1, w1, w2;
			f1b = *fp1;
			f1f = si_shufb(f1b, f1b, perm_rev);

			y1 = *yp1;
			x1 = *xp1;
			w1 = *wp1;
			w2 = *wp2;

			y1 = si_fs(y1, si_fm(w1, f1f));
			x1 = si_fa(x1, si_fm(w2, f1b));

			*yp1 = y1;
			*xp1 = x1;

			yp1++;
			xp1--;
			fp1--;
			wp1++;
			wp2--;
		}
	}
	{
		qword * FMOD_RESTRICT fp2 = (qword*)(f2+N4);
		qword * FMOD_RESTRICT xp2 = (qword*)(out+N2);
		qword * FMOD_RESTRICT yp2 = (qword*)(out+N-4-(N4-overlap/2));
		const qword * FMOD_RESTRICT wp1 = (qword*)window;
		const qword * FMOD_RESTRICT wp2 = (qword*)(window+overlap-4);

		for(i = 0; i< N4-overlap/2; i+=4)
		{
			qword val;
			val = *fp2;
			*xp2 = val;
			xp2++;
			fp2++;
		}


		for(; i < N4; i+=4)
		{
			qword f2f, f2b, y2, x2, w1, w2;
			f2f = *fp2;
			f2b = si_shufb(f2f, f2f, perm_rev);

			w1 = *wp1;
			w2 = *wp2;
			w1 = si_shufb(w1, w1, perm_rev);
			w2 = si_shufb(w2, w2, perm_rev);


			y2 = si_fm(w1, f2b);
			x2 = si_fm(w2, f2f);

			*yp2 = y2;
			*xp2 = x2;

			yp2--;
			xp2++;
			fp2++;
			wp1++;
			wp2--;
		}
	}

	RESTORE_STACK;
}
#endif // #ifdef FMOD_CELT_OPTIMISATIONS_SIMD