; SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU-AWE
; awepause.asm - beta.134-awe.5 Win98 DOS box mute repro: a DOS AWE player that sets each voice up once, plays a note,
; goes quiet (no EMU8000 access) for PAUSE ticks (default 13 s: past the AWE32 MIDI Synth's 10 s take-back), then plays
; the same note again writing only the per-note registers (as a running player does: it never re-inits mid-run).
; Before awe.5 the second note came out muted (the MIDI Synth's chip reset cleared IFATN/IP/envelopes). Voice 3, ROM
; sample at 1000h (needs AWE32.RAW). Ends with 2 notes per second for 4 s (quick back and forth). nasm -f bin.
        org 100h
%ifndef PAUSE
%define PAUSE 237
%endif
        mov bx, 0A20h
        mov cx, 29 | 1 << 5
        mov ax, 0059h
        call wr
        mov cx, 30 | 1 << 5
        mov ax, 0020h
        call wr
        mov cx, 31 | 1 << 5
        mov ax, 0004h
        call wr
        mov si, tab             ; voice init (once)
        call list
        call keyon
        mov ax, 36              ; 2 s
        call delay
        call keyoff
        mov ax, PAUSE           ; quiet: no port access at all
        call delay
        mov si, note            ; next song: per-note registers only
        call list
        call keyon
        mov ax, 36
        call delay
        call keyoff
        mov ax, 18
        call delay
        mov bp, 8               ; quick notes
.q:     mov si, note
        call list
        call keyon
        mov ax, 5
        call delay
        call keyoff
        mov ax, 4
        call delay
        dec bp
        jnz .q
        mov dx, msg
        mov ah, 9
        int 21h
        mov ax, 4C00h
        int 21h

list:   lodsw                   ; port (0 = end)
        or ax, ax
        jz .x
        mov bx, ax
        lodsw
        mov cx, ax
        or cx, 3                ; voice 3
        lodsw
        call wr
        jmp list
.x:     ret
keyon:  mov bx, 0A20h
        mov cx, 5 << 5 | 3
        mov ax, 7F7Fh
        jmp wr
keyoff: mov bx, 0A20h
        mov cx, 5 << 5 | 3
        mov ax, 807Fh
        jmp wr
delay:   push es                 ; AX BIOS ticks
        push ax
        mov ax, 40h
        mov es, ax
        pop ax
        add ax, [es:6Ch]
        mov dx, ax
.w:     sti
        hlt
        mov ax, [es:6Ch]
        cmp ax, dx
        jne .w
        pop es
        ret
wr:     ; BX = data port, CX = pointer, AX = word
        push ax
        mov dx, 0E22h
        mov ax, cx
        out dx, ax
        pop ax
        mov dx, bx
        out dx, ax
        ret

tab:    dw 0A20h, 5 << 5, 0080h        ; DCYSUSV: envelope off while setting up
        dw 0A20h, 4 << 5, 8000h        ; ENVVOL
        dw 0A20h, 6 << 5, 8000h        ; ENVVAL
        dw 0A20h, 7 << 5, 7F7Fh        ; DCYSUS
        dw 0A22h, 4 << 5, 7F7Fh        ; ATKHLDV
        dw 0A22h, 5 << 5, 8000h        ; LFO1VAL
        dw 0A22h, 6 << 5, 7F7Fh        ; ATKHLD
        dw 0A22h, 7 << 5, 8000h        ; LFO2VAL
        dw 0E20h, 0 << 5, 0E000h       ; IP: initial pitch 1:1
        dw 0E20h, 1 << 5, 0FF00h       ; IFATN: cutoff FF, attenuation 0
        dw 0E20h, 2 << 5, 0000h        ; PEFE
        dw 0E20h, 3 << 5, 0000h        ; FMMOD
        dw 0E20h, 4 << 5, 0010h        ; TREMFRQ
        dw 0E20h, 5 << 5, 0010h        ; FM2FRQ2
        dw 0620h, 6 << 5, 1000h        ; PSST low: loop start 001000h
        dw 0622h, 6 << 5, 8000h        ; PSST high: pan 80h
        dw 0620h, 7 << 5, 9000h        ; CSL low: loop end 009000h
        dw 0622h, 7 << 5, 0000h        ; CSL high
        dw 0620h, 1 << 5, 0000h        ; PTRX low
        dw 0622h, 1 << 5, 4000h        ; PTRX high: pitch target 4000h
        dw 0620h, 0 << 5, 0000h        ; CPF low
        dw 0622h, 0 << 5, 4000h        ; CPF high: current pitch 4000h
        dw 0620h, 3 << 5, 0FFFFh       ; VTFT low: filter target open
        dw 0622h, 3 << 5, 0000h        ; VTFT high: volume target 0 (as awe/synth/test/scripts/t01_sine.awe)
        dw 0620h, 2 << 5, 0FFFFh       ; CVCF low: filter open
        dw 0622h, 2 << 5, 0000h        ; CVCF high: current volume 0
        dw 0A20h, 0 << 5, 1000h        ; CCCA low: start 001000h
        dw 0A22h, 0 << 5, 0000h        ; CCCA high: Q 0
        dw 0
note:   dw 0A20h, 5 << 5, 0080h        ; DCYSUSV: envelope off
        dw 0622h, 1 << 5, 4000h        ; PTRX high: pitch target
        dw 0622h, 0 << 5, 4000h        ; CPF high: current pitch
        dw 0620h, 3 << 5, 0FFFFh       ; VTFT
        dw 0622h, 3 << 5, 0000h
        dw 0620h, 2 << 5, 0FFFFh       ; CVCF
        dw 0622h, 2 << 5, 0000h
        dw 0620h, 6 << 5, 1000h        ; PSST
        dw 0622h, 6 << 5, 8000h
        dw 0620h, 7 << 5, 9000h        ; CSL
        dw 0622h, 7 << 5, 0000h
        dw 0A20h, 0 << 5, 1000h        ; CCCA
        dw 0A22h, 0 << 5, 0000h
        dw 0
msg     db 'AWEPAUSE: done', 13, 10, '$'
