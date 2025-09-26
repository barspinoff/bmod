.686
.xmm
.model flat, C

.code

public FMOD_DSP_Connection_MixMonoToStereo_SIMD
FMOD_DSP_Connection_MixMonoToStereo_SIMD proc inbuffer: DWORD, outbuffer: DWORD, _length: DWORD, lvolume: DWORD, rvolume: DWORD

                push    eax
                push    ebx
                push    ecx
                push    edx
                push    esi
                push    edi
				
                mov     esi, inbuffer
                mov     edi, outbuffer
                movss   xmm0, lvolume
                movss   xmm1, rvolume
                shufps  xmm0, xmm0, 0
                shufps  xmm1, xmm1, 0
                unpcklps xmm0, xmm1
                mov     edx, _length
                mov     ecx, edx
                shr     ecx, 2
                test    ecx, ecx
                je      short mixloopMtoSrolledstart

mixloopMtoSunrolled:
                movups  xmm1, xmmword ptr [esi]
                movaps  xmm2, xmm1
                movaps  xmm3, xmmword ptr [edi]
                movaps  xmm4, xmmword ptr [edi+16]
                unpcklps xmm1, xmm1
                unpckhps xmm2, xmm2
                mulps   xmm1, xmm0
                mulps   xmm2, xmm0
                addps   xmm3, xmm1
                addps   xmm4, xmm2
                movaps  xmmword ptr [edi], xmm3
                movaps  xmmword ptr [edi+16], xmm4
                add     edi, 32
                add     esi, 16
                dec     ecx
                jnz     mixloopMtoSunrolled

mixloopMtoSrolledstart:
                mov     ecx, edx
                and     ecx, 3
                test    ecx, ecx
                je      short mixMtoSdone

mixloopMtoSrolled:
                movss   xmm1, dword ptr [esi]
                movss   xmm2, xmm1
                movss   xmm3, dword ptr [edi]
                movss   xmm4, dword ptr [edi+4]
                mulss   xmm1, lvolume
                mulss   xmm2, rvolume
                addss   xmm3, xmm1
                addss   xmm4, xmm2
                movss   dword ptr [edi], xmm3
                movss   dword ptr [edi+4], xmm4
                add     edi, 8
                add     esi, 4
                dec     ecx
                jnz     mixloopMtoSrolled

mixMtoSdone:
                pop     edi
                pop     esi
                pop     edx
                pop     ecx
                pop     ebx
                pop     eax
				
				ret
				
FMOD_DSP_Connection_MixMonoToStereo_SIMD endp


public FMOD_DSP_Connection_MixStereoToStereo_SIMD
FMOD_DSP_Connection_MixStereoToStereo_SIMD proc inbuffer: DWORD, outbuffer: DWORD, _length: DWORD, lvolume: DWORD, rvolume: DWORD

                push    eax
                push    ebx
                push    ecx
                push    edx
                push    esi
                push    edi
				
                mov     esi, inbuffer
                mov     edi, outbuffer
                movss   xmm0, lvolume
                movss   xmm1, rvolume
                shufps  xmm0, xmm0, 0
                shufps  xmm1, xmm1, 0
                unpcklps xmm0, xmm1
                mov     edx, _length
                mov     ecx, edx
                shr     ecx, 2
                test    ecx, ecx
                je      short mixloopStoSrolledstart

mixloopStoSunrolled:
                movups  xmm1, xmmword ptr [esi]
                movups  xmm2, xmmword ptr [esi+16]
                movaps  xmm3, xmmword ptr [edi]
                movaps  xmm4, xmmword ptr [edi+16]
                mulps   xmm1, xmm0
                mulps   xmm2, xmm0
                addps   xmm3, xmm1
                addps   xmm4, xmm2
                movaps  xmmword ptr [edi], xmm3
                movaps  xmmword ptr [edi+16], xmm4
                add     edi, 32
                add     esi, 32
                dec     ecx
                jnz     mixloopStoSunrolled

mixloopStoSrolledstart:
                mov     ecx, edx
                and     ecx, 3
                test    ecx, ecx
                je      short mixStoSdone

mixloopStoSrolled:
                movss   xmm1, dword ptr [esi]
                movss   xmm2, dword ptr [esi+4]
                movss   xmm3, dword ptr [edi]
                movss   xmm4, dword ptr [edi+4]
                mulss   xmm1, lvolume
                mulss   xmm2, rvolume
                addss   xmm3, xmm1
                addss   xmm4, xmm2
                movss   dword ptr [edi], xmm3
                movss   dword ptr [edi+4], xmm4
                add     edi, 8
                add     esi, 8
                dec     ecx
                jnz     mixloopStoSrolled

