; ============================================================================
; boot_stage1.asm - YouziniOS 引导扇区（阶段 1：Hello OS 备份）
; ============================================================================
; 说明：
; - 阶段 1 使用 VGA 文本显存输出彩色文字
; - 阶段 2 起 boot/boot.asm 将改为加载内核并进入保护模式
; ============================================================================

[bits 16]
[org 0x7c00]

start:
    cli

    xor ax, ax
    mov ds, ax
    mov ss, ax
    mov sp, 0x7c00

    sti

    mov ax, 0x0003
    int 0x10

    mov ah, 0x01
    mov cx, 0x2607
    int 0x10

    xor ax, ax
    mov ds, ax
    cld

    mov ax, 0xb800
    mov es, ax
    xor di, di
    xor dx, dx

    mov si, msg_border
    mov bl, 0x0B
    call print_color

    mov si, msg_title
    mov bl, 0x0F
    call print_color

    mov si, msg_border
    mov bl, 0x0B
    call print_color

    mov si, msg_blank
    call print_color

    mov si, msg_hello
    mov bl, 0x0A
    call print_color

    mov si, msg_version
    mov bl, 0x07
    call print_color

    mov si, msg_blank
    call print_color

    mov si, msg_ready
    mov bl, 0x0E
    call print_color

halt:
    hlt
    jmp halt

print_color:
.loop:
    lodsb
    test al, al
    jz .done

    cmp al, 10
    je .newline

    mov [es:di], al
    mov [es:di+1], bl
    add di, 2
    add dx, 2

    cmp dx, 160
    jne .loop
    xor dx, dx
    jmp .loop

.newline:
    mov ax, 160
    sub ax, dx
    add di, ax
    xor dx, dx
    jmp .loop

.done:
    ret

msg_border:   db "========================================", 10, 0
msg_title:    db "             YouziniOS v0.1             ", 10, 0
msg_blank:    db 10, 0
msg_hello:    db "  Hello, YouziniOS!", 10, 0
msg_version:  db "  A lightweight x86 operating system", 10, 0
msg_ready:    db "  [System Ready]", 10, 0

times 510-($-$$) db 0
dw 0xaa55

