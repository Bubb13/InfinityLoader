# GAS/SysV twin of il_patch_site.asm: the magic, then a real E8 rel32 call that the loader hooks.
	.intel_syntax noprefix
	.text
	.globl il_patch_site
il_patch_site:
	sub rsp, 8 # 16-byte alignment for the call
	jmp after_magic
	.ascii "IL-E2E-PATCH-1\0\0" # 16 bytes
after_magic:
	call il_after_lua_init
	add rsp, 8
	ret
	.section .note.GNU-stack, "", @progbits