mixStoSdone:
                pop     edi
                pop     esi
                pop     edx
                pop     ecx
                pop     ebx
                pop     eax
				
				ret
				
FMOD_DSP_Connection_MixStereoToStereo_SIMD endp


public FMOD_DSP_Connection_MixMonoTo5_1_SIMD
FMOD_DSP_Connection_MixMonoTo5_1_SIMD proc inbuffer: DWORD, outbuffer: DWORD, _length: DWORD, volume0to3: DWORD, volume4to1: DWORD, volume2to5: DWORD

                push    eax
                push    ebx
                push    ecx
                push    edx
                push    esi
                push    edi
				
                mov     esi, inbuffer
                mov     edi, outbuffer
                mov     edx, _length
                mov     ecx, edx
                mov     eax, volume0to3
                movups  xmm0, xmmword ptr [eax]
                mov     eax, volume4to1
                movups  xmm1, xmmword ptr [eax]
                mov     eax, volume2to5
                movups  xmm2, xmmword ptr [eax]
                shr     ecx, 2
                test    ecx, ecx
                je      mixloopMto51rolledstart

mixloopMto51unrolled:
                movss   xmm3, dword ptr [esi]
                movlps  xmm4, qword ptr [esi]
                shufps  xmm3, xmm3, 0
                shufps  xmm4, xmm4, 80
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi]
                addps   xmm4, xmmword ptr [edi+16]
                movaps  xmmword ptr [edi], xmm3
                movaps  xmmword ptr [edi+16], xmm4
                movss   xmm3, dword ptr [esi+4]
                movss   xmm4, dword ptr [esi+8]
                shufps  xmm3, xmm3, 0
                shufps  xmm4, xmm4, 0
                mulps   xmm3, xmm2
                mulps   xmm4, xmm0
                addps   xmm3, xmmword ptr [edi+32]
                addps   xmm4, xmmword ptr [edi+48]
                movaps  xmmword ptr [edi+32], xmm3
                movaps  xmmword ptr [edi+48], xmm4
                movlps  xmm3, qword ptr [esi+8]
                movss   xmm4, dword ptr [esi+12]
                shufps  xmm3, xmm3, 80
                shufps  xmm4, xmm4, 0
                mulps   xmm3, xmm1
                mulps   xmm4, xmm2
                addps   xmm3, xmmword ptr [edi+64]
                addps   xmm4, xmmword ptr [edi+80]
                movaps  xmmword ptr [edi+64], xmm3
                movaps  xmmword ptr [edi+80], xmm4
                add     edi, 96
                add     esi, 16
                dec     ecx
                jnz     mixloopMto51unrolled

mixloopMto51rolledstart:
                mov     ecx, ebp
                and     ecx, 3
                test    ecx, ecx
                je      short mixMto51done

mixloopMto51rolled:
                movss   xmm3, dword ptr [esi]
                shufps  xmm3, xmm3, 0
                movups  xmm4, xmmword ptr [edi]
                mulps   xmm3, xmm0
                addps   xmm4, xmm3
                movups  xmmword ptr [edi], xmm4
                movlps  xmm3, qword ptr [esi]
                shufps  xmm3, xmm3, 80
                movlps  xmm4, qword ptr [edi+16]
                mulps   xmm3, xmm1
                addps   xmm4, xmm3
                movlps  qword ptr [edi+16], xmm4
                add     edi, 24
                add     esi, 4
                dec     ecx
                jnz     mixloopMto51rolled

mixMto51done:
                pop     edi
                pop     esi
                pop     edx
                pop     ecx
                pop     ebx
                pop     eax
				
				ret
				
FMOD_DSP_Connection_MixMonoTo5_1_SIMD endp


public FMOD_DSP_Connection_Mix5_1To5_1_SIMD
FMOD_DSP_Connection_Mix5_1To5_1_SIMD proc inbuffer: DWORD, outbuffer: DWORD, _length: DWORD, volume0to3: DWORD, volume4to1: DWORD, volume2to5: DWORD

                push    eax
                push    ebx
                push    ecx
                push    edx
                push    esi
                push    edi

                mov     esi, inbuffer
                mov     edi, outbuffer
                mov     edx, _length
                mov     ecx, edx
                mov     eax, volume0to3
                movups  xmm0, xmmword ptr [eax]
                mov     eax, volume4to1
                movups  xmm1, xmmword ptr [eax]
                mov     eax, volume2to5
                movups  xmm2, xmmword ptr [eax]
                shr     ecx, 2
                test    ecx, ecx
                je      mixloop51to51rolledstart

