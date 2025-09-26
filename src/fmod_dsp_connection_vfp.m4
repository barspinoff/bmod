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

    .text
    .arm
    
@
@ void FMOD_DSP_Connection_MixMonoToStereo_VFP(float **inbuffer, float **outbuffer, unsigned int length, float lvolume, float rvolume)
@ 
@ inbuffer  = r0
@ outbuffer = r1
@ length    = r2
@ lvolume   = s0 (or r3 if using softfp)
@ rvolume   = s1 (or stack if using softfp)
@
FUNC(FMOD_DSP_Connection_MixMonoToStereo_VFP)

    stmfd sp!, {r4-r5, lr}                    @ Preserve ARM registers we will use (must preserve r4-r11 if used)
    fstmfds sp!, {s16-s25}                    @ Preserve VFP registers we will use (must preserve s16-s31 if used)

    ldr r4, [r0]                              @ Get access to the inbuffer
    ldr r5, [r1]                              @ Get access to the outbuffer
ifdef(`SOFTFP', `
    fmsr s0, r3                               @ (softfp) Move lvolume to VFP
    flds s1, [sp, #52]                        @ (softfp) Load rvolume from the stack [4 bytes * (3 ARM + 10 VFP) = 52]
')

    .align 4                                  @ Align loop start to 16 byte offset (2 ^ 4 = 16) 
MTOS_LOOP:

    fldmias r4!, {s2-s9}                      @ Load up 8 inbuffer values, and increment inbuffer ptr
    fldmias r5, {s10-s25}                     @ Load up 16 outbuffer values

    fmacs s10, s2, s0                         @ out[0] += (in[0] * lvolume)
    fmacs s11, s2, s1                         @ out[1] += (in[0] * rvolume)
    fmacs s12, s3, s0                         @ out[2] += (in[1] * lvolume)
    fmacs s13, s3, s1                         @ out[3] += (in[1] * rvolume)
    fmacs s14, s4, s0                         @ out[4] += (in[2] * lvolume)
    fmacs s15, s4, s1                         @ out[5] += (in[2] * rvolume)
    fmacs s16, s5, s0                         @ out[6] += (in[3] * lvolume)
    fmacs s17, s5, s1                         @ out[7] += (in[3] * rvolume)
    fmacs s18, s6, s0                         @ out[8] += (in[4] * lvolume)
    fmacs s19, s6, s1                         @ out[9] += (in[4] * rvolume)
    fmacs s20, s7, s0                         @ out[10] += (in[5] * lvolume)
    fmacs s21, s7, s1                         @ out[11] += (in[5] * rvolume)
    fmacs s22, s8, s0                         @ out[12] += (in[6] * lvolume)
    fmacs s23, s8, s1                         @ out[13] += (in[6] * rvolume)
    fmacs s24, s9, s0                         @ out[14] += (in[7] * lvolume)
    fmacs s25, s9, s1                         @ out[15] += (in[7] * rvolume)

    fstmias r5!, {s10-s25}                    @ Write out the results to the outbuffer, updates outbuffer ptr 

    subs r2, r2, #1                           @ Decrement input length count, setting status Z bit (result == zero) 
    bne MTOS_LOOP                             @ Check Z bit, loop if we still have inputs to process

    str r4, [r0]                              @ Write updated inbuffer to memory
    str r5, [r1]                              @ Write updated outbuffer to memory

    fldmfds sp!, {s16-s25}                    @ Restore VFP registers we used
    ldmfd sp!, {r4-r5, pc}                    @ Restore ARM registers we used, change pc to return address


@
@ void FMOD_DSP_Connection_MixStereoToStereo_VFP(float **inbuffer, float **outbuffer, unsigned int length, float lvolume, float rvolume)
@ 
@ inbuffer  = r0
@ outbuffer = r1
@ length    = r2
@ lvolume   = s0 (or r3 if using softfp)
@ rvolume   = s1 (or stack if using softfp)
@
FUNC(FMOD_DSP_Connection_MixStereoToStereo_VFP)

    stmfd sp!, {r4-r5, lr}                    @ Preserve ARM registers we will use (must preserve r4-r11 if used)
    fstmfds sp!, {s16-s17}                    @ Preserve VFP registers we will use (must preserve s16-s31 if used)

    ldr r4, [r0]                              @ Get access to the inbuffer
    ldr r5, [r1]                              @ Get access to the outbuffer
ifdef(`SOFTFP', `
    fmsr s0, r3                               @ (softfp) Move lvolume to VFP
    flds s1, [sp, #20]                        @ (softfp) Load rvolume from the stack [4 bytes * (3 ARM + 2 VFP) = 20]
')

    .align 4                                  @ Align loop start to 16 byte offset (2 ^ 4 = 16) 
STOS_LOOP:

    fldmias r4!, {s2-s9}                      @ Load up 8 inbuffer values, and increment inbuffer ptr
    fldmias r5, {s10-s17}                     @ Load up 8 outbuffer values

    fmacs s10, s2, s0                         @ out[0] += (in[0] * lvolume)
    fmacs s11, s3, s1                         @ out[1] += (in[1] * rvolume)
    fmacs s12, s4, s0                         @ out[2] += (in[2] * lvolume)
    fmacs s13, s5, s1                         @ out[3] += (in[3] * rvolume)
    fmacs s14, s6, s0                         @ out[4] += (in[4] * lvolume)
    fmacs s15, s7, s1                         @ out[5] += (in[5] * rvolume)
    fmacs s16, s8, s0                         @ out[6] += (in[6] * lvolume)
    fmacs s17, s9, s1                         @ out[7] += (in[7] * rvolume)

    fstmias r5!, {s10-s17}                    @ Write out the results to the outbuffer, updates outbuffer ptr 

    subs r2, r2, #1                           @ Decrement input length count, setting status Z bit (result == zero) 
    bne STOS_LOOP                             @ Check Z bit, loop if we still have inputs to process 

    str r4, [r0]                              @ Write updated inbuffer to memory
    str r5, [r1]                              @ Write updated outbuffer to memory

    fldmfds sp!, {s16-s17}                    @ Restore VFP registers we used
    ldmfd sp!, {r4-r5, pc}                    @ Restore ARM registers we used, change pc to return address
    
') dnl@ VFP
