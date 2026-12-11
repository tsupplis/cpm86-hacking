;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
codeseg	segment	para public 'code'
	assume	cs:codeseg
    
            public  gfx_bios_palette_
gfx_bios_palette_   proc    near
            push	bp
            mov 	bp,sp
            push    bx
            push    dx
            mov     bx,word ptr 4[bp]
            xor     al,al
            mov     ah,0Bh
            int     10h
            pop     dx
            pop     bx
            pop 	bp
            xor     ax,ax
            ret 
gfx_bios_palette_   endp

            public  gfx_bios_mode_
gfx_bios_mode_   proc    near
            push	bp
            mov 	bp,sp
            mov     al,byte ptr 4[bp]
            xor     ah,ah
            int     10h
            pop 	bp
            xor     ax,ax
            ret 
gfx_bios_mode_   endp

	        public	gfx_bios_pixel_
gfx_bios_pixel_	proc	near
            push	bp
            mov 	bp,sp
            push	di
            push	si
            push    bx
            push    cx
            push    dx
            mov     ah, 0ch
            mov 	al, byte ptr 8[bp]
            mov     bh, 0
            mov     cx, word ptr 4[bp]
            mov     dx, word ptr 6[bp]
            int     10h
            pop     dx
            pop     cx
            pop     bx
            pop	    si
            pop 	di
            pop 	bp
            xor     ax,ax
            ret
gfx_bios_pixel_	endp

; Read the palette index on BIOS graphics page zero (INT 10h AH=0Dh).
            public gfx_bios_read_
gfx_bios_read_ proc near
            push bp
            mov bp,sp
            push bx
            push si
            push di
            xor bx,bx
            mov cx,4[bp]
            mov dx,6[bp]
            mov ah,0Dh
            int 10h
            xor ah,ah
            pop di
            pop si
            pop bx
            pop bp
            ret
gfx_bios_read_ endp


	        public	gfx_bios_text_
gfx_bios_text_	proc	near
            push	bp
            mov 	bp,sp
            push	si
            push    bx
            push    cx
            push    dx
            mov     ah, 02h
            mov     bh, 0
            mov     dl, byte ptr 4[bp]
            mov     dh, byte ptr 6[bp]
            int     10h
            mov     si, word ptr 8[bp]
            mov     bh, 0
            mov     bl, byte ptr 10[bp]
            or      bl, bl
            jnz     text_loop
            mov     bl, 15
text_loop:
            lodsb
            or      al, al
            jz      text_done
            mov     ah, 0Eh
            int     10h
            jmp     text_loop
text_done:
            pop     dx
            pop     cx
            pop     bx
            pop	    si
            pop 	bp
            xor     ax,ax
            ret
gfx_bios_text_	endp

; CGA memory and port primitives. No BIOS calls on this path.
            public gfx_cga_clear_
gfx_cga_clear_ proc near
            push es
            push di
            push cx
            mov ax,0B800h
            mov es,ax
            xor di,di
            xor ax,ax
            mov cx,8192
            cld
            rep stosw
            pop cx
            pop di
            pop es
            ret
gfx_cga_clear_ endp

; cgabyte(offset, mask, bits, op)
            public gfx_cga_byte_
gfx_cga_byte_ proc near
            push bp
            mov bp,sp
            push es
            push bx
            mov ax,0B800h
            mov es,ax
            mov bx,4[bp]
            mov al,es:[bx]
            cmp word ptr 10[bp],0
            je cga_replace
            cmp word ptr 10[bp],1
            jne cga_xor
            or al,byte ptr 8[bp]
            jmp cga_store
cga_replace:
            mov ah,byte ptr 6[bp]
            not ah
            and al,ah
            or al,byte ptr 8[bp]
            jmp cga_store
cga_xor:
            xor al,byte ptr 8[bp]
cga_store:
            mov es:[bx],al
            pop bx
            pop es
            pop bp
            ret
gfx_cga_byte_ endp

; hgcbyte(offset, mask, bits, op): same contract as gfx_cga_byte_
; on the Hercules page-zero framebuffer at B000:0000.
            public gfx_hgc_byte_
