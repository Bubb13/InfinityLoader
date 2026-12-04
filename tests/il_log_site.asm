; il_target's stand-in for SDL_LogOutput's `fprintf(stderr, format, level, message)` call. The winmain-hook
; scenario's [Hardcoded_SDL_LogOutput()_fprintf] finds the magic and lands on the `call`, which the loader
; replaces with a jump to its own log shim.
EXTERN il_log:PROC

_TEXT SEGMENT
il_log_site PROC ; (stream, format, level, message) stay in rcx, rdx, r8, r9 for the call
	sub rsp, 40 ; shadow space + 16-byte alignment for the call
	jmp after_log_magic
	db "IL-E2E-SDLLOG-1", 0 ; 16 bytes
after_log_magic:
	call il_log
	add rsp, 40
	ret
il_log_site ENDP
_TEXT ENDS
END