mixloop51to51unrolled:
                movaps  xmm3, xmmword ptr [esi]
                movaps  xmm4, xmmword ptr [esi+16]
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi]
                addps   xmm4, xmmword ptr [edi+16]
                movaps  xmmword ptr [edi], xmm3
                movaps  xmmword ptr [edi+16], xmm4
                movaps  xmm3, xmmword ptr [esi+32]
                movaps  xmm4, xmmword ptr [esi+48]
                mulps   xmm3, xmm2
                mulps   xmm4, xmm0
                addps   xmm3, xmmword ptr [edi+32]
                addps   xmm4, xmmword ptr [edi+48]
                movaps  xmmword ptr [edi+32], xmm3
                movaps  xmmword ptr [edi+48], xmm4
                movaps  xmm3, xmmword ptr [esi+64]
                movaps  xmm4, xmmword ptr [esi+80]
                mulps   xmm3, xmm1
                mulps   xmm4, xmm2
                addps   xmm3, xmmword ptr [edi+64]
                addps   xmm4, xmmword ptr [edi+80]
                movaps  xmmword ptr [edi+64], xmm3
                movaps  xmmword ptr [edi+80], xmm4
                add     edi, 96
                add     esi, 96
                dec     ecx
                jnz     mixloop51to51unrolled

mixloop51to51rolledstart:
                mov     ecx, ebp
                and     ecx, 3
                test    ecx, ecx
                je      short mix51to51done

mixloop51to51rolled:
                movups  xmm3, xmmword ptr [esi]
                movups  xmm4, xmmword ptr [edi]
                mulps   xmm3, xmm0
                addps   xmm4, xmm3
                movups  xmmword ptr [edi], xmm4
                movlps  xmm3, qword ptr [esi+16]
                movlps  xmm4, qword ptr [edi+16]
                mulps   xmm3, xmm1
                addps   xmm4, xmm3
                movlps  qword ptr [edi+16], xmm4
                add     edi, 24
                add     esi, 24
                dec     ecx
                jnz     mixloop51to51rolled

mix51to51done:
                pop     edi
                pop     esi
                pop     edx
                pop     ecx
                pop     ebx
                pop     eax
				
				ret
				
FMOD_DSP_Connection_Mix5_1To5_1_SIMD endp


public FMOD_DSP_Connection_MixMonoTo7_1_SIMD
FMOD_DSP_Connection_MixMonoTo7_1_SIMD proc inbuffer: DWORD, outbuffer: DWORD, _length: DWORD, volume0to3: DWORD, volume4to7: DWORD

                push    eax
                push    ebx
                push    ecx
                push    edx
                push    esi
                push    edi

                mov     esi, inbuffer
                mov     edi, outbuffer
                mov     edx, _length
                mov     ecx, edx
                mov     eax, volume0to3
                movups  xmm0, xmmword ptr [eax]
                mov     eax, volume4to7
                movups  xmm1, xmmword ptr [eax]
                shr     ecx, 2
                test    ecx, ecx
                je      mixloopMto71rolledstart

mixloopMto71unrolled:
                movss   xmm3, dword ptr [esi]
                shufps  xmm3, xmm3, 0
                movaps  xmm4, xmm3
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi]
                addps   xmm4, xmmword ptr [edi+16]
                movaps  xmmword ptr [edi], xmm3
                movaps  xmmword ptr [edi+16], xmm4
                movss   xmm3, dword ptr [esi+4]
                shufps  xmm3, xmm3, 0
                movaps  xmm4, xmm3
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi+32]
                addps   xmm4, xmmword ptr [edi+48]
                movaps  xmmword ptr [edi+32], xmm3
                movaps  xmmword ptr [edi+48], xmm4
                movss   xmm3, dword ptr [esi+8]
                shufps  xmm3, xmm3, 0
                movaps  xmm4, xmm3
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi+64]
                addps   xmm4, xmmword ptr [edi+80]
                movaps  xmmword ptr [edi+64], xmm3
                movaps  xmmword ptr [edi+80], xmm4
                movss   xmm3, dword ptr [esi+12]
                shufps  xmm3, xmm3, 0
                movaps  xmm4, xmm3
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi+96]
                addps   xmm4, xmmword ptr [edi+112]
                movaps  xmmword ptr [edi+96], xmm3
                movaps  xmmword ptr [edi+112], xmm4
                add     edi, 128
                add     esi, 16
                dec     ecx
                jnz     mixloopMto71unrolled

