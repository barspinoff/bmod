
/*
 *	NAME
 *		csencoderapi.h
 *
 *	DESCRIPTION
 *	This file provides Circle Surround Encoder structure aned functions, which
 *  are public to end users.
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

#ifndef __CSENCODERAPI_H__
#define __CSENCODERAPI_H__

#include "phaseshiftapi.h"
#include "sample.h"

struct tCSEncoderState;
struct tCSEncoderControl;
struct tCSEncoderChannel;
typedef struct tCSEncoderState CSEncoderState;
typedef struct tCSEncoderControl CSEncoderControl;
typedef struct tCSEncoderChannel CSEncoderChannel;

/* CSEncoder functions */
void CSEncoder(SixPointOneChannel *input,StereoChannel *output,CSEncoderChannel* encoder);

int CSEncoderChannelSize(void);
int CSEncoderStateSize(void);

void CSEncoderInit44k(CSEncoderChannel* csencoder,CSEncoderState* csencoderstate);
void CSEncoderInit48k(CSEncoderChannel* csencoder,CSEncoderState* csencoderstate);
void CSEncoderInit96k(CSEncoderChannel* csencoder,CSEncoderState* csencoderstate);

Bool  CSEncoderGet80HzHighPassFilterEnable(CSEncoderChannel *csencoder);
void  CSEncoderSet80HzHighPassFilterEnable (CSEncoderChannel *csencoder, Bool enable);

void CSEncoderSetInputGain(CSEncoderChannel *csencoder, Sample value);
Sample CSEncoderGetInputGain(CSEncoderChannel *csencoder);

#endif

