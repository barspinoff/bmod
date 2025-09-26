.686
.xmm
.model flat, C

.code

public FMOD_DSP_Distortion_SIMD
FMOD_DSP_Distortion_SIMD proc inbuffer: DWORD, outbuffer: DWORD, len: DWORD, inchannels: DWORD, outchannels: DWORD, k: DWORD

	push eax
	push ebx
	push ecx
	push edx
	push esi
	push edi
	mov esi, inbuffer
	mov edi, outbuffer
	mov eax, 7FFFFFFFh
	movd xmm0, eax
	shufps xmm0, xmm0, 0
	movss xmm1, k
	shufps xmm1, xmm1, 0
	movaps xmm2, xmm1
	mov eax, 3F800000h
	movd xmm5, eax
	shufps xmm5, xmm5, 0
	addps xmm2, xmm5
	mov edx, len
	imul edx, inchannels
	mov ecx, edx
	shr ecx, 3
	test ecx, ecx
	jz short distortionlooprolledstart

	distortionloopunrolled: 
	movups xmm3, xmmword ptr [esi]
	movups xmm4, xmm3
	andps xmm3, xmm0
	mulps xmm3, xmm1
	addps xmm3, xmm5
	rcpps xmm3, xmm3
	mulps xmm4, xmm2
	mulps xmm4, xmm3
	movups xmmword ptr [edi], xmm4
	movups xmm6, xmmword ptr [esi+16]
	movups xmm7, xmm6
	andps xmm6, xmm0
	mulps xmm6, xmm1
	addps xmm6, xmm5
	rcpps xmm6, xmm6
	mulps xmm7, xmm2
	mulps xmm7, xmm6
	movups xmmword ptr [edi+16], xmm7
	add edi, 32
	add esi, 32
	dec ecx
	jnz distortionloopunrolled

	distortionlooprolledstart:
	xorps xmm3, xmm3
	mov ecx, edx
	and ecx, 7
	test ecx, ecx
	jz short distortiondone

	distortionlooprolled:
	movss xmm3, dword ptr [esi]
	movss xmm4, xmm3
	andps xmm3, xmm0
	mulss xmm3, xmm1
	addss xmm3, xmm5
	rcpss xmm3, xmm3
	mulss xmm4, xmm2
	mulss xmm4, xmm3
	movss dword ptr [edi], xmm4
	add edi, 4
	add esi, 4
	dec ecx
	jnz distortionlooprolled

	distortiondone:
	pop edi
	pop esi
	pop edx
	pop ecx
	pop ebx
	pop eax
	ret
FMOD_DSP_Distortion_SIMD endp

 end
