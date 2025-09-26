.686p
.mmx
.model flat, C

extrn _FMOD_Mpeg_DecWin:dword

.data
pcm_scale       dd 32767.0


.code

public FMOD_Mpeg_Synth_FPU
FMOD_Mpeg_Synth_FPU proc b0: DWORD, bo1: DWORD, numchannels: DWORD, samps: DWORD

                push    eax
                push    ebx
                push    ecx
                push    edx
                push    esi
                push    edi
                push    eax
				
                mov     eax, bo1
                shl     eax, 2
                mov     edi, numchannels
                shl     edi, 1
                mov     ebx, _FMOD_Mpeg_DecWin
                add     ebx, 64
                mov     esi, b0
                sub     ebx, eax
                mov     edx, samps
                mov     ecx, 16

loop1:
                fld     dword ptr [ebx]
                fmul    dword ptr [esi]
                fld     dword ptr [ebx+8]
                fmul    dword ptr [esi+8]
                fld     dword ptr [ebx+16]
                fmul    dword ptr [esi+16]
                fld     dword ptr [ebx+24]
                fmul    dword ptr [esi+24]
                fld     dword ptr [ebx+32]
                fmul    dword ptr [esi+32]
                fld     dword ptr [ebx+40]
                fmul    dword ptr [esi+40]
                fld     dword ptr [ebx+48]
                fmul    dword ptr [esi+48]
                fld     dword ptr [ebx+56]
                fmul    dword ptr [esi+56]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fld     dword ptr [ebx+4]
                fmul    dword ptr [esi+4]
                fld     dword ptr [ebx+12]
                fmul    dword ptr [esi+12]
                fld     dword ptr [ebx+20]
                fmul    dword ptr [esi+20]
                fld     dword ptr [ebx+28]
                fmul    dword ptr [esi+28]
                fxch    st(3)
                fsubp   st(7), st
                fsubp   st(5), st
                fsubp   st(3), st
                fsubp   st(1), st
                fld     dword ptr [ebx+36]
                fmul    dword ptr [esi+36]
                fld     dword ptr [ebx+44]
                fmul    dword ptr [esi+44]
                fld     dword ptr [ebx+52]
                fmul    dword ptr [esi+52]
                fld     dword ptr [ebx+60]
                fmul    dword ptr [esi+60]
                fxch    st(3)
                fsubp   st(7), st
                fsubp   st(5), st
                fsubp   st(3), st
                fsubp   st(1), st
                fxch    st(2)
                faddp   st(3), st
                faddp   st(1), st
                add     ebx, 128
                faddp   st(1), st
                add     esi, 64
                fmul    pcm_scale
                fistp   dword ptr [esp-4]
                mov     eax, [esp-4]
                cmp     eax, 7FFFh
                jle     short noposclip
                mov     eax, 7FFFh

noposclip:
                cmp     eax, 0FFFF8000h
                jge     short nonegclip
                mov     eax, 0FFFF8000h

nonegclip:
                mov     [edx], ax
                add     edx, edi
                dec     ecx
                jnz     loop1
                fld     dword ptr [ebx]
                fmul    dword ptr [esi]
                fld     dword ptr [ebx+8]
                fmul    dword ptr [esi+8]
                fld     dword ptr [ebx+16]
                fmul    dword ptr [esi+16]
                fld     dword ptr [ebx+24]
                fmul    dword ptr [esi+24]
                fld     dword ptr [ebx+32]
                fmul    dword ptr [esi+32]
                fld     dword ptr [ebx+40]
                fmul    dword ptr [esi+40]
                fld     dword ptr [ebx+48]
                fmul    dword ptr [esi+48]
                fld     dword ptr [ebx+56]
                fmul    dword ptr [esi+56]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fxch    st(2)
                faddp   st(3), st
                faddp   st(1), st
                faddp   st(1), st
                fmul    pcm_scale
                fistp   [esp-4]
                mov     eax, [esp-4]
                cmp     eax, 7FFFh
                jle     short noposclip2
                mov     eax, 7FFFh

