;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
; osclock: file date/time stamps and the system clock.
;
codeseg	segment	para public 'code'
dataseg segment para public 'data'
dataseg ends

	assume	cs:codeseg, ds:dataseg
    extrn ver_ge30:near
    extrn ver_gt22:near
    extrn ver_ge41:near

;
; getftime: BDOS fn 102 (66h, F_TIMEDATE) -- get the file date/time stamps
; and password mode of an open FCB: create/access stamp at FCB+18h, update
; stamp at FCB+1Ch, password mode at FCB+0Ch. MP/M II and later (version
; >= 30h).
;
; int getftime(char *fcb)  -- 0..3 = ok, 0xFF = failed or not supported
;
     public	getftime_
getftime_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        call    ver_ge30
        jb      getftime_no
        mov 	dx,word ptr 4[bp]
        mov     cx,66h
        int     0E0h
        xor     ah,ah
        jmp     getftime_end
getftime_no:
        mov     ax,0FFh
getftime_end:
        pop     bx
        pop	    si
        pop 	di
        pop 	es
        pop 	bp
        ret
getftime_	endp

;
; setftime: BDOS fn 116 (74h) -- set the file date/time stamps. CP/M-86 v4
; only (version >= 41h). The stamps are read from the DMA address, so the
; DMA address is pointed at 'stamps' for the call and the previous DMA
; address (BDOS fn 52) is restored afterwards. 'stamps' uses the same
; layout as getftime returns at FCB+18h: create/access stamp (4 bytes:
; DW days since 1/1/78, DB BCD hour, DB BCD minute) followed by the update
; stamp (4 bytes, same layout).
;
; int setftime(char *fcb, char *stamps)  -- 0..3 = ok, 0xFF = failed or
;                                           not supported
;
     public	setftime_
setftime_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        call    ver_ge41
        jb      setftime_no
        mov     cx,34h                  ; get DMA address -> ES:BX
        int     0E0h
        push    es                      ; -10[bp] old DMA segment
        push    bx                      ; -12[bp] old DMA offset
        push    ax                      ; -14[bp] result slot
        mov     dx,ds
        mov     cx,33h                  ; DMA segment = DS
        int     0E0h
        mov     dx,word ptr 6[bp]
        mov     cx,1Ah                  ; DMA offset = stamps
        int     0E0h
        mov     dx,word ptr 4[bp]
        mov     cx,74h                  ; set file date & time
        int     0E0h
        xor     ah,ah
        mov     word ptr -14[bp],ax
        mov     dx,word ptr -10[bp]
        mov     cx,33h                  ; restore DMA segment
        int     0E0h
        mov     dx,word ptr -12[bp]
        mov     cx,1Ah                  ; restore DMA offset
        int     0E0h
        mov     ax,word ptr -14[bp]
        jmp     setftime_end
setftime_no:
        mov     ax,0FFh
setftime_end:
        mov     sp,bp
        sub     sp,8
        pop     bx
        pop	    si
        pop 	di
        pop 	es
        pop 	bp
        ret
setftime_	endp

;
; gettime / settime: BDOS fn 105 (69h, T_GET) / fn 104 (68h, T_SET) -- the
; system date and time, MP/M II and later (version > 22h). The stamp is the
; same 4-byte layout getftime/setftime use in the FCB and in 'stamps':
;   DW  day     ; day 1 = 1 January 1978, little endian
;   DB  hour    ; packed BCD
;   DB  minute  ; packed BCD
;   DB  reserved ; keep a five-byte clock buffer for compatibility
; T_GET returns seconds in AL. On DOS Plus 1.2, T_GET leaves byte five
; untouched and T_SET resets seconds to zero.
;
; int gettime(char *stamp)  -- seconds (packed BCD, 0..59h) or -1 if unsupported
; int settime(char *stamp)  -- 0 or -1 if unsupported
;
	    public	gettime_
gettime_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        call    ver_gt22
        jb      time_no
        mov 	dx,word ptr 4[bp]
        mov     cx,69h
        int     0E0h
        xor     ah,ah
        jmp     time_end
time_no:
        mov     ax,-1
time_end:
        pop     bx
        pop	    si
        pop 	di
        pop 	es
        pop 	bp
        ret
gettime_	endp

	    public	settime_
settime_	proc	near
        push	bp
        mov 	bp,sp
        push    es
        push	di
        push	si
        push    bx
        call    ver_gt22
        jb      settime_no
        mov 	dx,word ptr 4[bp]
        mov     cx,68h
        int     0E0h
        xor     ax,ax
        jmp     settime_end
settime_no:
        mov     ax,-1
settime_end:
        pop     bx
        pop	    si
        pop 	di
        pop 	es
        pop 	bp
        ret
settime_	endp

codeseg	ends

	    end
