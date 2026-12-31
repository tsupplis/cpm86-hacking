;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
; ossub: CCP submit mode and program chaining.
;
codeseg	segment	para public 'code'
dataseg segment para public 'data'
dataseg ends

	assume	cs:codeseg, ds:dataseg
    bss chainbuf:byte,128

;
; ccpseg: locate the CP/M-86 1.1 CCP and check it is the layout we expect.
; Returns CF clear and ES = CCP segment, or CF set (do not touch the CCP).
;  - BDOS fn 12 must return 22h (CP/M-86 1.1).
;  - BDOS fn 49 returns ES = CCP/BDOS/BIOS load segment; 0FFh = not
;    implemented (e.g. emu2).
;  - Signature in the CCP data area (labels MENUSIG/SUBNAM in ccp.a86,
;    ccpexp.a86, ccpnew.a86): 'CMD' at 0800h and '$$$' at 0807h (bit 7
;    masked, the BDOS can set attribute bits there). Only when it matches
;    are MDSUBE (0805h) and CMBUFF (0009h) where we think they are.
; Clobbers AX,BX,CX,DX,ES.
;
ccpseg	proc	near
	mov	cx,0Ch			; return version number
	int	0E0h
	cmp	ax,22h
	jnz	ccpseg_no
	mov	cx,31h			; get system data address -> ES = CCP seg
	int	0E0h
	cmp	al,0FFh
	jz	ccpseg_no
	cmp	word ptr es:[0800h],4D43h	; 'C','M'
	jnz	ccpseg_no
	cmp	byte ptr es:[0802h],44h		; 'D'
	jnz	ccpseg_no
	mov	bx,0807h
ccpseg_sub:
	mov	al,es:[bx]
	and	al,7Fh
	cmp	al,24h				; '$'
	jnz	ccpseg_no
	inc	bx
	cmp	bx,080Ah
	jb	ccpseg_sub
	clc
	ret
ccpseg_no:
	stc
	ret
ccpseg	endp

;
; setsub: set the CCP submit-mode flag MDSUBE (CCP offset 0805h) so that
; the warm-boot path (WBOOT -> CCPHOT, which does not re-run BDOS fn 13)
; processes $$$.SUB. Does nothing unless ccpseg recognises the CCP.
; Clobbers AX,BX,CX,DX,ES.
;
setsub	proc	near
	call	ccpseg
	jc	setsub_end
	mov	byte ptr es:[0805h],0FFh ; MDSUBE
setsub_end:
	ret
setsub	endp

;
; sub_active: is the CCP in submit mode (MDSUBE != 0)? True when this
; program was started from a $$$.SUB line; then the records still in
; $$$.SUB are the rest of an outer job and must be kept. When started
; from the keyboard the CCP has already cleared MDSUBE (DELSUB), so any
; $$$.SUB still around is stale.
;
; int sub_active(void)  -- 1 = on, 0 = off, -1 = unknown (ccpseg failed)
;
	public	sub_active_
sub_active_	proc	near
	push	bp
	mov	bp,sp
	push	es
	push	bx
	push	cx
	push	dx
	call	ccpseg
	mov	ax,-1
	jc	active_end
	xor	ax,ax
	cmp	byte ptr es:[0805h],0	; MDSUBE
	jz	active_end
	inc	ax
active_end:
	pop	dx
	pop	cx
	pop	bx
	pop	es
	pop	bp
	ret
sub_active_	endp

;
; sub_cmddrv: drive prefix of the command line the CCP is currently running,
; i.e. the drive the running program was loaded from when typed as "B:MENU".
; The CCP keeps the (upcased, NUL-terminated) line in CMBUFF+2 = offset 000Bh
; of its segment while the transient runs, whether it came from the keyboard,
; $$$.SUB or BDOS fn 47. Same guards as setsub (ccpseg).
;
; int sub_cmddrv(void)  -- 1..16 for A..P, 0 if no prefix or unknown
;
	public	sub_cmddrv_
sub_cmddrv_	proc	near
	push	bp
	mov	bp,sp
	push	es
	push	si
	push	bx
	push	cx
	push	dx
	call	ccpseg
	jc	cmddrv_none
	mov	si,0Bh			; CMBUFF+2
	mov	cx,127
cmddrv_skip:
	mov	al,es:[si]
	cmp	al,' '
	jnz	cmddrv_chk
	inc	si
	loop	cmddrv_skip
	jmp	cmddrv_none
cmddrv_chk:
	cmp	byte ptr es:1[si],':'
	jnz	cmddrv_none
	sub	al,'A'
	cmp	al,15
	ja	cmddrv_none		; not A..P
	inc	al
	xor	ah,ah
	jmp	cmddrv_end
cmddrv_none:
	xor	ax,ax
cmddrv_end:
	pop	dx
	pop	cx
	pop	bx
	pop	si
	pop	es
	pop	bp
	ret
sub_cmddrv_	endp

;
; p_chain: BDOS fn 47 -- chain to program.
; MCHAIN copies a NUL-terminated command line from the current DMA
; address into the CCP command buffer; the CCP hot-start path does not
; upcase it, so the command is upcased here into chainbuf, which is then
; made the DMA buffer. If submode is non-zero, MDSUBE is set so the CCP
; processes $$$.SUB after the chained program exits.
; Does not return on success.
;
; void p_chain(char *cmd, int submode)
;
	public	p_chain_
p_chain_	proc	near
	push	bp
	mov	bp,sp
	push	bx
	push	si
	push	di
	push	es
	cld
	push	ds
	pop	es
	mov	si,word ptr 4[bp]
	mov	di,offset chainbuf
	mov	cx,127
p_chain_copy:
	lodsb
	or	al,al
	jz	p_chain_done
	cmp	al,'a'
	jb	p_chain_store
	cmp	al,'z'
	ja	p_chain_store
	sub	al,20h
p_chain_store:
	stosb
	loop	p_chain_copy
p_chain_done:
	mov	byte ptr [di],0
	mov	dx,ds
	mov	cx,33h			; set DMA segment = DS
	int	0E0h
	mov	dx,offset chainbuf
	mov	cx,1Ah			; set DMA offset = chainbuf
	int	0E0h
	cmp	word ptr 6[bp],0
	jz	p_chain_go
	call	setsub
p_chain_go:
	mov	cx,2Fh			; P_CHAIN = BDOS fn 47
	xor	dx,dx
	int	0E0h			; does not return on success
	pop	es
	pop	di
	pop	si
	pop	bx
	pop	bp
	ret
p_chain_	endp

;
; sub_exit: set MDSUBE in the CCP segment (see setsub), then BDOS fn 0
; (system reset) so the CCP picks up $$$.SUB. Mirrors scd.a86 (SUBMIT),
; which writes savess:0805h with savess = CCP segment.
;
	public	sub_exit_
sub_exit_	proc	near
	call	setsub
	xor	cx,cx			; BDOS fn 0 (system reset)
	xor	dx,dx
	int	0E0h
	ret
sub_exit_	endp

codeseg	ends

	    end
