
.686
.xmm
.model flat, C

.code

public FMOD_Resampler_Linear_PCM16_Mono
FMOD_Resampler_Linear_PCM16_Mono proc _out: DWORD, outlength: DWORD, src: DWORD, position: DWORD, speed: DWORD

	push eax
	push ebx
	push ecx
	push edx
	push esi
	push edi
					
	mov eax, position
	mov eax, [eax]
	mov esi, src
	shr esi, 1
	mov ebx, position
	add esi, [ebx+4]
	mov edx, speed
	mov edx, [edx+4]
	mov ebx, speed
	mov ebx, [ebx]
	mov edi, _out
	mov ecx, outlength
					
	push ebp
	sub esp, 160				; 144 + align to 16
	mov ebp, esp
	and esp, 0FFFFFFF0h
	mov [esp+144], ebp
	mov ebp, 3F800000h
	mov dword ptr [esp+128], ebp
	mov dword ptr [esp+132], ebp
	mov dword ptr [esp+136], ebp
	mov dword ptr [esp+140], ebp
	mov ebp, 38000000h
	mov dword ptr [esp+96], ebp
	mov dword ptr [esp+100], ebp
	mov dword ptr [esp+104], ebp
	mov dword ptr [esp+108], ebp
	mov ebp, 30000000h
	mov dword ptr [esp+112], ebp
	mov dword ptr [esp+116], ebp
	mov dword ptr [esp+120], ebp
	mov dword ptr [esp+124], ebp
					
	xorps xmm0, xmm0
	movups xmmword ptr [esp], xmm0
	movups xmmword ptr [esp+16], xmm0
	movups xmmword ptr [esp+32], xmm0
	movups xmmword ptr [esp+48], xmm0
	movups xmmword ptr [esp+64], xmm0
	movups xmmword ptr [esp+80], xmm0
	shr ecx, 2
	test ecx, ecx
	jz resample16Mrolledstart

	resample16Munrolled:
	movsx ebp, word ptr [esi+esi]
	mov dword ptr [esp], ebp
	movsx ebp, word ptr [esi+esi+2]
	mov dword ptr [esp+32], ebp
	mov ebp, eax
	shr ebp, 1
	mov dword ptr [esp+64], ebp
	add eax, ebx
	adc esi, edx
	movsx ebp, word ptr [esi+esi]
	mov dword ptr [esp+16], ebp
	movsx ebp, word ptr [esi+esi+2]
	mov dword ptr [esp+48], ebp
	mov ebp, eax
	shr ebp, 1
	mov dword ptr [esp+80], ebp
	add eax, ebx
	adc esi, edx
	movsx ebp, word ptr [esi+esi]
	mov dword ptr [esp+4], ebp
	movsx ebp, word ptr [esi+esi+2]
	mov dword ptr [esp+36], ebp
	mov ebp, eax
	shr ebp, 1
	mov dword ptr [esp+68], ebp
	add eax, ebx
	adc esi, edx
	movsx ebp, word ptr [esi+esi]
	mov dword ptr [esp+20], ebp
	movsx ebp, word ptr [esi+esi+2]
	mov dword ptr [esp+52], ebp
	mov ebp, eax
	shr ebp, 1
	mov dword ptr [esp+84], ebp
	add eax, ebx
	adc esi, edx
					
	cvtpi2ps xmm0, qword ptr [esp+]
	cvtpi2ps xmm1, qword ptr [esp+16]
	cvtpi2ps xmm2, qword ptr [esp+32]
	cvtpi2ps xmm3, qword ptr [esp+48]
	cvtpi2ps xmm4, qword ptr [esp+64]
	cvtpi2ps xmm5, qword ptr [esp+80]
	unpcklps xmm0, xmm1
	unpcklps xmm2, xmm3
	unpcklps xmm4, xmm5
	mulps xmm0, xmmword ptr [esp+96]
	mulps xmm2, xmmword ptr [esp+96]
	mulps xmm4, xmmword ptr [esp+112]
	movaps xmm6, xmmword ptr [esp+128]
	subps xmm6, xmm4
	mulps xmm2, xmm4
	mulps xmm0, xmm6
	addps xmm0, xmm2
	movups xmmword ptr [edi], xmm0
	add edi, 16
	dec ecx
	jnz resample16Munrolled

	resample16Mrolledstart:
	mov esp, [esp+144]
	add esp, 160
	pop ebp
	mov ecx, outlength
	push ebp
	sub esp, 160
	and esp, 0FFFFFFF0h
	and ecx, 3
	xorps xmm0, xmm0
	xorps xmm2, xmm2
	xorps xmm4, xmm4
	test ecx, ecx
	jz resample16Mdone

	resample16Mrolled:
	movsx ebp, word ptr [esi+esi]
	mov dword ptr [esp], ebp
	movsx ebp, word ptr [esi+esi+2]
	mov dword ptr [esp+32], ebp
	mov ebp, eax
	shr ebp, 1
	mov dword ptr [esp+64], ebp
	add eax, ebx
	adc esi, edx
	cvtsi2ss xmm0, dword ptr [esp]
	cvtsi2ss xmm2, dword ptr [esp+32]
	cvtsi2ss xmm4, dword ptr [esp+64]
	mulss xmm0, dword ptr [esp+96]
	mulss xmm2, dword ptr [esp+96]
	mulss xmm4, dword ptr [esp+112]
	movss xmm6, dword ptr [esp+128]
	subss xmm6, xmm4
	mulss xmm2, xmm4
	mulss xmm0, xmm6
	addss xmm0, xmm2
	movss dword ptr [edi], xmm0
	add edi, 4
	dec ecx
	jnz resample16Mrolled

	resample16Mdone:
	mov esp, [esp+144]
	add esp, 160
	pop ebp
	mov ecx, position
	mov [ecx], eax
	mov eax, src
	shr eax, 1
	sub esi, eax
	mov ecx, position
	mov [ecx+4], esi
					
	pop edi
	pop esi
	pop edx
	pop ecx
	pop ebx
	pop eax
					
	ret
				
