/*	$Header: //depot/licensing/pl2_encoder/main/c/pl2_encode_common.h#4 $ */

/****************************************************************************
 *																			*
 *	Dolby Pro Logic II Encoder Simulation									*
 *	Copyright (c) 2002.  Dolby Laboratories Licensing Corporation.  		*
 *	All Rights Reserved.													*
 *																			*
 *	File: pl2_encode_common.h												*
 *	Description:	Common Defines for Executive and Subroutine Layers		*
 *																			*
 *	Created:	03-15-2002 (RLA)											*
 *																			*
 ****************************************************************************/

#ifndef PL2_ENCODE_COMMON_H
#define PL2_ENCODE_COMMON_H

/**** Common Algorithm Modifiers ****/

/****
	If TESTMODE is not defined, the algorithm operates normally and
	the user does not have the option to enable the test mode.

	If TESTMODE is defined, the user has the option to enable the test mode.

	If the test mode is enabled, the LEFT input signal is filtered by the
	main path filters and output from LT.  The original LEFT input signal is
	also filtered by the surround path filters and output from RT.  This
	allows the relative Phase Shift between the main path and surround path
	filters to be measured.

	If test mode is not enabled, then the algorithm operates normally.
****/

/*	#define	TESTMODE */									/*	Enable Test Mode Code */


/**** Common Type Definitions ****/

typedef short	DSPshort;							/*	16-bit Short Integer */
typedef float	DSPfract;							/*	DSP fixed point fractional */


/**** Error Code Definitions ****/

/*	Warnings */
#define	NEGATIVE_SATURATION				(-4)		/*	Negative Saturation Occurred */
#define	POSITIVE_SATURATION				(-3)		/*	Positive Saturation Occurred */
#define	FILE_FORMAT_MISMATCH			(-2)		/*	PCM Specified but Wave detected */
#define	INCOMPLETE_INPUT_BLOCK			(-1)		/*	Incomplete Input Block */

#define	NUM_WARNINGS					(4)			/*	Number of Warnings */

/*	No Error */
#define	DD_NO_ERROR						(0)			/*	Dolby No Error Code */

/*	Fatal Errors */
#define	INVALID_INPUT_ARGUMENT			(1)			/*	Invalid Input Argument */
#define	INVALID_SAMPLE_RATE				(2)			/*	Invalid Sample Rate */
#define	INPUT_FILE_OPEN_ERROR			(3)			/*	Input File Open Error */
#define	INPUT_FILE_READ_ERROR			(4)			/*	Error Reading from input file */
#define	OUTPUT_FILE_OPEN_ERROR			(5)			/*	Output File Open Error */
#define	OUTPUT_FILE_WRITE_ERROR			(6)			/*	Error Writing to output file */
#define	WAVE_HEADER_NOT_FOUND			(7)
#define	INVALID_WAVE_HEADER				(8)			/*	Invalid Wave Header */
#define	SAMPLE_RATE_CONFLICT			(9)			/*	Input File Sample Rate Conflict */
#define	NO_DATA_CHUNK					(10)		/*	Data Chunk not found in Wave File */

#define	NUM_FATALS						(10)		/*	Number of Fatal Errors */


/**** Common Defines ****/

#define	NINCHANS		(6)							/*	Number of input channels */
#define	NOUTCHANS		(2)							/*	Number of output channels */

#define BLOCK_SIZE		(256)						/*	Number of Samples to process per block */
#define	INBUF_SIZE		(NINCHANS	* BLOCK_SIZE) 	/*	Input Buffer Size */
#define OUTBUF_SIZE		(NOUTCHANS	* BLOCK_SIZE)	/*	Output Buffer Size */

#define MAX_SHORT		(32767.0)					/*	Maximum Short Integer */
#define MAX_ABS_SHORT	(32768.0)					/*	Maximum Short Integer Magnitude */

#define	MAX_DSP_FRACT	(MAX_SHORT / MAX_ABS_SHORT)	/*	Maximum Fixed-Point Fractional */
#define MIN_DSP_FRACT	(-1.0)						/*	Minimum Fixed-Point Fractional */

#define	FSCODE_48K		(0)							/*	48 kHz Sample Rate Code */
#define FSCODE_44K		(1)							/*	44.1 kHz Sample Rate Code */
#define	FSCODE_32K		(2)							/*	32 kHz Sample Rate Code */


/**** Common Channel Defines ****/

/*	Input Channels */
#define	LEFT	(0)			/*	Left */
#define	CNTR	(1)			/*	Center */
#define	RGHT	(2)			/*	Right */
#define	LSUR	(3)			/*	Left Surround */
#define	RSUR	(4)			/*	Right Surround */
#define	LFE		(5)			/*	LFE */

/*	Output Channels */
#define	LT		(0)		   	/*	Left Total */
#define	RT		(1)			/*	Right Total */


/**** Input List Structure ****/

#ifdef	TESTMODE

typedef	struct
{
	DSPfract	*p_dspfPCMInputPtr[NINCHANS];
	DSPshort	dspsPCMInputOffset[NINCHANS];
	DSPfract	*p_dspfPCMOutputPtr[NOUTCHANS];
	DSPshort	dspsPCMOutputOffset[NOUTCHANS];
	DSPshort	dspsSampleRateCode;
	DSPshort	dspsTestModeEnable;
}	PLII_ENCODE_INPUT_LIST;

#else	/*	ifdef TESTMODE */

typedef	struct
{
	DSPfract	*p_dspfPCMInputPtr[NINCHANS];
	DSPshort	dspsPCMInputOffset[NINCHANS];
	DSPfract	*p_dspfPCMOutputPtr[NOUTCHANS];
	DSPshort	dspsPCMOutputOffset[NOUTCHANS];
	DSPshort	dspsSampleRateCode;
    DSPshort    dspsBlockSize;
}	PLII_ENCODE_INPUT_LIST;

#endif	/*	ifdef TESTMODE */


/**** Subroutine Function Prototype ****/

int	PLII_Encode(PLII_ENCODE_INPUT_LIST *p_EncodeInputList,
                int                    nLowComplexityMode);


#endif /*	ifndef PL2_ENCODE_COMMON_H */


/**** EOF ****/

