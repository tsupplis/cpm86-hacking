;
;  Licensed under the MIT license. See LICENSE file in the project root for details.
;
; ospcmode: PC-DOS mode of CCP/M 3.1 and CDOS 4.1.
;
codeseg	segment	para public 'code'
dataseg segment para public 'data'
dataseg ends

	assume	cs:codeseg, ds:dataseg

;
; ms_p_cli: private CCP/M 3.1 and CDOS 4.1 PCTMP DOS loader (function 1).
; int ms_p_cli(char *opened_fcb, char *command)
; FCB must be a successfully opened 36-byte COM/EXE FCB in current user.
; command includes executable name and arguments (at most 127 characters).
; A successful DOS launch may transfer control back to PCTMP on exit.
; Returns loader status (0 success), or -1 unsupported/invalid input.
; Exact version/type gate: private PD/UDA layouts are not assumed on later OSes.
; Static buffers make this non-reentrant, like p_cli.
    bss mscli_pb:word,10
    bss mscli_line:byte,134
    bss mscli_entry:word,4
    public ms_p_cli_
ms_p_cli_ proc near
    push bp
    mov bp,sp
    push es
    push di
    push si
    push bx
    call pc_lookup
    or ax,ax
    jz mscli_no
    push ds
    pop es
    mov di,offset mscli_line
    mov cx,134
    xor ax,ax
    rep stosb
    mov si,word ptr 6[bp]
    mov di,offset mscli_line+1
    mov cx,128
mscli_copy:
    lodsb
    or al,al
    jz mscli_ready
    stosb
    loop mscli_copy
    jmp mscli_no             ; reject truncation
mscli_ready:
    mov ax,word ptr 4[bp]
    mov word ptr mscli_pb,ax
    mov word ptr mscli_pb+2,ds
    mov word ptr mscli_pb+4,offset mscli_line
    mov word ptr mscli_pb+6,ds
    mov word ptr mscli_pb+8,0 ; default user, as in BATCH
    mov dx,offset mscli_pb
    mov cx,1
    call dword ptr mscli_entry
    mov ax,bx
    jmp mscli_end
mscli_no:
    mov ax,0FFFFh
mscli_end:
    pop bx
    pop si
    pop di
    pop es
    pop bp
    ret
ms_p_cli_ endp

pc_lookup proc near
    mov cx,0Ch
    int 0E0h
    cmp al,31h                ; CCP/M-86 3.1 PC-MODE
    jb pc_lookup_no
    cmp al,41h                ; Concurrent DOS 4.1
    jbe mscli_version
    jmp pc_lookup_no
mscli_version:
    test ah,04h
    jnz mscli_supported
    jmp pc_lookup_no
mscli_supported:
    mov cx,9Ch
    int 0E0h
    mov di,64                 ; bound malformed/cyclic parent chains
mscli_parent:
    or bx,bx
    jnz mscli_name
    jmp pc_lookup_no
mscli_name:
    cmp word ptr es:8[bx],4350h ; PC
    jne mscli_next
    cmp word ptr es:10[bx],6D54h ; Tm
    jne mscli_next
    cmp byte ptr es:12[bx],70h ; p
    je mscli_found
mscli_next:
    mov bx,word ptr es:1Eh[bx]
    dec di
    jnz mscli_parent
    jmp pc_lookup_no
mscli_found:
    mov es,word ptr es:10h[bx] ; P_UDA
    mov bx,50h                ; U_INITCS
    mov ax,word ptr es:[bx]
    or ax,ax
    jz pc_lookup_no
    mov word ptr mscli_entry,3
    mov word ptr mscli_entry+2,ax
    ret
pc_lookup_no:
    xor ax,ax
    ret
pc_lookup endp

    public pcsysdisk_
pcsysdisk_ proc near
    push es
    push bx
    mov cx,0ch
    int 0e0h
    push ax
    mov cx,9ch
    int 0e0h
    pop ax
    cmp al,31h
    je pc_disk31
    cmp al,41h
    jne pc_disk_unknown
    mov bx,9dh
    jmp pc_disk_read
pc_disk31:
    mov bx,4bh
pc_disk_read:
    xor ax,ax
    mov al,es:[bx]
    inc ax
    jmp pc_disk_end
pc_disk_unknown:
    xor ax,ax
pc_disk_end:
    pop bx
    pop es
    ret
pcsysdisk_ endp

    public pcorder_
pcorder_ proc near
    push bp
    mov bp,sp
    push es
    push bx
    push si
    push di
    call pc_lookup
    or ax,ax
    jz pcorder_no
    mov dx,4[bp]
    mov cx,6
    call dword ptr mscli_entry
    mov ax,bx
    jmp pcorder_end
pcorder_no:
    mov ax,0ffffh
pcorder_end:
    pop di
    pop si
    pop bx
    pop es
    pop bp
    ret
pcorder_ endp

    public pcclean_
pcclean_ proc near
    push bp
    push bx
    push si
    push di
    push es
    xor cx,cx
    call dword ptr mscli_entry
    pop es
    pop di
    pop si
    pop bx
    pop bp
    ret
pcclean_ endp

codeseg	ends

	    end
