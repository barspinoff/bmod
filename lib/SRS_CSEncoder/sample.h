/*
 *	NAME
 *		sample.h
 *
 *	DESCRIPTION
 *		Define the type and word length for audio samples.
 *
 *	COPYRIGHT
 *		Copyright 2003 SRS Labs, Inc.  All rights reserved.
 *
 *		SRS Labs, Inc. may have patents, patent applications, or other
 *		intellectual property rights covering subject matter in this document.
 *		This software may only be used and/or reproduced under license
 *		from SRS Labs, Inc.  Any full or partial reproduction of this
 *		software source code shall retain this notice.
 */


#ifndef SAMPLE_H
#define SAMPLE_H


/******  Boolean definitions  ******/

/* Get a consistent definition for TRUE and FALSE */
#undef FALSE
#undef TRUE
#define	FALSE					0
#define	TRUE					(!FALSE)

/* This type only needs to store one of two possible values:  TRUE or FALSE */
typedef int Bool;


/* These can be defined as nothing or as a compiler keyword, as appropriate */
#define	Inline
#define	Register				register


/******  Conditional compile definitions for predefined configurations  ******/


/* Primary configuation settings */

/* Bits of resolution (word size) for internal processing */
/*
 *	For floating point, use the apparent number of bits in the mantissa (for
 *	32-bit IEEE-754 floats, this is 24 bits; for 64-bit IEEE floats, this is
 *	53 bits, and for 80-bit IEEE floats, this is 65 bits.
 */
/* Best audio quality is achieved with word lengths of at least 20 bits */
#define kSampleBits				24
/* Define exactly one of the following two symbols to be TRUE */
/* Internal processing is fixed point */
#define	qFixed					FALSE
/* Internal processing is floating point */
#define	qFloat					TRUE

/* Resolution of audio input */
#define kInputSampleBits		16
/* Define exactly one of the following two symbols to be TRUE */
/* Input is fixed point */
#define qInputFixed				TRUE
/* Input is floating point */
#define qInputFloat				FALSE

/* Resolution of audio output */
#define kOutputSampleBits		16
/* Define exactly one of the following two symbols to be TRUE */
/* Output is fixed point */
#define qOutputFixed			TRUE
/* Output is floating point */
#define qOutputFloat			FALSE


/* Secondary configuation settings */

/*
 *	Review the following type definitions (typedefs) to ensure that
 *	the C types (short, long, etc.) for the compiler being used are
 *	consistent with the bit resolution shown.  For fixed point, the
 *	SampleAccumulator should have at least (2 * kSampleBits) bits.
 */

#if (qFixed)

/* Fixed point */
#if ((kSampleBits) <= 16)
typedef short Sample;
typedef long SampleAccumulator;
#else
typedef long Sample;
typedef __int64 SampleAccumulator;
#endif

#else

/* Floating point */
#if   ((kSampleBits) <= 24)
typedef float Sample;
#elif ((kSampleBits) <= 53)
typedef double Sample;
#else
typedef long double Sample;
#endif
typedef Sample SampleAccumulator;

#endif


#if (qInputFixed)

/* Fixed point */
#if   ((kInputSampleBits) <= 16)
typedef short SampleInput;
#elif ((kInputSampleBits) <= 32)
typedef long SampleInput;
#else
typedef __int64 SampleInput;
#endif

#else

/* Floating point */
#if   ((kInputSampleBits) <= 24)
typedef float SampleInput;
#elif ((kInputSampleBits) <= 53)
typedef double SampleInput;
#else
typedef long double SampleInput;
#endif

#endif


#if (qOutputFixed)

/* Fixed point */
#if   ((kOutputSampleBits) <= 16)
typedef short SampleOutput;
#elif ((kOutputSampleBits) <= 32)
typedef long SampleOutput;
#else
typedef __int64 SampleOutput;
#endif

#else

/* Floating point */
#if   ((kOutputSampleBits) <= 24)
typedef float SampleOutput;
#elif ((kOutputSampleBits) <= 53)
typedef double SampleOutput;
#else
typedef long double SampleOutput;
#endif

#endif


/******  Data structure to hold the audio samples for one sample period  ******/

/* Number of channels for various formats */
typedef enum
{
	kMono = 1,
	kStereo,
	kLRC,
	kLRCS,
	k5_0,
	k5_1,
	k6_1,
	k7_1,
} NumChannels;

/* Channel identification (used to index into channel array) */
typedef enum
{
	kMonoChannel,
	kLeft = 0,
	kRight,
	kLeftSurround,
	kRightSurround,
	kCenter,
	kSub,
	kCenterSurround,
	kEnvelop,
	kQuadCenter = 2,
	kQuadSurround,
} ChannelId;

/* Channel structures */
/* These are defines as structs so that assignment will work */
typedef struct { Sample mChannel[kMono  ]; } MonoChannel;
typedef struct { Sample mChannel[kStereo]; } StereoChannel;
typedef struct { Sample mChannel[kLRC   ]; } LrcChannel;
typedef struct { Sample mChannel[kLRCS  ]; } LrcsChannel;
typedef struct { Sample mChannel[k5_0   ]; } FivePointZeroChannel;
typedef struct { Sample mChannel[k5_1   ]; } FivePointOneChannel;
typedef struct { Sample mChannel[k6_1   ]; } SixPointOneChannel;
typedef struct { Sample mChannel[k7_1   ]; } SevenPointOneChannel;

/* Macro to make structure channel array indexing easier to read */
#define Audio(channel,index)			((channel)->mChannel[index])


/******  C++ Compatibility for Function Declarations  ******/

/* Use this around all function declarations */
#if defined(__cplusplus)
#define SrsBeginFunctionDeclarations	extern "C" {
#define SrsEndFunctionDeclarations		}
#else
#define SrsBeginFunctionDeclarations
#define SrsEndFunctionDeclarations
#endif


#
SrsBeginFunctionDeclarations			/* C++ Compatibility */
#



/******  Sample Conversion Functions  ******/

#define kMaxVal2ToThe(n)				(n)
Sample InputToSample(SampleInput input);
SampleOutput SampleToOutput(Sample sample);
Sample FloatToSample(float f);
Sample FloatToScaledSample(float f, int scale);
float SampleToFloat(Sample s);
float ScaledSampleToFloat(Sample s, int scale);


#
SrsEndFunctionDeclarations				/* C++ Compatibility */
#


#endif