mixloopMto71rolledstart:
                mov     ecx, ebp
                and     ecx, 3
                test    ecx, ecx
                je      short mixMto71done

mixloopMto71rolled:
                movss   xmm3, dword ptr [esi]
                shufps  xmm3, xmm3, 0
                movaps  xmm4, xmm3
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi]
                addps   xmm4, xmmword ptr [edi+16]
                movaps  xmmword ptr [edi], xmm3
                movaps  xmmword ptr [edi+16], xmm4
                add     edi, 32
                add     esi, 4
                dec     ecx
                jnz     mixloopMto71rolled

mixMto71done:
                pop     edi
                pop     esi
                pop     edx
                pop     ecx
                pop     ebx
                pop     eax
				
				ret
				
FMOD_DSP_Connection_MixMonoTo7_1_SIMD endp


public FMOD_DSP_Connection_Mix7_1To7_1_SIMD
FMOD_DSP_Connection_Mix7_1To7_1_SIMD proc inbuffer: DWORD, outbuffer: DWORD, _length: DWORD, volume0to3: DWORD, volume4to7: DWORD

                push    eax
                push    ebx
                push    ecx
                push    edx
                push    esi
                push    edi
				
                mov     esi, inbuffer
                mov     edi, outbuffer
                mov     edx, _length
                mov     ecx, edx
                mov     eax, volume0to3
                movups  xmm0, xmmword ptr [eax]
                mov     eax, volume4to7
                movups  xmm1, xmmword ptr [eax]
                shr     ecx, 2
                test    ecx, ecx
                je      mixloop71to71rolledstart

mixloop71to71unrolled:
                movaps  xmm3, xmmword ptr [esi]
                movaps  xmm4, xmmword ptr [esi+16]
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi]
                addps   xmm4, xmmword ptr [edi+16]
                movaps  xmmword ptr [edi], xmm3
                movaps  xmmword ptr [edi+16], xmm4
                movaps  xmm3, xmmword ptr [esi+32]
                movaps  xmm4, xmmword ptr [esi+48]
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi+32]
                addps   xmm4, xmmword ptr [edi+48]
                movaps  xmmword ptr [edi+32], xmm3
                movaps  xmmword ptr [edi+48], xmm4
                movaps  xmm3, xmmword ptr [esi+64]
                movaps  xmm4, xmmword ptr [esi+80]
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi+64]
                addps   xmm4, xmmword ptr [edi+80]
                movaps  xmmword ptr [edi+64], xmm3
                movaps  xmmword ptr [edi+80], xmm4
                movaps  xmm3, xmmword ptr [esi+96]
                movaps  xmm4, xmmword ptr [esi+112]
                mulps   xmm3, xmm0
                mulps   xmm4, xmm1
                addps   xmm3, xmmword ptr [edi+96]
                addps   xmm4, xmmword ptr [edi+112]
                movaps  xmmword ptr [edi+96], xmm3
                movaps  xmmword ptr [edi+112], xmm4
                add     edi, 128
                add     esi, 128
                dec     ecx
                jnz     mixloop71to71unrolled

mixloop71to71rolledstart:
                mov     ecx, ebp
                and     ecx, 3
                test    ecx, ecx
                je      short mix71to71done

mixloop71to71rolled:
                movups  xmm3, xmmword ptr [esi]
                movups  xmm4, xmmword ptr [edi]
                mulps   xmm3, xmm0
                addps   xmm4, xmm3
                movups  xmmword ptr [edi], xmm4
                movups  xmm3, xmmword ptr [esi+16]
                movups  xmm4, xmmword ptr [edi+16]
                mulps   xmm3, xmm1
                addps   xmm4, xmm3
                movups  xmmword ptr [edi+16], xmm4
                add     edi, 32
                add     esi, 32
                dec     ecx
                jnz     mixloop71to71rolled

mix71to71done:
                pop     edi
                pop     esi
                pop     edx
                pop     ecx
                pop     ebx
                pop     eax
				
				ret
				
FMOD_DSP_Connection_Mix7_1To7_1_SIMD endp


end