gfx_hgc_byte_ proc near
            push bp
            mov bp,sp
            push es
            push bx
            mov ax,0B000h
            mov es,ax
            mov bx,4[bp]
            mov al,es:[bx]
            cmp word ptr 10[bp],0
            je hgc_replace
            cmp word ptr 10[bp],1
            jne hgc_xor
            or al,byte ptr 8[bp]
            jmp hgc_store
hgc_replace:
            mov ah,byte ptr 6[bp]
            not ah
            and al,ah
            or al,byte ptr 8[bp]
            jmp hgc_store
hgc_xor:
            xor al,byte ptr 8[bp]
hgc_store:
            mov es:[bx],al
            pop bx
            pop es
            pop bp
            ret
gfx_hgc_byte_ endp

; hgcdetect(): 1 if the active display is a Hercules card, else 0. Needs the
; monochrome CRTC port in the BIOS data area, no EGA/VGA, and a toggling
; vertical-sync bit (3BAh bit 7), which plain MDA lacks.
            public gfx_hgc_detect_
gfx_hgc_detect_ proc near
            push es
            push bx
            push cx
            push dx
            push si
            push di
            push bp
            mov ax,40h
            mov es,ax
            cmp word ptr es:[63h],03B4h
            jne hgc_no
            mov ah,12h
            mov bx,0FF10h
            int 10h
            cmp bh,1
            jbe hgc_no
            mov dx,03BAh
            in al,dx
            and al,80h
            mov ah,al
            mov cx,0FFFFh
hgc_probe:
            in al,dx
            and al,80h
            cmp al,ah
            jne hgc_yes
            loop hgc_probe
hgc_no:
            xor ax,ax
            jmp hgc_det_done
hgc_yes:
            mov ax,1
hgc_det_done:
            pop bp
            pop di
            pop si
            pop dx
            pop cx
            pop bx
            pop es
            ret
gfx_hgc_detect_ endp

; hgcclear(): zero the 32 KB page-zero framebuffer at B000:0000.
            public gfx_hgc_clear_
gfx_hgc_clear_ proc near
            push es
            push di
            push cx
            mov ax,0B000h
            mov es,ax
            xor di,di
            xor ax,ax
            mov cx,4000h
            cld
            rep stosw
            pop cx
            pop di
            pop es
            ret
gfx_hgc_clear_ endp

; hgcgraphics(): program the card for 720x348 page-zero graphics, clear the
; 32 KB framebuffer and enable the display. No BIOS calls. Register values
; follow the Hercules GB101 manual.
            public gfx_hgc_graphics_
gfx_hgc_graphics_ proc near
            push es
            push cx
            push dx
            push di
            mov dx,03BFh
            mov al,1                    ; allow graphics, page zero only
            out dx,al
            mov dx,03B8h
            mov al,2                    ; graphics, display off
            out dx,al
            mov dx,03B4h
            mov ax,3500h
            out dx,ax
            mov ax,2D01h
            out dx,ax
            mov ax,2E02h
            out dx,ax
            mov ax,0703h
            out dx,ax
            mov ax,5B04h
            out dx,ax
            mov ax,0205h
            out dx,ax
            mov ax,5706h
            out dx,ax
            mov ax,5707h
            out dx,ax
            mov ax,0208h
            out dx,ax
            mov ax,0309h
            out dx,ax
            mov cx,6                    ; registers 10..15 are zero
            mov al,10
hgc_zero:
            xor ah,ah
            out dx,ax
            inc al
            loop hgc_zero
            call gfx_hgc_clear_
            mov dx,03B8h
            mov al,0Ah                  ; graphics, display enabled
            out dx,al
            pop di
            pop dx
            pop cx
            pop es
            xor ax,ax
            ret
gfx_hgc_graphics_ endp

; hgctext(): leave graphics and let the BIOS restore monochrome text mode 7.
            public gfx_hgc_text_