noposclip2:
                cmp     eax, 0FFFF8000h
                jge     short nonegclip2
                mov     eax, 0FFFF8000h

nonegclip2:
                mov     [edx], ax
                mov     eax, bo1
                sub     ebx, 128
                sub     esi, 64
                mov     ecx, 16
                lea     ebx, [ebx+eax*8]
                dec     ecx
                add     edx, edi

loop2:
                fld     dword ptr [ebx-4]
                fmul    dword ptr [esi]
                fld     dword ptr [ebx-8]
                fmul    dword ptr [esi+4]
                fld     dword ptr [ebx-12]
                fmul    dword ptr [esi+8]
                fld     dword ptr [ebx-16]
                fmul    dword ptr [esi+12]
                fld     dword ptr [ebx-20]
                fmul    dword ptr [esi+16]
                fld     dword ptr [ebx-24]
                fmul    dword ptr [esi+20]
                fld     dword ptr [ebx-28]
                fmul    dword ptr [esi+24]
                fld     dword ptr [ebx-32]
                fmul    dword ptr [esi+28]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fld     dword ptr [ebx-36]
                fmul    dword ptr [esi+32]
                fld     dword ptr [ebx-40]
                fmul    dword ptr [esi+36]
                fld     dword ptr [ebx-44]
                fmul    dword ptr [esi+40]
                fld     dword ptr [ebx-48]
                fmul    dword ptr [esi+44]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fld     dword ptr [ebx-52]
                fmul    dword ptr [esi+48]
                fld     dword ptr [ebx-56]
                fmul    dword ptr [esi+52]
                fld     dword ptr [ebx-60]
                fmul    dword ptr [esi+56]
                fld     dword ptr [ebx]
                fmul    dword ptr [esi+60]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fxch    st(2)
                faddp   st(3), st
                faddp   st(1), st
                sub     ebx, 128
                faddp   st(1), st
                sub     esi, 64
                fchs
                fmul    pcm_scale
                fistp   dword ptr [esp-4]
                mov     eax, [esp-4]
                cmp     eax, 7FFFh
                jle     short noposclip3
                mov     eax, 7FFFh

noposclip3:
                cmp     eax, 0FFFF8000h
                jge     short nonegclip3
                mov     eax, 0FFFF8000h

nonegclip3:
                mov     [edx], ax
                add     edx, edi
                dec     ecx
                jnz     loop2
                pop     eax
                pop     edi
                pop     esi
                pop     edx
                pop     ecx
                pop     ebx
                pop     eax
				
				ret
				
FMOD_Mpeg_Synth_FPU endp


public FMOD_Mpeg_Synth_FPU_Float
FMOD_Mpeg_Synth_FPU_Float proc b0: DWORD, bo1: DWORD, numchannels: DWORD, samps: DWORD

                push    eax
                push    ebx
                push    ecx
                push    edx
                push    esi
                push    edi
				
                mov     eax, bo1
                shl     eax, 2
                mov     edi, numchannels
                shl     edi, 2
                mov     ebx, ds:_FMOD_Mpeg_DecWin
                add     ebx, 64
                mov     esi, b0
                sub     ebx, eax
                mov     edx, samps
                mov     ecx, 16

