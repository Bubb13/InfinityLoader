; The INTERNAL patch site of il_target_lua52. [Hardcoded_InternalPatchLocation] finds the magic and lands on
; the `call` after it: writeCallHookProcAfterCall needs a real E8 rel32, and runs the loader's Lua
; initialization once il_after_lua_init has returned.
EXTERN il_after_lua_init:PROC

_TEXT SEGMENT
il_patch_site PROC
	sub rsp, 40 ; shadow space + 16-byte alignment for the call
	jmp after_magic
	db "IL-E2E-PATCH-1", 0, 0 ; 16 bytes
after_magic:
	call il_after_lua_init
	add rsp, 40
	ret
il_patch_site ENDP
_TEXT ENDS
END
