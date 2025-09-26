dnl@ iPhone requires a '_' prefix on symbols
define(`FUNC', `
ifdef(`IPHONE', `
    .globl _$1
_$1:
', `ifdef(`MSASM', `
	export $1
	align
$1	function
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

define(`VLDN_ALIGN', ifdef(`MSASM', `@$1', ``, :$1''))

dnl@ change to m4 comment symbol to something that won't appear in the ASM source
changecom(~) 

ifdef(`NEON', `

    ifdef(`MSASM', `THUMB', `.arm')
    ifdef(`MSASM', `AREA |.text|, CODE, THUMB, `ALIGN=2'', `.text')
    
CMMNT
CMMNT void FMOD_DSP_Connection_MixMonoToStereo_Neon(float **inbuffer, float **outbuffer, unsigned int length, float lvolume, float rvolume)
CMMNT 
CMMNT inbuffer  = r0
CMMNT outbuffer = r1
CMMNT length    = r2
CMMNT lvolume   = s0 (or r3 if using softfp)
CMMNT rvolume   = s1 (or stack if using softfp)
CMMNT
FUNC(FMOD_DSP_Connection_MixMonoToStereo_Neon)

    push {r4-r6, lr}                          CMMNT Preserve ARM registers we will use (must preserve r4-r11 if used)
    vpush {s16-s27}                           CMMNT Preserve Neon registers we will use (must preserve s16-s31 if used)

    ldr r4, [r0]                              CMMNT Get access to the inbuffer
    ldr r5, [r1]                              CMMNT Get access to the outbuffer
ifdef(`SOFTFP', `
    vmov s0, r3                               CMMNT (softfp) Move lvolume to Neon
    vldr.32 s1, [sp, #64]                     CMMNT (softfp) Load rvolume from the stack [4 bytes * (4 ARM + 12 Neon) = 64]
')

    ALIGN(4)                                  CMMNT Align loop start to 16 byte offset (2 ^ 4 = 16) 
LABEL(MTOS_LOOP)

    vld1.32 {q5, q6}, [r4 VLDN_ALIGN(128)]!   CMMNT A-B) Load inbuffer, update inbuffer ptr
    add r6, r5, #32                           CMMNT Used as second read offset for outbuffer (so we can overlap A and B reads), +8 floats

    vld2.32 {q1, q2}, [r5 VLDN_ALIGN(128)]    CMMNT A) Load outbuffer, deinterleave to left and right vectors
    vmla.f32 q1, q5, d0[0]                    CMMNT A) outbuffer (left) = outbuffer (left) + inbuffer * lvolume
    vld2.32 {q3, q4}, [r6 VLDN_ALIGN(128)]    CMMNT B) Load outbuffer, deinterleave to left and right vectors
    vmla.f32 q2, q5, d0[1]                    CMMNT A) outbuffer (right) = outbuffer (right) + inbuffer * rvolume
    vmla.f32 q3, q6, d0[0]                    CMMNT B) outbuffer (left) = outbuffer (left) + inbuffer * lvolume
    vmla.f32 q4, q6, d0[1]                    CMMNT B) outbuffer (right) = outbuffer (right) + inbuffer * rvolume
    subs r2, r2, #1                           CMMNT Decrement input length count, setting status Z bit (result == zero) 
    vst2.32 {q1, q2}, [r5 VLDN_ALIGN(128)]!   CMMNT A) Store outbuffer back into memory, updates outbuffer ptr, interleave back to normal    
    vst2.32 {q3, q4}, [r6 VLDN_ALIGN(128)]!   CMMNT B) Store outbuffer back into memory, updates outbuffer ptr, interleave back to normal

    mov r5, r6                                CMMNT Update base offset for next loop

    bne MTOS_LOOP                             CMMNT Check Z bit, loop if we still have inputs to process

    str r4, [r0]                              CMMNT Write updated inbuffer to memory
    str r5, [r1]                              CMMNT Write updated outbuffer to memory

    vpop {s16-s27}                            CMMNT Restore Neon registers we used
    pop {r4-r6, pc}                           CMMNT Restore ARM registers we used, change pc to return address
	ENDFUNC


CMMNT
CMMNT void FMOD_DSP_Connection_MixStereoToStereo_Neon(float **inbuffer, float **outbuffer, unsigned int length, float lvolume, float rvolume)
CMMNT 
CMMNT inbuffer  = r0
CMMNT outbuffer = r1
CMMNT length    = r2
CMMNT lvolume   = s0 (or r3 if using softfp)
CMMNT rvolume   = s1 (or stack if using softfp)
CMMNT
FUNC(FMOD_DSP_Connection_MixStereoToStereo_Neon)

    push {r4-r5, lr}                          CMMNT Preserve ARM registers we will use (must preserve r4-r11 if used)
    vpush {s16-s19}                           CMMNT Preserve Neon registers we will use (must preserve s16-s31 if used)

    ldr r4, [r0]                              CMMNT Get access to the inbuffer
    ldr r5, [r1]                              CMMNT Get access to the outbuffer
ifdef(`SOFTFP', `
    vmov s0, r3                               CMMNT (softfp) Move lvolume to Neon
    vldr.32 s1, [sp, #28]                     CMMNT (softfp) Load rvolume from the stack [4 bytes * (3 ARM + 4 Neon) = 28]
')

    vmov d1, d0                               CMMNT Dupe volumes to make a vector4

    ALIGN(4)                                  CMMNT Align loop start to 16 byte offset (2 ^ 4 = 16) 
LABEL(STOS_LOOP)

    vld1.32 {q1, q2}, [r5 VLDN_ALIGN(128)]    CMMNT Load outbuffer
    vld1.32 {q3, q4}, [r4 VLDN_ALIGN(128)]!   CMMNT Load inbuffer, update inbuffer ptr
    vmla.f32 q1, q3, q0                       CMMNT outbuffer = outbuffer + inbuffer * volume
    subs r2, r2, #1                           CMMNT Decrement input length count, setting status Z bit (result == zero) 
    vmla.f32 q2, q4, q0                       CMMNT outbuffer = outbuffer + inbuffer * volume
    vst1.32 {q1, q2}, [r5 VLDN_ALIGN(128)]!   CMMNT Store outbuffer back into memory, updates outbuffer ptr

    bne STOS_LOOP                             CMMNT Check Z bit, loop if we still have inputs to process

    str r4, [r0]                              CMMNT Write updated inbuffer to memory
    str r5, [r1]                              CMMNT Write updated outbuffer to memory

    vpop {s16-s19}                            CMMNT Restore Neon registers we used
    pop {r4-r5, pc}                           CMMNT Restore ARM registers we used, change pc to return address
	ENDFUNC

') dnl@ NEON


	ifdef(`MSASM', `END',)