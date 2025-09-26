/*
 *	NAME
 *		phaseshiftapi.c
 *
 *	DESCRIPTION
 *	This file defines the public API of the phase shift module.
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

#ifndef __PHASESHIFTAPI_H__
#define __PHASESHIFTAPI_H__

#include "sample.h"

/*Data Structure used internally by phaseshift*/

struct tPhaseShiftChannel;
typedef struct tPhaseShiftChannel PhaseShiftChannel;
struct tPhaseShiftState;
typedef struct tPhaseShiftState PhaseShiftState;

/* PhaseShift functions */
void PhaseShiftProcess(PhaseShiftChannel* phaseshift, Register Sample* channelOne, Register Sample* channelTwo);

int PhaseShiftChannelSize(void);
int PhaseShiftStateSize(void);

void PhaseShiftInit44k(PhaseShiftChannel *phaseshift,PhaseShiftState* phaseshiftstate);
void PhaseShiftInit48k(PhaseShiftChannel *phaseshift,PhaseShiftState* phaseshiftstate);
void PhaseShiftInit96k(PhaseShiftChannel *phaseshift,PhaseShiftState* phaseshiftstate);

#endif

