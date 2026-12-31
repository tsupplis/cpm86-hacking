;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
; osmode: program return code and console mode.
;
codeseg	segment	para public 'code'
dataseg segment para public 'data'
dataseg ends

	assume	cs:codeseg, ds:dataseg
    extrn ver_cpm3:near

;
; getpcode / setpcode: BDOS fn 108 (6Ch, P_CODE) -- get/put the program
; return code. getcmode / setcmode: BDOS fn 109 (6Dh, C_MODE) -- get/set the
; console mode bitmap (CP/M 3: bit 0 fn 11 sees only ^C, 1 no ^S pause,
; 2 no tab expansion/^P echo, 3 ^C does not abort, 4 like 2, 7 CCP/M ^O,
; 8-9 GET/SUBMIT fn 11 behaviour; Personal CP/M: bit 4 only).
; CP/M 3 and above: version >= 30h, not MP/M II (system type bit 0 set).
; All return the value in HL, or 0FFFFh when the OS does not support the
; call (not a valid return code). set*(0xFFFF) is a read.
;
; unsigned getpcode(void)       unsigned setpcode(unsigned code)
; unsigned getcmode(void)       unsigned setcmode(unsigned mode)
;
	    public	getpcode_
getpcode_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        mov     dx,0FFFFh
        mov     cx,6Ch
        jmp     cpm3_go
getpcode_	endp

	    public	setpcode_
setpcode_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        mov 	dx,word ptr 4[bp]
        mov     cx,6Ch
        jmp     cpm3_go
setpcode_	endp

	    public	getcmode_
getcmode_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        mov     dx,0FFFFh
        mov     cx,6Dh
        jmp     cpm3_go
getcmode_	endp

	    public	setcmode_
setcmode_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        mov 	dx,word ptr 4[bp]
        mov     cx,6Dh
cpm3_go:
        push    cx
        push    dx
        call    ver_cpm3
        pop     dx
        pop     cx
        jb      cpm3_no
        int     0E0h
        mov     ax,bx
        jmp     cpm3_end
cpm3_no:
        mov     ax,0FFFFh
cpm3_end:
        pop     bx
        pop	    si
        pop 	di
        pop 	es
        pop 	bp
        ret
setcmode_	endp

codeseg	ends

	    end
