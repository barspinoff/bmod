dnl@ iPhone requires a '_' prefix on symbols
define(`FUNC', `
ifdef(`IPHONE', `
    .globl _$1
_$1:
', `ifdef(`MSASM', `
	export $1 [func]
	align
$1 function
',`
    .globl $1
    .type $1,function
$1:
')
')
')

define(`ENDFUNC', ifdef(`MSASM', `endfunc', `'))

dnl@ ARGS: NAME
define(`LABEL', $1ifdef(`MSASM',,`:'))

dnl@ ARGS: LABEL VALUE
define(`FLOAT_CONST', LABEL($1) ifdef(`MSASM', `DCFS', `.single') $2)

dnl@ ARGS: VALUE
define(`ALIGN', ifdef(`MSASM', `align', `.align') $1)

define(`CMMNT', ifdef(`MSASM', `;', `@'))

dnl@ change to m4 comment symbol to something that won't appear in the ASM source
changecom(~) 


dnl@ ARGS: LABEL
define(`LOOP_START', `
    push {r4-r11, lr}                               CMMNT Preserve ARM registers we will use (must preserve r4-r11 if used)
    vpush {s16-s31}                                 CMMNT Preserve Neon registers we will use (must preserve s16-s31 if used)

    ldr r5, [r0]                                    CMMNT Get access to the outbuffer (pointer read)
    ldrd r6, r7, [r3]                               CMMNT Get access to the position (pointer read - lo, hi)
    ldrd r8, r9, [sp, #100]                         CMMNT Get access to the speed from the stack (lo, hi) [4 bytes * (9 ARM + 16 Neon) = 100]
ifdef(`SOFTFP', `
    vldr s0, [sp, #108]                             CMMNT (softfp) Get access to the scale from the stack [above offset + sizeof(speed)]
')

    push {r0, r3}                                   CMMNT Preserve some function arguments until needed

    vldr s1, $1_OO4GIG                              CMMNT Load OO4GIG constant
    vldr s2, $1_ONE                                 CMMNT Load ONE constant
    vdup.32 q1, d1[0]                               CMMNT Duplicate ONE constant into a vector

    ALIGN(4)                                        CMMNT Align loop start to 16 byte offset (2 ^ 4 = 16)
LABEL($1_LOOP)
')

dnl@ ARGS: LABEL
define(`LOOP_END', `
    subs r1, r1, #1                                 CMMNT Decrement input length count, setting status Z bit (result == zero)
    bne $1_LOOP                                     CMMNT Check Z bit, loop if we still have inputs to process

    pop {r0, r3}                                    CMMNT Restore function argument pointers

    str r5, [r0]                                    CMMNT Get access to the outbuffer and update it (pointer write)
    strd r6, r7, [r3]                               CMMNT Get access to the position and update it (pointer write - lo, hi)

    vpop {s16-s31}                                  CMMNT Restore Neon registers we used
    pop {r4-r11, pc}                                CMMNT Restore ARM registers we used, change pc to return address

FLOAT_CONST($1_OO4GIG, 0.0000000002328306)          CMMNT Allocate OO4GIG constant (must be outside of program flow)
FLOAT_CONST($1_ONE, 1.0)                            CMMNT Allocate ONE constant (must be outside of program flow)
')

dnl@ ARGS: F_NEO, A_ARM, B_ARM
define(`M8BIT_LOAD', `
    add r0, r2, r7                                  CMMNT Offset inptr address by position.hi bytes
    ldrsb $2, [r0, #0]                              CMMNT Load signed byte (a) from inptr offset (sign extended to 32bits)
    vmov $1, r6                                  CMMNT Move value (f) from position.lo
    ldrsb $3, [r0, #1]                              CMMNT Load next signed byte (b) from inptr offset (sign extended to 32bits)
    adds r6, r6, r8                                 CMMNT Add least significant words (position.lo += speed.lo)
    adc r7, r7, r9                                  CMMNT Add most significant words with carry (position.hi += speed.hi)
')

dnl@ ARGS: F_NEO, A_ARM, B_ARM
define(`M16BIT_LOAD', `
    add r0, r2, r7, lsl #1                          CMMNT Offset inptr address by position.hi bytes (convert shorts to bytes)
    vmov $1, r6                                  CMMNT Move value (f) from position.lo
    ldrsh $2, [r0, #0]                              CMMNT Load signed short (a) from inptr offset (sign extended to 32bits)
    ldrsh $3, [r0, #2]                              CMMNT Load next signed short (b) from inptr offset (sign extended to 32bits)
    adds r6, r6, r8                                 CMMNT Add least significant words (position.lo += speed.lo)
    adc r7, r7, r9                                  CMMNT Add most significant words with carry (position.hi += speed.hi)
')

dnl@ ARGS: A_NEO, B_NEO
define(`M_MOVE', `
    vmov $1, r3, r10                                CMMNT Move (a1) and (a2) values
    vmov $2, r4, r11                                CMMNT Move (b1) and (b2) values
')

dnl@ ARGS: F_NEO, LA_NEO, RA_NEO, LB_NEO, RB_NEO
define(`S8BIT_LOADMOVE', `
    vmov $1, r6                                  CMMNT Move value (f) from position.lo
    add r0, r2, r7, lsl #1                          CMMNT Offset inptr address by position.hi bytes (convert stereo to bytes)
    ldrsb r3, [r0, #0]                              CMMNT Load signed byte (l_a) from inptr offset (sign extended to 32bits)
    adds r6, r6, r8                                 CMMNT Add least significant words (position.lo += speed.lo)
    ldrsb r4, [r0, #1]                              CMMNT Load next signed byte (r_a) from inptr offset (sign extended to 32bits)
    adc r7, r7, r9                                  CMMNT Add most significant words with carry (position.hi += speed.hi)
    ldrsb r10, [r0, #2]                             CMMNT Load next signed byte (l_b) from inptr offset (sign extended to 32bits)
    vmov $2, r3                                     CMMNT Move (l_a) value
    vmov $3, r4                                     CMMNT Move (r_a) value
    ldrsb r11, [r0, #3]                             CMMNT Load next signed byte (r_b) from inptr offset (sign extended to 32bits)
    vmov $4, r10                                    CMMNT Move (l_b) value
    vmov $5, r11                                    CMMNT Move (r_b) value
')

dnl@ ARGS: F_NEO, LA_NEO, RA_NEO, LB_NEO, RB_NEO
define(`S16BIT_LOADMOVE', `
    add r0, r2, r7, lsl #2                          CMMNT Offset inptr address by position.hi bytes (convert stereo shorts to bytes)
    vmov $1, r6                                  CMMNT Move value (f) from position.lo
    ldrsh r3, [r0, #0]                              CMMNT Load signed short (l_a) from inptr offset (sign extended to 32bits)
    adds r6, r6, r8                                 CMMNT Add least significant words (position.lo += speed.lo)
    ldrsh r4, [r0, #2]                              CMMNT Load next signed short (r_a) from inptr offset (sign extended to 32bits)
    adc r7, r7, r9                                  CMMNT Add most significant words with carry (position.hi += speed.hi)
    ldrsh r10, [r0, #4]                             CMMNT Load next signed short (l_b) from inptr offset (sign extended to 32bits)
    vmov $2, r3                                     CMMNT Move (l_a) value
    vmov $3, r4                                     CMMNT Move (r_a) value
    ldrsh r11, [r0, #6]                             CMMNT Load next signed short (r_b) from inptr offset (sign extended to 32bits)
    vmov $4, r10                                    CMMNT Move (l_b) value
    vmov $5, r11                                    CMMNT Move (r_b) value
')

define(`M_PROCESS', `
    vcvt.f32.u32 q2, q2                             CMMNT Convert f1to8 from unsigned ints to floats
    vcvt.f32.u32 q3, q3                             CMMNT ...
    vcvt.f32.s32 q6, q6                             CMMNT Convert b1to8 from signed ints to floats
    vcvt.f32.s32 q7, q7                             CMMNT ...
    vcvt.f32.s32 q4, q4                             CMMNT Convert a1to8 from signed ints to floats
    vcvt.f32.s32 q5, q5                             CMMNT ...

    vmul.f32 q2, q2, d0[1]                          CMMNT f1to8 *= oo4gig
    vmul.f32 q3, q3, d0[1]                          CMMNT ...
    vmul.f32 q6, q6, d0[0]                          CMMNT b1to8 *= scale
    vmul.f32 q7, q7, d0[0]                          CMMNT ...
    vmul.f32 q4, q4, d0[0]                          CMMNT a1to8 *= scale
    vmul.f32 q5, q5, d0[0]                          CMMNT ...

    vmul.f32 q6, q6, q2                             CMMNT btimesf1to8 = b1to8 * f1to8 [destorys b1to8]
    vmul.f32 q7, q7, q3                             CMMNT ...
    vsub.f32 q2, q1, q2                             CMMNT oneminusf1to8 = one - f1to8 [destorys f1to8]
    vsub.f32 q3, q1, q3                             CMMNT ...
    vmla.f32 q6, q4, q2                             CMMNT result1to8 = btimesf1to8 + (a1to8 * oneminusf1to8) [destorys btimesf1to8]
    vmla.f32 q7, q5, q3                             CMMNT ...

    vst1.32 {q6, q7}, [r5]!                         CMMNT Write out the results to the outbuffer (also stores incremented address)
')

define(`S_PROCESS', `
    vcvt.f32.u32 q2, q2                             CMMNT Convert f1to4 from unsigned ints to floats
    vcvt.f32.s32 q6, q6                             CMMNT Convert b1to4 {lefts} from signed ints to floats
    vcvt.f32.s32 q7, q7                             CMMNT ... {rights}
    vcvt.f32.s32 q4, q4                             CMMNT Convert a1to4 {lefts} from signed ints to floats
    vcvt.f32.s32 q5, q5                             CMMNT ... {rights}

    vmul.f32 q2, q2, d0[1]                          CMMNT f1to4 *= oo4gig
    vmul.f32 q6, q6, d0[0]                          CMMNT b1to4 {lefts} *= scale
    vmul.f32 q7, q7, d0[0]                          CMMNT ... {rights}
    vmul.f32 q4, q4, d0[0]                          CMMNT a1to4 {lefts} *= scale
    vmul.f32 q5, q5, d0[0]                          CMMNT ... {rights}

    vmul.f32 q6, q6, q2                             CMMNT btimesf1to4 {lefts} = b1to4 {lefts} * f1to4 [destorys b1to4 {lefts}]
    vmul.f32 q7, q7, q2                             CMMNT ... {rights}
    vsub.f32 q2, q1, q2                             CMMNT oneminusf1to4 = one - f1to4 [destorys f1to4]
    vmla.f32 q6, q4, q2                             CMMNT result1to4 {lefts} = btimesf1to4 {lefts} + (a1to4 {lefts} * oneminusf1to4) [destorys btimesf1to4 {lefts}]
    vmla.f32 q7, q5, q2                             CMMNT ... {rights}

    vst2.32 {q6, q7}, [r5]!                         CMMNT Write out the results to the outbuffer, interleave left and rights back together (also stores incremented address)
')

ifdef(`NEON', `

    ifdef(`MSASM', `THUMB', `.arm')
    ifdef(`MSASM', `AREA |.text|, CODE, READONLY, THUMB, `ALIGN'=2', `.text')

CMMNT
CMMNT   void FMOD_Resampler_Linear_8Bit_Mono_Neon(float **outbuffer, int length, signed char *inbuffer, FMOD_UINT64P *position, FMOD_SINT64P speed, float scale)
CMMNT
CMMNT   outbuffer = r0
CMMNT   length    = r1
CMMNT   inbuffer  = r2
CMMNT   position  = r3
CMMNT   speed     = stack
CMMNT   scale     = s0 (or stack if using softfp)
CMMNT 
FUNC(FMOD_Resampler_Linear_8Bit_Mono_Neon)

    LOOP_START(M8BIT)

    M8BIT_LOAD(s8, r3, r4)
    M8BIT_LOAD(s9, r10, r11)
    M_MOVE(d8, d12)

    M8BIT_LOAD(s10, r3, r4)
    M8BIT_LOAD(s11, r10, r11)
    M_MOVE(d9, d13)

    M8BIT_LOAD(s12, r3, r4)
    M8BIT_LOAD(s13, r10, r11)
    M_MOVE(d10, d14)

    M8BIT_LOAD(s14, r3, r4)
    M8BIT_LOAD(s15, r10, r11)
    M_MOVE(d11, d15)

    M_PROCESS

    LOOP_END(M8BIT)
	ENDFUNC

CMMNT
CMMNT   void FMOD_Resampler_Linear_8Bit_Stereo_Neon(float **outbuffer, int length, signed char *inbuffer, FMOD_UINT64P *position, FMOD_SINT64P speed, float scale)
CMMNT
CMMNT   outbuffer = r0
CMMNT   length    = r1
CMMNT   inbuffer  = r2
CMMNT   position  = r3
CMMNT   speed     = stack
CMMNT   scale     = s0 (or stack if using softfp)
CMMNT 
FUNC(FMOD_Resampler_Linear_8Bit_Stereo_Neon)

    LOOP_START(S8BIT)

    S8BIT_LOADMOVE(s8, s16, s20, s24, s28)
    S8BIT_LOADMOVE(s9, s17, s21, s25, s29)
    S8BIT_LOADMOVE(s10, s18, s22, s26, s30)
    S8BIT_LOADMOVE(s11, s19, s23, s27, s31)

    S_PROCESS

    LOOP_END(S8BIT)
	ENDFUNC

CMMNT
CMMNT   void FMOD_Resampler_Linear_16Bit_Mono_Neon(float **outbuffer, int length, signed short *inbuffer, FMOD_UINT64P *position, FMOD_SINT64P speed, float scale)
CMMNT
CMMNT   outbuffer = r0
CMMNT   length    = r1
CMMNT   inbuffer  = r2
CMMNT   position  = r3
CMMNT   speed     = stack
CMMNT   scale     = s0 (or stack if using softfp)
CMMNT 
FUNC(FMOD_Resampler_Linear_16Bit_Mono_Neon)

    LOOP_START(M16BIT)

    M16BIT_LOAD(s8, r3, r4)
    M16BIT_LOAD(s9, r10, r11)
    M_MOVE(d8, d12)

    M16BIT_LOAD(s10, r3, r4)
    M16BIT_LOAD(s11, r10, r11)
    M_MOVE(d9, d13)

    M16BIT_LOAD(s12, r3, r4)
    M16BIT_LOAD(s13, r10, r11)
    M_MOVE(d10, d14)

    M16BIT_LOAD(s14, r3, r4)
    M16BIT_LOAD(s15, r10, r11)
    M_MOVE(d11, d15)

    M_PROCESS

    LOOP_END(M16BIT)
	ENDFUNC

CMMNT
CMMNT   void FMOD_Resampler_Linear_16Bit_Stereo_Neon(float **outbuffer, int length, signed short *inbuffer, FMOD_UINT64P *position, FMOD_SINT64P speed, float scale)
CMMNT
CMMNT   outbuffer = r0
CMMNT   length    = r1
CMMNT   inbuffer  = r2
CMMNT   position  = r3
CMMNT   speed     = stack
CMMNT   scale     = s0 (or stack if using softfp)
CMMNT
FUNC(FMOD_Resampler_Linear_16Bit_Stereo_Neon)
   
    LOOP_START(S16BIT)

    S16BIT_LOADMOVE(s8, s16, s20, s24, s28)
    S16BIT_LOADMOVE(s9, s17, s21, s25, s29)
    S16BIT_LOADMOVE(s10, s18, s22, s26, s30)
    S16BIT_LOADMOVE(s11, s19, s23, s27, s31)

    S_PROCESS

    LOOP_END(S16BIT)
	ENDFUNC

') dnl@ NEON

	ifdef(`MSASM', `END',)