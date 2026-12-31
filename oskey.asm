;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
; oskey: keyboard polling.
;
codeseg	segment	para public 'code'
dataseg segment para public 'data'
dataseg ends

	assume	cs:codeseg, ds:dataseg
    extrn ver_mpm:near

	        public	bioskey_
bioskey_	proc	near
            push	bp
            mov 	bp,sp
            push    ds
            push    es
            push    di
            push    si
            push    bx
            call    ver_mpm
            jnc     bioskey_no
            mov     ah, 0
            int     16h
            jmp     bioskey_end
bioskey_no:
            mov     ax,-1
bioskey_end:
            pop     bx
            pop     si
            pop     di
            pop     es
            pop     ds
            pop     bp
            ret
bioskey_    endp

	    public	pckey_
pckey_	proc	near
        push	bp
        mov 	bp,sp
        push    ds
        push    bx
        cli
        xor     ax,ax
        in      al, 60h
        in      al, 60h
        push    ax
        in      al, 61h
        mov     bl, al
        or      al, 80h
        out     61h, al
        mov     al, bl
        out     61h, al
        mov     al, 20h
        out     20h,al
        pop     ax
        sti
        pop     bx
        pop     ds
        pop     bp
        ret
pckey_  endp

codeseg	ends

	    end
