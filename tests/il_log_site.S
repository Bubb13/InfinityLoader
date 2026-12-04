# GAS/SysV twin of il_log_site.asm: (stream, format, level, message) stay in rdi, rsi, rdx, rcx for the call.
	.intel_syntax noprefix
	.text
	.globl il_log_site
il_log_site:
	sub rsp, 8 # 16-byte alignment for the call
	jmp after_log_magic
	.ascii "IL-E2E-SDLLOG-1\0" # 16 bytes
after_log_magic:
	call il_log
	add rsp, 8
	ret
	.section .note.GNU-stack, "", @progbits
