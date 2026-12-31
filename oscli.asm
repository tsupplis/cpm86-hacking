;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
; oscli: send a command line to the MP/M or Concurrent CP/M CLI.
;
codeseg	segment	para public 'code'
dataseg segment para public 'data'
dataseg ends

	assume	cs:codeseg, ds:dataseg
    extrn ver_mpm:near
    bss clibuf:byte,130

;
; p_cli: BDOS fn 150 (96h, P_CLI) -- send a command line to the CLI
; (resident system process or program load). MP/M and Concurrent CP/M only:
; system type bit 0 (MP/M) or bit 2 (multi-user) set. The command is copied
; (max 127 chars) into a static 130-byte CLI buffer
;   DB 0 / DS 128 (0-terminated command line) / DB 0
;
; int p_cli(char *cmd)  -- 0 = ok, 0xFF = failed or not supported
;
     public	p_cli_
p_cli_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        call    ver_mpm
        jb      p_cli_no
        push    ds
        pop     es
        mov     si,word ptr 4[bp]
        mov     di,offset clibuf
        mov     byte ptr [di],0		; reserved
        inc     di
        mov     cx,127
p_cli_copy:
        lodsb
        or      al,al
        jz      p_cli_done
        stosb
        loop    p_cli_copy
p_cli_done:
        mov     byte ptr [di],0
        mov     byte ptr clibuf+129,0	; reserved
        mov     dx,offset clibuf
        mov     cx,96h
        int     0E0h
        xor     ah,ah
        jmp     p_cli_end
p_cli_no:
        mov     ax,0FFh
p_cli_end:
        pop     bx
        pop	si
        pop 	di
        pop 	es
        pop 	bp
        ret
p_cli_	endp

codeseg	ends

	    end
