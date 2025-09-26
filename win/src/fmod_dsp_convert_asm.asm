.686
.xmm
.model flat, C

.code

public FMOD_DSP_Convert_FloatToPCM16
FMOD_DSP_Convert_FloatToPCM16 proc outbuffer: DWORD, inbuffer: DWORD, len: DWORD, destchannelstep: DWORD, srcchannelstep: DWORD, volume: DWORD

	push eax
	push ebx
	push ecx
	push edx
	push esi
	push edi

	mov esi, inbuffer
	mov edi, outbuffer
	mov eax, srcchannelstep
	shl eax, 2
	mov ebx, destchannelstep
	shl ebx, 1
	movss xmm4, volume
	shufps xmm4, xmm4, 0
	mov ecx, 0C7000000h
	movd xmm5, ecx
	shufps xmm5, xmm5, 0
	mov ecx, 47000000h
	movd xmm6, ecx
	shufps xmm6, xmm6, 0
	mov ecx, len
	shr ecx, 2
	test ecx, ecx
	jz convertf2int16rolledstart

	convertf2int16unrolled:
	movss xmm0, dword ptr [esi]
	movss xmm1, dword ptr [esi+eax]
	lea esi, [esi+eax*2]
	movss xmm2, dword ptr [esi]
	movss xmm3, dword ptr [esi+eax]
	lea esi, [esi+eax*2]
	unpcklps xmm0, xmm1
	unpcklps xmm2, xmm3
	shufps xmm0, xmm2, 68
	mulps xmm0, xmm4
	movhlps xmm1, xmm0
	cvttps2pi mm0, xmm0
	cvttps2pi mm1, xmm1
	packssdw mm0, mm0
	packssdw mm1, mm1
	movd edx, mm0
	mov [edi], dl
	mov [edi+1], dh
	shr edx, 16 ; pick high word
	mov [edi+ebx], dl
	mov [edi+ebx+1], dh
	lea edi, [edi+ebx*2]
	movd edx, mm1
	mov [edi], dl
	mov [edi+1], dh
	shr edx, 16 ; pick high word
	mov [edi+ebx], dl
	mov [edi+ebx+1], dh
	lea edi, [edi+ebx*2]
	dec ecx
	jnz convertf2int16unrolled

	convertf2int16rolledstart:
	mov ecx, [ebp+arg_8]
	and ecx, 3
	test ecx, ecx
	jz convertf2int16done

	convertf2int16rolled:
	movss xmm0, dword ptr [esi]
	mulps xmm0, xmm4
	cvttps2pi mm0, xmm0
	packssdw mm0, mm0
	movd edx, mm0
	mov [edi], dl
	mov [edi+1], dh
	add edi, ebx
	add esi, eax
	dec ecx
	jnz convertf2int16rolled

	convertf2int16done:
	emms
	pop edi
	pop esi
	pop edx
	pop ecx
	pop ebx
	pop eax
	ret

FMOD_DSP_Convert_FloatToPCM16 endp

end