gfx_hgc_text_ proc near
            push bx
            push cx
            push dx
            push si
            push di
            push bp
            mov dx,03BFh
            xor al,al                   ; graphics disabled again
            out dx,al
            mov ax,7
            int 10h
            pop bp
            pop di
            pop si
            pop dx
            pop cx
            pop bx
            xor ax,ax
            ret
gfx_hgc_text_ endp

            public gfx_cga_palette_
gfx_cga_palette_ proc near
            push bp
            mov bp,sp
            push dx
            mov al,byte ptr 4[bp]
            mov dx,03D9h
            out dx,al
            pop dx
            pop bp
            ret
gfx_cga_palette_ endp

; IBM PC ROM supplies the low 128 characters of the 8x8 CGA font.
            public gfx_cga_font_
gfx_cga_font_ proc near
            push bp
            mov bp,sp
            push es
            push bx
            push cx
            mov ax,0F000h
            mov es,ax
            mov bx,4[bp]
            mov cl,3
            shl bx,cl
            add bx,6[bp]
            mov al,es:0FA6Eh[bx]
            xor ah,ah
            pop cx
            pop bx
            pop es
            pop bp
            ret
gfx_cga_font_ endp

; Query only on Concurrent BDOS 31h/41h. The original selector 30 is a no-op:
; input BX=0 then returns no capability. Save ES (v1 returns SYSDAT there).
; Returns BX bits: 1=mode 10h, 2=modes 0Dh/0Eh, 4=VGA 11h/12h/13h and DAC,
; 16=Hercules C0h (ESC a 7Fh). Bit 3 (mode 0Fh) is masked off.
            public gfx_ega_caps_
gfx_ega_caps_ proc near
            push bx
            push cx
            push dx
            push si
            push di
            push ds
            push es
            mov ax,30
            xor bx,bx
            int 0E6h
            cmp ax,4745h
            jne ega_unavailable
            mov ax,bx
            and ax,17h
            jmp ega_available_done
ega_unavailable:
            xor ax,ax
ega_available_done:
            pop es
            pop ds
            pop di
            pop si
            pop dx
            pop cx
            pop bx
            ret
gfx_ega_caps_ endp

; Planar drawing (0Dh/0Eh/10h/11h/12h) owns the adapter while graphics is
; active. Original EGA register reads are not portable, so establish/restore
; known mode-0 defaults instead of attempting to read and restore VGA-only
; register state. All register/latch transactions run with IRQs disabled.
; egaclear(words): clear the first words of all four planes.
            public gfx_ega_clear_
gfx_ega_clear_ proc near
            push bp
            mov bp,sp
            pushf
            cli
            push es
            push di
            push cx
            push dx
            mov dx,03C4h
            mov ax,0F02h
            out dx,ax
            mov dx,03CEh
            mov ax,0001h
            out dx,ax
            mov ax,0003h
            out dx,ax
            mov ax,0005h
            out dx,ax
            mov ax,0FF08h
            out dx,ax
            mov ax,0A000h
            mov es,ax
            xor di,di
            xor ax,ax
            mov cx,4[bp]
            cld
            rep stosw
            pop dx
            pop cx
            pop di
            pop es
            popf
            pop bp
            ret
gfx_ega_clear_ endp

; egabyte(offset, mask, color, op): write mode 2 expands the low four color
; bits into four planes. Reading the destination loads all four latches;
; the bit mask preserves neighboring pixels. The op selects COPY, OR or XOR.
            public gfx_ega_byte_
gfx_ega_byte_ proc near
            push bp
            mov bp,sp
            pushf
            cli
            push es
            push bx
            push dx
            mov dx,03C4h
            mov ax,0F02h
            out dx,ax
            mov dx,03CEh
            mov ax,0205h
            out dx,ax
            mov ax,0003h
            cmp word ptr 10[bp],0
            je ega_pixel_replace
            mov ah,10h              ; graphics controller logical OR
            cmp word ptr 10[bp],1
            je ega_pixel_replace
            mov ah,18h
