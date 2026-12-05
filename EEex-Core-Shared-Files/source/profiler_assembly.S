# Linux twin of profiler_assembly.asm: Profiler_Trace() plants this as a traced function's return address. It keeps the
# SysV return registers (rax, rdx, xmm0, xmm1) and the other volatile ones across Profiler_GetCurReturn(), which
# returns the real return address.
	.intel_syntax noprefix
	.text
	.globl Profiler_Return
	.hidden Profiler_Return
	.type Profiler_Return, @function
Profiler_Return:
	lea rsp, [rsp-128] # rsp is 16-aligned after the traced function's ret, so the call below is aligned too
	movdqu [rsp+104], xmm0
	movdqu [rsp+88], xmm1
	mov [rsp+80], rax
	mov [rsp+72], rcx
	mov [rsp+64], rdx
	mov [rsp+56], rsi
	mov [rsp+48], rdi
	mov [rsp+40], r8
	mov [rsp+32], r9
	mov [rsp+24], r10
	mov [rsp+16], r11

	call Profiler_GetCurReturn
	mov [rsp+120], rax

	movdqu xmm0, [rsp+104]
	movdqu xmm1, [rsp+88]
	mov rax, [rsp+80]
	mov rcx, [rsp+72]
	mov rdx, [rsp+64]
	mov rsi, [rsp+56]
	mov rdi, [rsp+48]
	mov r8, [rsp+40]
	mov r9, [rsp+32]
	mov r10, [rsp+24]
	mov r11, [rsp+16]

	lea rsp, [rsp+128]
	jmp [rsp-8]
	.size Profiler_Return, .-Profiler_Return
	.section .note.GNU-stack,"",@progbits
