; ============================================================================
; boot.asm - YouziniOS 引导扇区（阶段 3：加载二阶段 loader）
; ============================================================================
; 说明：
; - 由于 VBE/图形初始化代码较多，阶段 3 开始引入二阶段 loader（boot/loader.asm）
; - 本文件保持为 512 字节引导扇区，仅负责加载 loader.bin 并跳转
; ============================================================================

[bits 16]
[org 0x7c00]

; Load the 2nd-stage loader higher to make room for a larger kernel at 0x1000.
LOADER_SEG equ 0x2000          ; 0x2000:0x0000 = 0x20000
LOADER_OFF equ 0x0000
LOADER_SECTORS equ 16           ; loader.bin 固定填充到 16 个扇区（8KB），位于扇区 2..17

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    sti

    mov [boot_drive], dl

    ; QEMU/Bochs debugcon (port 0xE9): mark boot sector started
    mov dx, 0x00E9
    mov al, 'B'
    out dx, al
    ; print boot drive number (DL)
    mov al, 'D'
    out dx, al
    mov al, '0'
    out dx, al
    mov al, 'x'
    out dx, al
    mov al, [boot_drive]
    call out_hex8

    ; DL = 启动驱动器号（由 BIOS 传入），直接保留给 loader 使用

    ; 将 loader 读入 0x2000:0x0000
    mov si, 3                   ; retry count
.read_loader_retry:
    ; reset disk and retry
    xor ah, ah
    mov dl, [boot_drive]
    int 0x13

    mov ax, LOADER_SEG
    mov es, ax
    mov bx, LOADER_OFF
    mov ch, 0                   ; cylinder 0
    mov dh, 0                   ; head 0
    mov cl, 2                   ; sector 2
    mov di, LOADER_SECTORS      ; remaining sectors

.read_one:
    mov ah, 0x02                ; read sectors
    mov al, 1                   ; read 1 sector (more compatible than multi-sector read)
    mov dl, [boot_drive]
    int 0x13
    jc .read_failed

    add bx, 512
    inc cl
    dec di
    jnz .read_one
    jmp .read_loader_ok

.read_failed:
    dec si
    jnz .read_loader_retry
    jmp disk_error
.read_loader_ok:

    ; loader loaded
    mov dx, 0x00E9
    mov al, 'b'
    out dx, al

    ; 跳转到 loader（保持 DL 不变）
    jmp LOADER_SEG:LOADER_OFF

disk_error:
    mov [disk_err], ah
    ; 简单提示：使用 BIOS TTY 输出 'E'，然后停机
    mov ah, 0x0e
    mov al, 'E'
    int 0x10
    ; debugcon
    mov dx, 0x00E9
    mov al, 'E'
    out dx, al
    ; print BIOS disk error code (AH) as two hex digits to debugcon
    mov al, '0'
    out dx, al
    mov al, 'x'
    out dx, al
    mov al, [disk_err]
    call out_hex8
hang:
    hlt
    jmp hang

boot_drive: db 0
disk_err: db 0

; AL = byte, prints two hex digits to debugcon (0xE9)
out_hex8:
    push ax
    push dx
    mov dx, 0x00E9
    mov ah, al
    shr al, 4
    call out_hex_nibble
    mov al, ah
    and al, 0x0F
    call out_hex_nibble
    pop dx
    pop ax
    ret

; AL = 0..15, prints one hex digit to debugcon (0xE9)
out_hex_nibble:
    cmp al, 9
    jbe .digit
    add al, 'A' - 10
    out dx, al
    ret
.digit:
    add al, '0'
    out dx, al
    ret

times 510-($-$$) db 0
dw 0xaa55
