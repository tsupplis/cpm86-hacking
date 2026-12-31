;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
; osgate: BDOS version gates for the other os*.asm modules, not for C. Each
; one runs BDOS fn 12 (AH = system type, AL = version) and returns with CF set
; (JB) when the running OS does not support the call. Clobbers AX,BX,CX,DX,ES.
;
;  ver_ge30: version >= 30h (MP/M II, CP/M 3, CCP/M 3.x, DOS Plus ...)
;            CP/M-86 1.1 returns 22h, so it is rejected.
;  ver_ge41: version >= 41h (CP/M-86 v4 / DOS Plus)
;
codeseg	segment	para public 'code'
dataseg segment para public 'data'
dataseg ends

	assume	cs:codeseg, ds:dataseg
    public ver_ge30
    public ver_gt22
    public ver_cpm3
    public ver_mpm
    public ver_mpm4
    public ver_ge41

ver_ge30	proc	near
 mov	cx,0Ch
 int	0E0h
 cmp	al,30h
 ret
ver_ge30	endp

;  ver_gt22: version > 22h (T_GET/T_SET: MP/M II, DOS+ 2.x and later);
;            CF set when unsupported.
ver_gt22	proc	near
	mov	cx,0Ch
	int	0E0h
	cmp	al,23h
	ret
ver_gt22	endp

;  ver_cpm3: version >= 30h and not MP/M II (system type bit 0 clear),
;            i.e. CP/M 3 and above; CF set when unsupported.
ver_cpm3	proc	near
	mov	cx,0Ch
	int	0E0h
	cmp	al,30h
	jb	ver_cpm3_ret		; CF set
	test	ah,01h			; CF cleared
	jz	ver_cpm3_ret
	stc
ver_cpm3_ret:
	ret
ver_cpm3	endp

;  ver_mpm:  MP/M or multi-user system (system type bit 0 or 2 set), i.e.
;            MP/M, Concurrent CP/M, CCP/M-86; CF set when unsupported.
;  ver_mpm4: ver_mpm, or CP/M-86 v4 (version >= 41h); CF set when unsupported.
ver_mpm	proc	near
	mov	cx,0Ch
	int	0E0h
	test	ah,05h			; CF cleared
	jnz	ver_mpm_ret
	stc
ver_mpm_ret:
	ret
ver_mpm	endp

ver_mpm4	proc	near
	mov	cx,0Ch
	int	0E0h
	test	ah,05h			; CF cleared
	jnz	ver_mpm4_ret
	cmp	al,41h			; CF set when below
ver_mpm4_ret:
	ret
ver_mpm4	endp

ver_ge41	proc	near
 mov	cx,0Ch
 int	0E0h
 cmp	al,41h
 ret
ver_ge41	endp

codeseg	ends

	    end