loop1_f:
                fld     dword ptr [ebx]
                fmul    dword ptr [esi]
                fld     dword ptr [ebx+8]
                fmul    dword ptr [esi+8]
                fld     dword ptr [ebx+16]
                fmul    dword ptr [esi+16]
                fld     dword ptr [ebx+24]
                fmul    dword ptr [esi+24]
                fld     dword ptr [ebx+32]
                fmul    dword ptr [esi+32]
                fld     dword ptr [ebx+40]
                fmul    dword ptr [esi+40]
                fld     dword ptr [ebx+48]
                fmul    dword ptr [esi+48]
                fld     dword ptr [ebx+56]
                fmul    dword ptr [esi+56]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fld     dword ptr [ebx+4]
                fmul    dword ptr [esi+4]
                fld     dword ptr [ebx+12]
                fmul    dword ptr [esi+12]
                fld     dword ptr [ebx+20]
                fmul    dword ptr [esi+20]
                fld     dword ptr [ebx+28]
                fmul    dword ptr [esi+28]
                fxch    st(3)
                fsubp   st(7), st
                fsubp   st(5), st
                fsubp   st(3), st
                fsubp   st(1), st
                fld     dword ptr [ebx+36]
                fmul    dword ptr [esi+36]
                fld     dword ptr [ebx+44]
                fmul    dword ptr [esi+44]
                fld     dword ptr [ebx+52]
                fmul    dword ptr [esi+52]
                fld     dword ptr [ebx+60]
                fmul    dword ptr [esi+60]
                fxch    st(3)
                fsubp   st(7), st
                fsubp   st(5), st
                fsubp   st(3), st
                fsubp   st(1), st
                fxch    st(2)
                faddp   st(3), st
                faddp   st(1), st
                add     ebx, 128
                faddp   st(1), st
                add     esi, 64
                fstp    dword ptr [edx]
                add     edx, edi
                dec     ecx
                jnz     loop1_f
                fld     dword ptr [ebx]
                fmul    dword ptr [esi]
                fld     dword ptr [ebx+8]
                fmul    dword ptr [esi+8]
                fld     dword ptr [ebx+16]
                fmul    dword ptr [esi+16]
                fld     dword ptr [ebx+24]
                fmul    dword ptr [esi+24]
                fld     dword ptr [ebx+32]
                fmul    dword ptr [esi+32]
                fld     dword ptr [ebx+40]
                fmul    dword ptr [esi+40]
                fld     dword ptr [ebx+48]
                fmul    dword ptr [esi+48]
                fld     dword ptr [ebx+56]
                fmul    dword ptr [esi+56]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fxch    st(2)
                faddp   st(3), st
                faddp   st(1), st
                faddp   st(1), st
                fstp    dword ptr [edx]
                mov     eax, bo1
                sub     ebx, 128
                sub     esi, 64
                mov     ecx, 16
                lea     ebx, [ebx+eax*8]
                dec     ecx
                add     edx, edi

loop2_f:
                fld     dword ptr [ebx-4]
                fmul    dword ptr [esi]
                fld     dword ptr [ebx-8]
                fmul    dword ptr [esi+4]
                fld     dword ptr [ebx-12]
                fmul    dword ptr [esi+8]
                fld     dword ptr [ebx-16]
                fmul    dword ptr [esi+12]
                fld     dword ptr [ebx-20]
                fmul    dword ptr [esi+16]
                fld     dword ptr [ebx-24]
                fmul    dword ptr [esi+20]
                fld     dword ptr [ebx-28]
                fmul    dword ptr [esi+24]
                fld     dword ptr [ebx-32]
                fmul    dword ptr [esi+28]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fld     dword ptr [ebx-36]
                fmul    dword ptr [esi+32]
                fld     dword ptr [ebx-40]
                fmul    dword ptr [esi+36]
                fld     dword ptr [ebx-44]
                fmul    dword ptr [esi+40]
                fld     dword ptr [ebx-48]
                fmul    dword ptr [esi+44]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fld     dword ptr [ebx-52]
                fmul    dword ptr [esi+48]
                fld     dword ptr [ebx-56]
                fmul    dword ptr [esi+52]
                fld     dword ptr [ebx-60]
                fmul    dword ptr [esi+56]
                fld     dword ptr [ebx]
                fmul    dword ptr [esi+60]
                fxch    st(3)
                faddp   st(7), st
                faddp   st(5), st
                faddp   st(3), st
                faddp   st(1), st
                fxch    st(2)
                faddp   st(3), st
                faddp   st(1), st
                sub     ebx, 128
                faddp   st(1), st
                sub     esi, 64
                fchs
                fstp    dword ptr [edx]
                add     edx, edi
                dec     ecx
                jnz     loop2_f
				
                pop     edi
                pop     esi
                pop     edx
                pop     ecx
                pop     ebx
                pop     eax
				
				ret
				
FMOD_Mpeg_Synth_FPU_Float endp


end
