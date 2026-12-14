; IFTEST.COM - real-mode INT 2Dh (AMIS, SBEMU's TSR interrupt = an IRET-type RMCB) for AH=0..FFh, AL=0, with
; interrupts on and CF set; prints how many calls came back with IF=0 (want 0) and how many with CF still set.
; nasm -f bin iftest.asm -o IFTEST.COM
org 100h
        xor si, si              ; IF=0 count
        xor di, di              ; CF=1 count
        xor bx, bx
next:   mov ah, bl
        xor al, al
        push bx
        sti
        stc
        int 2Dh
        pushf
        pop dx
        pop bx
        test dx, 200h
        jnz ifok
        inc si
ifok:   test dx, 1
        jz cfok
        inc di
cfok:   sti
        inc bl
        jnz next
        mov dx, m1
        call puts
        mov ax, si
        call putn
        mov dx, m2
        call puts
        mov ax, di
        call putn
        mov dx, m3
        call puts
        mov ax, 4C00h
        int 21h
puts:   mov ah, 9
        int 21h
        ret
putn:   mov cx, 10              ; AX decimal
        xor bp, bp
.d:     xor dx, dx
        div cx
        push dx
        inc bp
        test ax, ax
        jnz .d
.p:     pop dx
        add dl, '0'
        mov ah, 2
        int 21h
        dec bp
        jnz .p
        ret
m1:     db 'IFTEST: IF=0 after INT 2Dh: $'
m2:     db ' of 256, CF=1: $'
m3:     db 13, 10, '$'