FMOD_Resampler_Linear_PCM16_Mono endp


public FMOD_Resampler_Linear_PCM16_Stereo
FMOD_Resampler_Linear_PCM16_Stereo proc _out: DWORD, outlength: DWORD, src: DWORD, position: DWORD, speed: DWORD

	push eax
	push ebx
	push ecx
	push edx
	push esi
	push edi

	mov eax, position
	mov eax, [eax]
	mov esi, src
	shr esi, 2
	mov ebx, position
	add esi, [ebx+4]
	mov edx, speed
	mov edx, [edx+4]
	mov ebx, speed
	mov ebx, [ebx]
	mov edi, _out
	mov ecx, outlength
					
	push ebp
	sub esp, 160
	mov ebp, esp
	and esp, 0FFFFFFF0h
	mov [esp+144], ebp
	mov ebp, 3F800000h
	mov dword ptr [esp+128], ebp
	mov dword ptr [esp+132], ebp
	mov dword ptr [esp+136], ebp
	mov dword ptr [esp+140], ebp
	mov ebp, 38000000h
	mov dword ptr [esp+96], ebp
	mov dword ptr [esp+100], ebp
	mov dword ptr [esp+104], ebp
	mov dword ptr [esp+108], ebp
	mov ebp, 30000000h
	mov dword ptr [esp+112], ebp
	mov dword ptr [esp+116], ebp
	mov dword ptr [esp+120], ebp
	mov dword ptr [esp+124], ebp
					
	xorps xmm0, xmm0
	movups xmmword ptr [esp], xmm0
	movups xmmword ptr [esp+16], xmm0
	movups xmmword ptr [esp+32], xmm0
	movups xmmword ptr [esp+48], xmm0
	movups xmmword ptr [esp+64], xmm0
	movups xmmword ptr [esp+80], xmm0
	shr ecx, 1
	test ecx, ecx
	jz resample16Srolledstart

	resample16Sunrolled:
	movsx ebp, word ptr [esi*4]
	mov dword ptr [esp], ebp
	movsx ebp, word ptr [esi*4+2]
	mov dword ptr [esp+4], ebp
	movsx ebp, word ptr [esi*4+4]
	mov dword ptr [esp+32], ebp
	movsx ebp, word ptr [esi*4+6]
	mov dword ptr [esp+36], ebp
	mov ebp, eax
	shr ebp, 1
	mov dword ptr [esp+64], ebp
	mov dword ptr [esp+68], ebp
	add eax, ebx
	adc esi, edx
	movsx ebp, word ptr [esi*4]
	mov dword ptr [esp+16], ebp
	movsx ebp, word ptr [esi*4+2]
	mov dword ptr [esp+20], ebp
	movsx ebp, word ptr [esi*4+4]
	mov dword ptr [esp+48], ebp
	movsx ebp, word ptr [esi*4+6]
	mov dword ptr [esp+52], ebp
	mov ebp, eax
	shr ebp, 1
	mov dword ptr [esp+80], ebp
	mov dword ptr [esp+84], ebp
	add eax, ebx
	adc esi, edx
	cvtpi2ps xmm0, qword ptr [esp]
	cvtpi2ps xmm1, qword ptr [esp+16]
	cvtpi2ps xmm2, qword ptr [esp+32]
	cvtpi2ps xmm3, qword ptr [esp+48]
	cvtpi2ps xmm4, qword ptr [esp+64]
	cvtpi2ps xmm5, qword ptr [esp+80]
	shufps xmm0, xmm1, 68
	shufps xmm2, xmm3, 68
	shufps xmm4, xmm5, 68
	mulps xmm0, xmmword ptr [esp+96]
	mulps xmm2, xmmword ptr [esp+96]
	mulps xmm4, xmmword ptr [esp+112]
	movaps xmm6, xmmword ptr [esp+128]
	subps xmm6, xmm4
	mulps xmm2, xmm4
	mulps xmm0, xmm6
	addps xmm0, xmm2
	movups xmmword ptr [edi], xmm0
	add edi, 16
	dec ecx
	jnz resample16Sunrolled

	resample16Srolledstart:
	mov esp, [esp+144]
	add esp, 160
	pop ebp
	mov ecx, outlength
	push ebp
	sub esp, 160
	and esp, 0FFFFFFF0h
	and ecx, 1
	xorps xmm0, xmm0
	xorps xmm2, xmm2
	xorps xmm4, xmm4
	test ecx, ecx
	jz resample16Sdone

	resample16Srolled:
	movsx ebp, word ptr [esi*4]
	mov dword ptr [esp], ebp
	movsx ebp, word ptr [esi*4+2]
	mov dword ptr [esp+4], ebp
	movsx ebp, word ptr [esi*4+4]
	mov dword ptr [esp+32], ebp
	movsx ebp, word ptr [esi*4+6]
	mov dword ptr [esp+36], ebp
	mov ebp, eax
	shr ebp, 1
	mov dword ptr [esp+64], ebp
	mov dword ptr [esp+68], ebp
	add eax, ebx
	adc esi, edx
	cvtpi2ps xmm0, qword ptr [esp]
	cvtpi2ps xmm2, qword ptr [esp+32]
	cvtpi2ps xmm4, qword ptr [esp+64]
	mulps xmm0, [esp+96]
	mulps xmm2, [esp+96]
	mulps xmm4, [esp+112]
	movups xmm6, [esp+128]
	subps xmm6, xmm4
	mulps xmm2, xmm4
	mulps xmm0, xmm6
	addps xmm0, xmm2
	movlps qword ptr [edi], xmm0
	add edi, 8
	dec ecx
	jnz resample16Srolled

	resample16Sdone:
	mov esp, [esp+144]
	add esp, 160
	pop ebp
	mov ecx, position
	mov [ecx], eax
	mov eax, outlength
	shr eax, 2
	sub esi, eax
	mov ecx, position
	mov [ecx+4], esi
					
	pop edi
	pop esi
	pop edx
	pop ecx
	pop ebx
	pop eax

	ret

FMOD_Resampler_Linear_PCM16_Stereo endp


end
