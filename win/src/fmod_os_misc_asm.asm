.686
.model flat, C

.code

public FMOD_OS_SupportsSSE
FMOD_OS_SupportsSSE proc 

	push ebx
	push ecx
	push edx
	push esi
	push edi
	
	mov eax, 1
	cpuid
	
	test edx, 2000000h ; 25 bit
	
	jnz short SSEFound
	mov eax, 0
	jmp SSETestEnd
	
	SSEFound:
	mov eax, 1
	
	SSETestEnd:
	
	pop edi
	pop esi
	pop edx
	pop ecx
	pop ebx
	ret
FMOD_OS_SupportsSSE endp

 end
