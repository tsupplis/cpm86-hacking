; MIT license. The inner loop of gfx_line and of filled shapes: one run of
; pixels written straight into the active page. gfxline.c fills the block
; and owns its layout.
;
; gfx_run_plot(block). Block words, in DS:
;    0 segment      2 offset of the first byte     4 mask of the first pixel
;    6 value: the colour, repeated in every pixel of a byte for PACKED
;    8 count >= 1  10 remainder  12 rise           14 turn = major - rise
;   16 room: steps across allowed before the run leaves the view
;   18 plot routine  20 step along  22 step across  24 stride for LINEAR
;
; In the loop ES:DI is the byte, AH the pixel mask, BH the value, SI the
; remainder, CX the pixels left and DX the graphics controller data port.
codeseg     segment para public 'code'
            assume cs:codeseg

RISE        equ -2
TURN        equ -4
ROOM        equ -6
STRIDE      equ -8
PLOT        equ -10
ALONG       equ -12
ACROSS      equ -14
PLANAR      equ -16             ; routine number if it programs the adapter

FIRST_PLANAR equ 3
PLANAR_XOR  equ 4
HGC_WRAP    equ 8000h-90        ; from the fourth bank to the next row

            public gfx_run_plot_
gfx_run_plot_ proc near
            push bp
            mov bp,sp
            sub sp,16
            pushf
            push es
            push si
            push di
            push bx
            push cx
            push dx
            mov bx,4[bp]
            mov ax,12[bx]
            mov RISE[bp],ax
            mov ax,14[bx]
            mov TURN[bp],ax
            mov ax,16[bx]
            mov ROOM[bp],ax
            mov ax,24[bx]
            mov STRIDE[bp],ax
            mov si,18[bx]
            mov PLANAR[bp],si
            shl si,1
            mov ax,cs:plots[si]
            mov PLOT[bp],ax
            mov si,20[bx]
            shl si,1
            mov ax,cs:steps[si]
            mov ALONG[bp],ax
            mov si,22[bx]
            shl si,1
            mov ax,cs:steps[si]
            mov ACROSS[bp],ax
            mov es,word ptr [bx]
            mov di,2[bx]
            mov cx,8[bx]
            mov si,10[bx]
            mov dl,byte ptr 4[bx]
            mov bh,byte ptr 6[bx]
            cmp word ptr PLANAR[bp],FIRST_PLANAR
            jb run_start
            ; Write mode 2 expands the colour into the four planes. The
            ; adapter is ours until the defaults are back: no interrupts.
            cli
            mov bl,dl
            mov dx,03C4h
            mov ax,0F02h
            out dx,ax
            mov dx,03CEh
            mov ax,0205h
            out dx,ax
            mov ax,0003h
            cmp word ptr PLANAR[bp],PLANAR_XOR
            jne run_function
            mov ah,18h
run_function:
            out dx,ax
            mov al,8                ; leave the bit mask register selected
            out dx,al
            inc dx
            mov ah,bl
            jmp run_next
run_start:
            mov ah,dl
run_next:
            call word ptr PLOT[bp]
            dec cx
            jz run_done
            call word ptr ALONG[bp]
            cmp si,TURN[bp]
            jae run_turn
            add si,RISE[bp]
            jmp run_next
run_turn:
            sub si,TURN[bp]
            dec word ptr ROOM[bp]
            js run_done
            call word ptr ACROSS[bp]
            jmp run_next
run_done:
            cmp word ptr PLANAR[bp],FIRST_PLANAR
            jb run_exit
            mov dx,03CEh
            mov ax,0003h
            out dx,ax
            mov ax,0005h
            out dx,ax
            mov ax,0FF08h
            out dx,ax
run_exit:
            pop dx
            pop cx
            pop bx
            pop di
            pop si
            pop es
            popf
            mov sp,bp
            pop bp
            ret

; Plot routines. AL and BL are free.
plot_byte:
            mov es:[di],bh
            ret
plot_packed:
            mov bl,ah
            not bl
            and bl,es:[di]
            mov al,bh
            and al,ah
            or al,bl
            mov es:[di],al
            ret
plot_packed_xor:
            mov al,bh
            and al,ah
            xor es:[di],al
            ret
plot_planar:
            mov al,ah
            out dx,al
            mov al,es:[di]          ; load the latches
            mov es:[di],bh
            ret

; Step routines, forwards then backwards. They change DI and AH only.
step_byte:
            inc di
            ret
step_byte_back:
            dec di
            ret
step_bit:                           ; one bit per pixel, the first in bit 7
            ror ah,1
            adc di,0
            ret
step_bit_back:
            rol ah,1
            sbb di,0
            ret
step_pair:                          ; two bits per pixel
            ror ah,1
            ror ah,1
            adc di,0
            ret
step_pair_back:
            rol ah,1
            rol ah,1
            sbb di,0
            ret
step_linear:
            add di,STRIDE[bp]
            ret
step_linear_back:
            sub di,STRIDE[bp]
            ret
step_cga:                           ; odd lines 2000h above the even ones
            xor di,2000h
            test di,2000h
            jnz step_cga_done
            add di,80
step_cga_done:
            ret
step_cga_back:
            xor di,2000h
            test di,2000h
            jz step_cga_back_done
            sub di,80
step_cga_back_done:
            ret
step_hgc:                           ; four banks of 2000h, 90 bytes a line
            add di,2000h
            jns step_hgc_done
            sub di,HGC_WRAP
step_hgc_done:
            ret
step_hgc_back:
            sub di,2000h
            jnc step_hgc_back_done
            add di,HGC_WRAP
step_hgc_back_done:
            ret

plots       dw plot_byte,plot_packed,plot_packed_xor,plot_planar,plot_planar
steps       dw step_byte,step_byte_back,step_bit,step_bit_back
            dw step_pair,step_pair_back,step_linear,step_linear_back
            dw step_cga,step_cga_back,step_hgc,step_hgc_back
gfx_run_plot_ endp
codeseg     ends
            end
