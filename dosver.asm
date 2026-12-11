;*-------------------------------------------------------------------------
;  DOSVER.ASM - DOS-family version reporter for CP/M-86 PC-MODE systems
;
;  Reports the normal PC/MS-DOS version when INT 21h/AH=30h returns a valid,
;  non-zero major version.
;  It also uses the historical 44h multiplex probes to identify DR DOS and
;  Concurrent DOS.  DOS 1.x has no standard AH=30h service, so that path is
;  reported as the deliberately generic "1.x0" fallback.
;-------------------------------------------------------------------------
program  segment
         assume cs:program, ds:program
            org    100h
_start:
            mov     dx, offset dos_version
            call    print_string
            mov     ax, 3000h
            int     21h
            or      al, al
            jnz     .chk_drdos
.old_dos:
            mov     ah, 9
            lea     dx, olddos
            int     21h
            jmp     .native
.chk_drdos:
            xchg    al,ah
            mov     bx,0
            call    print_ver
            stc
            mov     ax, 4452h
            int     21h
            jc      .chk_cdos
            call    fix_dr_ver
            mov     dx, offset dr_version
            call    print_string
            mov     bx,1
            call    print_ver
            jmp     .native
.chk_cdos:
            stc
            mov     ax, 4451h
            int     21h
            jc      .native
            push    ax              ; retain the existing multiplex fallback
            call    native_version
            jnc     .queried
            pop     ax
            call    fix_dr_ver
            cmp     ah,14h
            jz      .exit
            mov     dx, offset cdos_version
            call    print_string
            mov     bx,1
            call    print_ver
            jmp     short .exit
.queried:
            pop     dx              ; discard saved multiplex result
            jmp     short .print_native
.native:
            call    native_version
            jc      .exit
.print_native:
            call    fix_dr_ver      ; packed BDOS nibbles in AL
            mov     dx,offset bdos_version
            call    print_string
            mov     bx,1
            call    print_ver
.exit:
            lea     dx, eol
            call    print_string
            int     20h

; Return AX from S_BDOSVER (CX=0Ch), or carry if the host is unknown.
; E0h is unassigned by PC DOS. A nonzero vector alone cannot authorize
; calling it: a driver can own that interrupt. Recognize the resident
; module headers used by the supported PC-MODE and DOS Plus releases.
native_version:
            push    es
            push    si
            push    di
            cld
            xor     ax,ax
            mov     es,ax
            mov     dx,es:[0382h]   ; E0h handler's segment
            mov     bx,es:[0086h]   ; 21h handler's segment
            or      dx,dx
            jz      nv_unknown
            mov     es,dx
            cmp     byte ptr es:[0],0E9h
            jne     nv_unknown
            cmp     byte ptr es:[3],0E9h
            jne     nv_unknown
            cmp     dx,bx
            jne     nv_kernel
            ; PCTMP owns both vectors. Its identification follows two
            ; entry jumps, with an additional word in the CDOS editions.
            mov     di,6
            cmp     byte ptr es:[di],'C'
            je      nv_pctmp
            mov     di,8
nv_pctmp:
            mov     si,offset pc_id
            mov     cx,pc_id_len
            jmp     short nv_match
nv_kernel:
            ; XM identifies the resident E0h module as CCPM.SYS.
            mov     di,20
            mov     si,offset xm_id
            mov     cx,xm_id_len
            repe    cmpsb
            je      nv_call
            ; DOS Plus has a separate DOS dispatcher marked "85 DRI".
            mov     es,bx
            cmp     byte ptr es:[0],0E9h
            jne     nv_unknown
            cmp     byte ptr es:[3],0E9h
            jne     nv_unknown
            mov     di,14
            mov     si,offset plus_id
            mov     cx,plus_id_len
nv_match:
            repe    cmpsb
            jne     nv_unknown
nv_call:
            mov     cx,0Ch
            int     0E0h
            clc
            jmp     short nv_done
nv_unknown:
            stc
nv_done:
            pop     di
            pop     si
            pop     es
            ret

print_string:
            push    ax
            mov     ah, 09h
            int     21h
            pop     ax
            ret

print_ver:
            push    cx
            push    dx
            push    ax
            mov     al,ah
            xor     ah,ah
            call    convert
            mov     dl, '.'
            mov     ah, 02h
            int     21h
            pop     ax
            cmp     bx,1
            je      .nz_minor
            cmp     al, 10
            jge     .nz_minor
            push    ax
            mov     ah, 2
            mov     dl, '0'
            int     21h
            pop     ax
.nz_minor:
            xor     ah, ah
            call    convert
            pop     dx
            pop     cx
            ret

convert:
            push    ax
            push    bx
            push    dx
            push    di
            mov     bl, 10
            mov     di, offset digitend
.loop:
            dec     di
            div     bl
            add     ah, '0'
            mov     [di], ah
            xor     ah, ah
            test    al, al
            jnz     short .loop
            mov     ah, 9
            mov     dx, di
            int     21h
            pop     di
            pop     dx
            pop     bx
            pop     ax
            ret

fix_dr_ver:
            push    cx
            mov     ah, al
            mov     cl,4
            shr     ah, cl
            and     ah,0Fh
            and     al,0Fh
            pop     cx
            ret

pc_id       db 'COPYRIGHT(C)'
pc_id_len   equ $-pc_id
xm_id       db 'CCPM.SYS'
xm_id_len   equ $-xm_id
plus_id     db '85 DRI'
plus_id_len equ $-plus_id
bdos_version db 13,10,'BDOS $'
dos_version:
            db "PC/MS-DOS $"
cdos_version:
            db 0Ah,0Dh,"Concurrent BDOS $"
dr_version:
            db 0Ah,0Dh,"DR BDOS $"
olddos:
            db "1.X?$"
            db "000000"
digitend:   
            db "$"
eol:
            db 0Ah,0Dh,'$'
program  ends
         end _start
