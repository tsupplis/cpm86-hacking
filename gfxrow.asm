; MIT license. Clipped page-zero transfers for gfx_scanline.
; Near sources use DS. The caller has selected a supported graphics mode.
codeseg     segment para public 'code'
            assume cs:codeseg

; gfx_vga_row(offset, src, count): mode 13h is linear. MOVSW accepts
; unaligned addresses. SHR leaves an odd trailing byte in carry.
            public gfx_vga_row_
gfx_vga_row_ proc near
            push bp
            mov bp,sp
            push es
            push si
            push di
            push cx
            mov ax,0A000h
            mov es,ax
            mov di,4[bp]
            mov si,6[bp]
            mov cx,8[bp]
            cld
            shr cx,1
            rep movsw
            jnc vga_done
            movsb
vga_done:
            pop cx
            pop di
            pop si
            pop es
            pop bp
            ret
gfx_vga_row_ endp

; gfx_bit_row(segment, offset, src, groups): CGA mode 06h and the Hercules
; page hold eight pixels per byte with the first in bit 7. Eight rotates
; replace every bit of the accumulator.
            public gfx_bit_row_
gfx_bit_row_ proc near
            push bp
            mov bp,sp
            push es
            push si
            push di
            push bx
            push cx
            mov es,4[bp]
            mov di,6[bp]
            mov si,8[bp]
            mov cx,10[bp]
            cld
cga_group:
            mov ah,8
cga_index:
            lodsb
            shr al,1
            rcl bl,1
            dec ah
            jnz cga_index
            mov al,bl
            stosb
            loop cga_group
            pop cx
            pop bx
            pop di
            pop si
            pop es
            pop bp
            ret
gfx_bit_row_ endp

; gfx_cga4_row(offset, src, groups): mode 04h holds four 2-bit pixels per
; byte with the first in bits 7-6. Four shifts by two replace the accumulator.
            public gfx_cga4_row_
gfx_cga4_row_ proc near
            push bp
            mov bp,sp
            push es
            push si
            push di
            push bx
            push cx
            mov ax,0B800h
            mov es,ax
            mov di,4[bp]
            mov si,6[bp]
            mov cx,8[bp]
            cld
cga4_group:
            mov ah,4
cga4_index:
            lodsb
            and al,3
            shl bl,1
            shl bl,1
            or bl,al
            dec ah
            jnz cga4_index
            mov al,bl
            stosb
            loop cga4_group
            pop cx
            pop bx
            pop di
            pop si
            pop es
            pop bp
            ret
gfx_cga4_row_ endp

; gfx_ega_row(offset, src, groups, planes): transpose groups of eight
; indices into four consecutive rows at a fixed 80-byte pitch. The first
; pixel lands in bit 7. Eight shifts replace every bit of each accumulator.
; This CPU-only phase leaves interrupts enabled.
            public gfx_ega_row_
gfx_ega_row_ proc near
            push bp
            mov bp,sp
            push es
            push si
            push di
            push bx
            push cx
            push dx
            mov si,6[bp]
            mov di,10[bp]
            mov cx,8[bp]
            cld
pack_group:
            mov ah,8
pack_index:
            lodsb
            shr al,1
            rcl bl,1
            shr al,1
            rcl bh,1
            shr al,1
            rcl dl,1
            shr al,1
            rcl dh,1
            dec ah
            jnz pack_index
            mov [di],bl
            mov 80[di],bh
            mov 160[di],dl
            mov 240[di],dh
            inc di
            loop pack_group

; Use write mode 0, replace, no set/reset and a full bit mask. Limit
; each critical section to a single plane and restore the map mask before
; allowing interrupts. No VGA-only register reads on original EGA cards.
            mov ax,0A000h
            mov es,ax
            mov bx,10[bp]
            mov ah,1
copy_plane:
            mov si,bx
            mov di,4[bp]
            mov cx,8[bp]
            pushf
            cli
            push ax
            mov dx,03CEh
            mov ax,0001h
            out dx,ax
            mov ax,0003h
            out dx,ax
            mov ax,0005h
            out dx,ax
            mov ax,0FF08h
            out dx,ax
            pop ax
            mov dx,03C4h
            mov al,2
            out dx,ax
            rep movsb
            push ax
            mov ax,0F02h
            out dx,ax
            pop ax
            popf
            add bx,80
            shl ah,1
            cmp ah,10h
            jb copy_plane
            pop dx
            pop cx
            pop bx
            pop di
            pop si
            pop es
            pop bp
            ret
gfx_ega_row_ endp

codeseg     ends
            end
