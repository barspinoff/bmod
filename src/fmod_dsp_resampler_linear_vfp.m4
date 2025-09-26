dnl@ iPhone requires a '_' prefix on symbols
define(`FUNC', `
ifdef(`IPHONE', `
    .globl _$1
_$1:
', `
    .globl $1
    .type $1,function
$1:
')
')

ifdef(`VFP', `

dnl@ ARGS: LABEL
define(`LOOP_START', `
    push {r4-r11, lr}                               @ Preserve ARM registers we will use (must preserve r4-r11 if used)
    fstmfds sp!, {s16-s31}                          @ Preserve VFP registers we will use (must preserve s16-s31 if used)

    ldr r5, [r0]                                    @ Get access to the outbuffer (pointer read)
    ldrd r6, r7, [r3]                               @ Get access to the position (pointer read - lo, hi)
    ldrd r8, r9, [sp, #100]                         @ Get access to the speed from the stack (lo, hi) [4 bytes * (9 ARM + 16 VFP) = 100]
ifdef(`SOFTFP', `
    flds s0, [sp, #108]                             @ (softfp) Get access to the scale from the stack [above offset + sizeof(speed)]
')dnl

    push {r0, r3}                                   @ Preserve some function arguments until needed

    flds s1, $1_OO4GIG                              @ Load OO4GIG constant
    flds s2, $1_ONE                                 @ Load ONE constant

    .align 4                                        @ Align loop start to 16 byte offset (2 ^ 4 = 16)
$1_LOOP:
')

dnl@ ARGS: LABEL
define(`LOOP_END', `
    subs r1, r1, #1                                 @ Decrement input length count, setting status Z bit (result == zero)
    fstmias r5!, {s24-s31}                          @ Write out the results to the outbuffer (also stores incremented address)
    bne $1_LOOP                                     @ Check Z bit, loop if we still have inputs to process

    pop {r0, r3}                                    @ Restore function argument pointers

    str r5, [r0]                                    @ Get access to the outbuffer and update it (pointer write)
    strd r6, r7, [r3]                               @ Get access to the position and update it (pointer write - lo, hi)

    fldmfds sp!, {s16-s31}                          @ Restore VFP registers we used
    pop {r4-r11, pc}                                @ Restore ARM registers we used, change pc to return address

$1_OO4GIG: .single 0.0000000002328306               @ Allocate OO4GIG constant (must be outside of program flow)
$1_ONE:    .single 1.0                              @ Allocate ONE constant (must be outside of program flow)
')

dnl@ ARGS: F_VFP, A_ARM, B_ARM
define(`M8BIT_LOAD', `
    add r0, r2, r7                                  @ Offset inptr address by position.hi bytes
    fmsr $1, r6                                     @ Move value (f1) from position.lo
    ldrsb $2, [r0, #0]                              @ Load signed byte (a1) from inptr offset (sign extended to 32bits)
    ldrsb $3, [r0, #1]                              @ Load next signed byte (b1) from inptr offset (sign extended to 32bits)
    adds r6, r6, r8                                 @ Add least significant words (position.lo += speed.lo)
    adc r7, r7, r9                                  @ Add most significant words with carry (position.hi += speed.hi)
')

dnl@ ARGS: F_VFP, A_ARM, B_ARM
define(`M16BIT_LOAD', `
    add r0, r2, r7, lsl #1                          @ Offset inptr address by position.hi bytes (convert shorts to bytes)
    fmsr $1, r6                                     @ Move value (f) from position.lo
    ldrsh $2, [r0, #0]                              @ Load signed short (a) from inptr offset (sign extended to 32bits)
    ldrsh $3, [r0, #2]                              @ Load next signed short (b) from inptr offset (sign extended to 32bits)
    adds r6, r6, r8                                 @ Add least significant words (position.lo += speed.lo)
    adc r7, r7, r9                                  @ Add most significant words with carry (position.hi += speed.hi)
')

dnl@ ARGS: F1_VFP, F2_VFP, A1_VFP, A2_VFP, B1_VFP, B2_VFP
define(`M_CONVERT', `
    fuitos $1, $1                                   @ Convert (f1) value from uint32 to float
    fmsr $3, r3                                     @ Move (a1) value (dont use fmsrr, requires VFPv2 [android], same as two fmsr back to back)
    fuitos $2, $2                                   @ Convert (f2) value from uint32 to float
    fmsr $4, r10                                    @ Move (a2) value
    fsitos $3, $3                                   @ Convert (a1) value from sint32 to float
    fmsr $5, r4                                     @ Move (b1) value
    fsitos $4, $4                                   @ Convert (a2) value from sint32 to float
    fmsr $6, r11                                    @ Move (b2) value
    fsitos $5, $5                                   @ Convert (b1) value from sint32 to float
    fsitos $6, $6                                   @ Convert (b2) value from sint32 to float
')

dnl@ ARGS: F_VFP, LA_VFP, RA_VFP, LB_VFP, RB_VFP
define(`S8BIT_LOADCONVERT', `
    fmsr $1, r6                                     @ Move value (f) from position.lo
    add r4, r2, r7, lsl #1                          @ Offset inptr address by position.hi bytes (convert stereo to bytes)
    ldrsb r10, [r4, #0]                             @ Load signed byte (l_a) from inptr offset (sign extended to 32bits)
    ldrsb r11, [r4, #1]                             @ Load next signed byte (r_a) from inptr offset (sign extended to 32bits)
    fuitos $1, $1                                   @ Convert (f) value from uint32 to float
    fmsr $2, r10                                    @ Move (l_a) value (dont use fmsrr, requires VFPv2 [android], same as two fmsr back to back)
    fmsr $3, r11                                    @ Move (r_a) value 
    adds r6, r6, r8                                 @ Add least significant words (position.lo += speed.lo)
    ldrsb r10, [r4, #2]                             @ Load next signed byte (l_b) from inptr offset (sign extended to 32bits)
    ldrsb r11, [r4, #3]                             @ Load next signed byte (r_b) from inptr offset (sign extended to 32bits)
    fsitos $2, $2                                   @ Convert (l_a) value from sint32 to float
    fsitos $3, $3                                   @ Convert (r_a) value from sint32 to float
    fmsr $4, r10                                    @ Move (l_b) value 
    fmsr $5, r11                                    @ Move (r_b) value 
    adc r7, r7, r9                                  @ Add most significant words with carry (position.hi += speed.hi)
    fsitos $4, $4                                   @ Convert (l_b) value from sint32 to float
    fsitos $5, $5                                   @ Convert (r_b) value from sint32 to float
')

dnl@ ARGS: F_VFP, LA_VFP, RA_VFP, LB_VFP, RB_VFP
define(`S16BIT_LOADCONVERT', `
    fmsr $1, r6                                     @ Move value (f) from position.lo
    add r4, r2, r7, lsl #2                          @ Offset inptr address by position.hi bytes (convert stereo shorts to bytes)
    ldrsh r10, [r4, #0]                             @ Load signed short (l_a) from inptr offset (sign extended to 32bits)
    ldrsh r11, [r4, #2]                             @ Load next signed short (r_a) from inptr offset (sign extended to 32bits)
    fuitos $1, $1                                   @ Convert (f) value from uint32 to float
    fmsr $2, r10                                    @ Move (l_a) value (dont use fmsrr, requires VFPv2 [android], same as two fmsr back to back)
    fmsr $3, r11                                    @ Move (r_a) value 
    adds r6, r6, r8                                 @ Add least significant words (position.lo += speed.lo)
    ldrsh r10, [r4, #4]                             @ Load next signed short (l_b) from inptr offset (sign extended to 32bits)
    ldrsh r11, [r4, #6]                             @ Load next signed short (r_b) from inptr offset (sign extended to 32bits)
    fsitos $2, $2                                   @ Convert (l_a) value from sint32 to float
    fsitos $3, $3                                   @ Convert (r_a) value from sint32 to float
    fmsr $4, r10                                    @ Move (l_b) value 
    fmsr $5, r11                                    @ Move (r_b) value 
    adc r7, r7, r9                                  @ Add most significant words with carry (position.hi += speed.hi)
    fsitos $4, $4                                   @ Convert (l_b) value from sint32 to float
    fsitos $5, $5                                   @ Convert (r_b) value from sint32 to float
')

define(`M_PROCESS', `
    fmuls s8, s8, s1                                @ f1to8 *= oo4gig
    fmuls s9, s9, s1                                @ ...
    fmuls s10, s10, s1                              @ ...
    fmuls s11, s11, s1                              @ ...
    fmuls s12, s12, s1                              @ ...
    fmuls s13, s13, s1                              @ ...
    fmuls s14, s14, s1                              @ ...
    fmuls s15, s15, s1                              @ ...

    fmuls s24, s24, s0                              @ b1to8 *= scale
    fmuls s25, s25, s0                              @ ...
    fmuls s26, s26, s0                              @ ...
    fmuls s27, s27, s0                              @ ...
    fmuls s28, s28, s0                              @ ...
    fmuls s29, s29, s0                              @ ...
    fmuls s30, s30, s0                              @ ...
    fmuls s31, s31, s0                              @ ...

    fmuls s16, s16, s0                              @ a1to8 *= scale
    fmuls s17, s17, s0                              @ ...
    fmuls s18, s18, s0                              @ ...
    fmuls s19, s19, s0                              @ ...
    fmuls s20, s20, s0                              @ ...
    fmuls s21, s21, s0                              @ ...
    fmuls s22, s22, s0                              @ ...
    fmuls s23, s23, s0                              @ ...

    fmuls s24, s24, s8                              @ btimesf1to8 = b1to8 * f1to8 [destorys b1to8]
    fmuls s25, s25, s9                              @ ...
    fmuls s26, s26, s10                             @ ...
    fmuls s27, s27, s11                             @ ...
    fmuls s28, s28, s12                             @ ...
    fmuls s29, s29, s13                             @ ...
    fmuls s30, s30, s14                             @ ...
    fmuls s31, s31, s15                             @ ...

    fsubs s8, s2, s8                                @ oneminusf1to8 = one - f1to8 [destorys f1to8]
    fsubs s9, s2, s9                                @ ...
    fsubs s10, s2, s10                              @ ...
    fsubs s11, s2, s11                              @ ...
    fsubs s12, s2, s12                              @ ...
    fsubs s13, s2, s13                              @ ...
    fsubs s14, s2, s14                              @ ...
    fsubs s15, s2, s15                              @ ...

    fmacs s24, s16, s8                              @ result1to8 = btimesf1to8 + (a1to8 * oneminusf1to8) [destorys btimesf1to8]
    fmacs s25, s17, s9                              @ ...
    fmacs s26, s18, s10                             @ ...
    fmacs s27, s19, s11                             @ ...
    fmacs s28, s20, s12                             @ ...
    fmacs s29, s21, s13                             @ ...
    fmacs s30, s22, s14                             @ ...
    fmacs s31, s23, s15                             @ ...
')

define(`S_PROCESS', `
    fmuls s8, s8, s1                                @ f1to4 *= oo4gig
    fmuls s9, s9, s1                                @ ...
    fmuls s10, s10, s1                              @ ...
    fmuls s11, s11, s1                              @ ...

    fmuls s24, s24, s0                              @ blr1to4 *= scale
    fmuls s25, s25, s0                              @ ...
    fmuls s26, s26, s0                              @ ...
    fmuls s27, s27, s0                              @ ...
    fmuls s28, s28, s0                              @ ...
    fmuls s29, s29, s0                              @ ...
    fmuls s30, s30, s0                              @ ...
    fmuls s31, s31, s0                              @ ...

    fmuls s16, s16, s0                              @ alr1to4 *= scale
    fmuls s17, s17, s0                              @ ...
    fmuls s18, s18, s0                              @ ...
    fmuls s19, s19, s0                              @ ...
    fmuls s20, s20, s0                              @ ...
    fmuls s21, s21, s0                              @ ...
    fmuls s22, s22, s0                              @ ...
    fmuls s23, s23, s0                              @ ...

    fmuls s24, s24, s8                              @ blrtimesf1to4 = blr1to4 * f1to4 [destorys blr1to4]
    fmuls s25, s25, s8                              @ ...
    fmuls s26, s26, s9                              @ ...
    fmuls s27, s27, s9                              @ ...
    fmuls s28, s28, s10                             @ ...
    fmuls s29, s29, s10                             @ ...
    fmuls s30, s30, s11                             @ ...
    fmuls s31, s31, s11                             @ ...

    fsubs s8, s2, s8                                @ oneminusf1to4 = one - f1to4 [destorys f1to4]
    fsubs s9, s2, s9                                @ ...
    fsubs s10, s2, s10                              @ ...
    fsubs s11, s2, s11                              @ ...

    fmacs s24, s16, s8                              @ resultlr1to4 = blrtimesf1to4 + (alr1to4 * oneminusf1to4) [destorys blrtimesf1to4]
    fmacs s25, s17, s8                              @ ...
    fmacs s26, s18, s9                              @ ...
    fmacs s27, s19, s9                              @ ...
    fmacs s28, s20, s10                             @ ...
    fmacs s29, s21, s10                             @ ...
    fmacs s30, s22, s11                             @ ...
    fmacs s31, s23, s11                             @ ...
')

    .text
    .arm

@
@   void FMOD_Resampler_Linear_8Bit_Mono_VFP(float **outbuffer, int length, signed char *inbuffer, FMOD_UINT64P *position, FMOD_SINT64P speed, float scale)
@
@   outbuffer = r0
@   length    = r1
@   inbuffer  = r2
@   position  = r3
@   speed     = stack
@   scale     = s0 (or stack if using softfp)
@ 
FUNC(FMOD_Resampler_Linear_8Bit_Mono_VFP)

    LOOP_START(M8BIT)

    M8BIT_LOAD(s8, r3, r4)
    M8BIT_LOAD(s9, r10, r11)
    M_CONVERT(s8, s9, s16, s17, s24, s25)

    M8BIT_LOAD(s10, r3, r4)
    M8BIT_LOAD(s11, r10, r11)
    M_CONVERT(s10, s11, s18, s19, s26, s27)

    M8BIT_LOAD(s12, r3, r4)
    M8BIT_LOAD(s13, r10, r11)
    M_CONVERT(s12, s13, s20, s21, s28, s29)

    M8BIT_LOAD(s14, r3, r4)
    M8BIT_LOAD(s15, r10, r11)
    M_CONVERT(s14, s15, s22, s23, s30, s31)

    M_PROCESS

    LOOP_END(M8BIT)

@
@   void FMOD_Resampler_Linear_8Bit_Stereo_VFP(float **outbuffer, int length, signed char *inbuffer, FMOD_UINT64P *position, FMOD_SINT64P speed, float scale)
@
@   outbuffer = r0
@   length    = r1
@   inbuffer  = r2
@   position  = r3
@   speed     = stack
@   scale     = s0 (or stack if using softfp)
@ 
FUNC(FMOD_Resampler_Linear_8Bit_Stereo_VFP)

    LOOP_START(S8BIT)

    S8BIT_LOADCONVERT(s8, s16, s17, s24, s25)
    S8BIT_LOADCONVERT(s9, s18, s19, s26, s27)
    S8BIT_LOADCONVERT(s10, s20, s21, s28, s29)
    S8BIT_LOADCONVERT(s11, s22, s23, s30, s31)

    S_PROCESS

    LOOP_END(S8BIT)

@
@   void FMOD_Resampler_Linear_16Bit_Mono_VFP(float **outbuffer, int length, signed short *inbuffer, FMOD_UINT64P *position, FMOD_SINT64P speed, float scale)
@
@   outbuffer = r0
@   length    = r1
@   inbuffer  = r2
@   position  = r3
@   speed     = stack
@   scale     = s0 (or stack if using softfp)
@ 
FUNC(FMOD_Resampler_Linear_16Bit_Mono_VFP)

    LOOP_START(M16BIT)

    M16BIT_LOAD(s8, r3, r4)
    M16BIT_LOAD(s9, r10, r11)
    M_CONVERT(s8, s9, s16, s17, s24, s25)

    M16BIT_LOAD(s10, r3, r4)
    M16BIT_LOAD(s11, r10, r11)
    M_CONVERT(s10, s11, s18, s19, s26, s27)

    M16BIT_LOAD(s12, r3, r4)
    M16BIT_LOAD(s13, r10, r11)
    M_CONVERT(s12, s13, s20, s21, s28, s29)

    M16BIT_LOAD(s14, r3, r4)
    M16BIT_LOAD(s15, r10, r11)
    M_CONVERT(s14, s15, s22, s23, s30, s31)

    M_PROCESS

    LOOP_END(M16BIT)

@
@   void FMOD_Resampler_Linear_16Bit_Stereo_VFP(float **outbuffer, int length, signed short *inbuffer, FMOD_UINT64P *position, FMOD_SINT64P speed, float scale)
@
@   outbuffer = r0
@   length    = r1
@   inbuffer  = r2
@   position  = r3
@   speed     = stack
@   scale     = s0 (or stack if using softfp)
@
FUNC(FMOD_Resampler_Linear_16Bit_Stereo_VFP)
   
    LOOP_START(S16BIT)

    S16BIT_LOADCONVERT(s8, s16, s17, s24, s25)
    S16BIT_LOADCONVERT(s9, s18, s19, s26, s27)
    S16BIT_LOADCONVERT(s10, s20, s21, s28, s29)
    S16BIT_LOADCONVERT(s11, s22, s23, s30, s31)

    S_PROCESS

    LOOP_END(S16BIT)
    
') dnl@ VFP
