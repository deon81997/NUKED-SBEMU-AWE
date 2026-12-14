; SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU
; RTEOI.COM - a game-style IRQ 0 handler that ends with ROTATING EOIs (as uCDD 0.9.5-a4 now accepts):
; 18 ticks with A0h (rotate on non-specific EOI), 18 ticks with E0h (rotate on specific EOI, level 0),
; then C7h (IRQ 0 highest again) and the BIOS handler back. Run it with SBEMU (+ uCDD) resident.
; Output: "RTEOI PASS a0=18 e0=18" (errorlevel 0) or "RTEOI FAIL ..." (errorlevel 1) when ticks stop for 5 s (RTC).
; Build: nasm -f bin -o RTEOI.COM rteoi.asm
    org 100h
    mov ax, 3508h
    int 21h
    mov [old8], bx
    mov [old8+2], es
    mov ax, 2508h
    mov dx, irq0
    int 21h
    call rtc_sec
    mov [t0], al
.wait:
    cmp byte [cnt_e0], 18
    jae .done
    call rtc_sec
    cmp al, [t0]
    je .wait
    mov [t0], al
    inc byte [secs]
    cmp byte [secs], 5
    jb .wait
    mov byte [fail], 1
.done:
    cli
    mov al, 0c7h            ; priority back: IRQ 7 lowest, IRQ 0 highest
    out 20h, al
    push ds
    lds dx, [old8]
    mov ax, 2508h
    int 21h
    pop ds
    sti
    mov dx, msg_pass
    cmp byte [fail], 0
    je .p
    mov dx, msg_fail
.p: mov ah, 9
    int 21h
    mov al, [cnt_a0]
    call dec2
    mov dx, msg_e0
    mov ah, 9
    int 21h
    mov al, [cnt_e0]
    call dec2
    mov dx, crlf
    mov ah, 9
    int 21h
    mov al, [fail]
    mov ah, 4ch
    int 21h

irq0:
    push ax
    cmp byte [cs:cnt_a0], 18
    jae .e0
    inc byte [cs:cnt_a0]
    mov al, 0a0h            ; rotate on non-specific EOI
    jmp .out
.e0:
    inc byte [cs:cnt_e0]
    mov al, 0e0h            ; rotate on specific EOI, level 0
.out:
    out 20h, al
    pop ax
    iret

rtc_sec:                    ; AL = RTC seconds register (BCD or binary, only compared)
    mov al, 0
    out 70h, al
    in al, 71h
    ret

dec2:                       ; print AL (0-99)
    aam
    add ax, 3030h
    push ax
    mov dl, ah
    mov ah, 2
    int 21h
    pop ax
    mov dl, al
    mov ah, 2
    int 21h
    ret

old8 dd 0
t0 db 0
secs db 0
fail db 0
cnt_a0 db 0
cnt_e0 db 0
msg_pass db 'RTEOI PASS a0=$'
msg_fail db 'RTEOI FAIL (ticks stopped) a0=$'
msg_e0 db ' e0=$'
crlf db 13, 10, '$'