ega_pixel_replace:
            out dx,ax
            mov al,8
            mov ah,byte ptr 6[bp]
            out dx,ax
            mov ax,0A000h
            mov es,ax
            mov bx,4[bp]
            mov al,es:[bx]
            mov al,byte ptr 8[bp]
            and al,0Fh
            mov es:[bx],al
            mov ax,0003h
            out dx,ax
            mov ax,0005h
            out dx,ax
            mov ax,0FF08h
            out dx,ax
            pop dx
            pop bx
            pop es
            popf
            pop bp
            ret
gfx_ega_byte_ endp

; egafont(ch, line, height): EGA/VGA BIOS points vector 43h at the mode's
; graphics font: 8x8 for 0Dh/0Eh/13h, 8x14 for 10h, 8x16 for 11h/12h.
; Do not assume that every EGA/VGA ROM stores it at the same fixed address.
            public gfx_ega_font_
gfx_ega_font_ proc near
            push bp
            mov bp,sp
            push es
            push bx
            push cx
            push dx
            xor ax,ax
            mov es,ax
            mov bx,es:[010Ch]
            mov cx,es:[010Eh]
            mov ax,4[bp]
            mul word ptr 8[bp]
            add ax,6[bp]
            add bx,ax
            mov es,cx
            mov al,es:[bx]
            xor ah,ah
            pop dx
            pop cx
            pop bx
            pop es
            pop bp
            ret
gfx_ega_font_ endp

            public gfx_bios_palette_entry_
gfx_bios_palette_entry_ proc near
            push bp
            mov bp,sp
            push bx
            mov bl,byte ptr 4[bp]
            mov bh,byte ptr 6[bp]
            mov ax,1000h
            int 10h
            pop bx
            pop bp
            ret
gfx_bios_palette_entry_ endp

; Mode 13h: BIOS-configured chain-4, one byte per pixel at A000:y*320+x.
; GC mode 40h must keep its 256-colour shift, so no planar registers are
; touched; all eight colour bits participate in the selected operation.
            public gfx_vga_clear_
gfx_vga_clear_ proc near
            push es
            push di
            push cx
            mov ax,0A000h
            mov es,ax
            xor di,di
            xor ax,ax
            mov cx,32000
            cld
            rep stosw
            pop cx
            pop di
            pop es
            ret
gfx_vga_clear_ endp

; vgabyte(offset, color)
            public gfx_vga_byte_
gfx_vga_byte_ proc near
            push bp
            mov bp,sp
            push es
            push bx
            mov ax,0A000h
            mov es,ax
            mov bx,4[bp]
            mov al,byte ptr 6[bp]
            cmp word ptr 8[bp],0
            je vga_store
            cmp word ptr 8[bp],1
            jne vga_xor
            or al,es:[bx]
            jmp vga_store
vga_xor:
            xor al,es:[bx]
vga_store:
            mov es:[bx],al
            pop bx
            pop es
            pop bp
            ret
gfx_vga_byte_ endp

; vgadac(index, red, green, blue): one VGA DAC entry, 6-bit components.
            public gfx_vga_dac_
gfx_vga_dac_ proc near
            push bp
            mov bp,sp
            pushf
            push dx
            cli
            mov dx,03C8h
            mov al,byte ptr 4[bp]
            out dx,al
            inc dx
            mov al,byte ptr 6[bp]
            out dx,al
            mov al,byte ptr 8[bp]
            out dx,al
            mov al,byte ptr 10[bp]
            out dx,al
            pop dx
            popf
            pop bp
            ret
gfx_vga_dac_ endp

; biosdac(index, red, green, blue): INT 10h AX=1010h.
            public gfx_bios_dac_
gfx_bios_dac_ proc near
            push bp
            mov bp,sp
            push bx
            push cx
            push dx
            mov bx,4[bp]
            mov dh,byte ptr 6[bp]
            mov ch,byte ptr 8[bp]
            mov cl,byte ptr 10[bp]
            mov ax,1010h
            int 10h
            pop dx
            pop cx
            pop bx
            pop bp
            ret
gfx_bios_dac_ endp

codeseg ends
    end
