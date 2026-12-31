;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
; osdelay: delay in system ticks.
;
codeseg	segment	para public 'code'
dataseg segment para public 'data'
dataseg ends

	assume	cs:codeseg, ds:dataseg

	    public	delay_
delay_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        push    cx
        push    dx
        mov     cx,0Ch
        int     0E0h
        sub     al,22H
        jz      delay_bios
        mov     si,word ptr 4[bp]
delay_more:
        mov     ax,si
        cmp     ax,21845                 ; 3 * chunk must fit in DX
        jbe     delay_chunk
        mov     ax,21845
delay_chunk:
        sub     si,ax
        mov     bx,3
        mul     bx
        mov     dx,ax
        mov     cx,8Dh
        push    si                       ; BDOS may clobber SI
        int     0E0h
        pop     si
        or      si,si
        jnz     delay_more
        jmp     delay_end
delay_bios:
        mov     ah, 00h
        int     01Ah
        mov     bx, dx                  ; start tick (low word)
delay_lp:
        mov     ah, 00h
        int     01Ah
        mov     ax, dx
        sub     ax, bx                  ; elapsed ticks, wraps modulo 64K
        cmp     ax, word ptr 4[bp]
        jb      delay_lp
delay_end:
        pop     dx
        pop     cx
        pop     bx
        pop	    si
        pop 	di
        pop 	es
        pop 	bp
        xor     ax,ax
        ret
delay_	endp

codeseg	ends

	    end
