; ============================================================================
; loader.asm - YouziniOS 二阶段加载器（阶段 3A：VBE + 加载内核 + 进入保护模式）
; ============================================================================
; 加载地址：0x2000:0x0000（由 boot.asm 读入）
; ============================================================================

[bits 16]
[org 0x0000]

LOADER_PHYS_BASE equ 0x20000   ; must match boot.asm LOADER_SEG:LOADER_OFF

KERNEL_OFFSET equ 0x1000
; Loader moved up to 0x20000, allowing a much larger kernel at 0x1000.
KERNEL_SECTORS equ 240          ; 240*512=120KB
LOADER_SECTORS equ 16
KERNEL_LBA equ 1 + LOADER_SECTORS

; Prefer 800x600 for performance in QEMU/Win11
; (mode numbers are Bochs/QEMU VBE standard-ish, but we still validate via mode info)
VBE_MODE_PRIMARY equ 0x115
VBE_MODE_FALLBACK equ 0x114
VBE_LFB_BIT equ 0x4000

VBE_BUF_SEG equ 0x6000
VBE_BUF_OFF equ 0x0000

VBE_INFO_SEG equ 0x7000         ; 线性地址 0x70000
VBE_INFO_OFF equ 0x0000

SECTORS_PER_TRACK equ 18
HEADS equ 2

%macro DBG 1
    push ax
    push dx
    mov dx, 0x00E9
    mov al, %1
    out dx, al
    pop dx
    pop ax
%endmacro

start:
    cli
    ; DS=CS so loader data labels work at the new load address.
    push cs
    pop ds

    xor ax, ax
    mov es, ax

    ; Real-mode stack: keep it well above the kernel load region.
    mov ax, 0x9000
    mov ss, ax
    mov sp, 0xFFF0
    sti
    cld

    mov [boot_drive], dl

    call detect_disk
    DBG 'd'

    DBG 'A'
    ; Make sure BIOS interrupts are enabled before disk I/O.
    sti
    nop
    call load_kernel
    DBG 'L'
    call vbe_try_init
    DBG 'V'
    call copy_bios_font
    DBG 'F'
    DBG 'S'
    jmp switch_to_pm
    jmp $

; ============================================================================
; 从 BIOS 获取 8x16 字库并复制到 0x0000:0x7100（物理地址 0x71000）
; 这样内核在保护模式下可直接读取位图字形进行渲染
; ============================================================================
copy_bios_font:
    pusha

    ; INT 10h AX=1130h 获取字体信息，BH=06h 通常为 8x16 字体
    mov ax, 0x1130
    mov bh, 0x06
    int 0x10

    ; 返回 ES:BP 指向字体表（每字 16 字节，256 字符）
    push es
    pop ds
    mov si, bp

    mov ax, 0x7100
    mov es, ax
    xor di, di

    mov cx, 256*16
    cld
    rep movsb

    ; 恢复 ds=cs
    push cs
    pop ds

    popa
    ret

; ============================================================================
; VBE 初始化：设置图形模式并保存帧缓冲参数到 0x70000
; ============================================================================
vbe_try_init:
    ; Try preferred 800x600 modes first, then fallback to previous 1024x768 modes.
    mov cx, VBE_MODE_PRIMARY
    call vbe_set_mode_and_store_checked_800x600
    cmp ax, 0
    je .ok

    mov cx, VBE_MODE_FALLBACK
    call vbe_set_mode_and_store_checked_800x600
    cmp ax, 0
    je .ok

    mov cx, 0x118
    call vbe_set_mode_and_store
    cmp ax, 0
    je .ok

    mov cx, 0x117
    call vbe_set_mode_and_store
    cmp ax, 0
    je .ok

    ; 如果失败，继续（内核可自行处理/测试）
.ok:
    ret

; 输入：CX = mode
; 返回：AX=0 成功，AX=1 失败（仅当模式信息匹配 800x600 时视为成功）
vbe_set_mode_and_store_checked_800x600:
    call vbe_set_mode_and_store
    cmp ax, 0
    jne .fail

    ; Check stored width/height for 800x600
    xor ax, ax
    mov ds, ax
    mov si, VBE_INFO_SEG
    mov ds, si
    mov si, VBE_INFO_OFF

    mov ax, [ds:si+6]     ; width
    cmp ax, 800
    jne .fail2
    mov ax, [ds:si+8]     ; height
    cmp ax, 600
    jne .fail2

    ; restore ds=cs
    push cs
    pop ds
    xor ax, ax
    ret

.fail2:
    ; restore ds=cs
    push cs
    pop ds
.fail:
    mov ax, 1
    ret

; 输入：CX = mode
; 返回：AX=0 成功，AX=1 失败
vbe_set_mode_and_store:
    ; 设置模式（带 LFB）
    mov ax, 0x4F02
    mov bx, cx
    or bx, VBE_LFB_BIT
    int 0x10
    cmp ax, 0x004F
    jne .fail

    ; 查询模式信息
    mov ax, VBE_BUF_SEG
    mov es, ax
    mov di, VBE_BUF_OFF
    mov ax, 0x4F01
    mov cx, cx
    int 0x10
    cmp ax, 0x004F
    jne .fail

    ; 从 mode info block 中提取参数并写到 VBE_INFO
    xor ax, ax
    mov ds, ax

    mov ax, VBE_INFO_SEG
    mov es, ax
    mov di, VBE_INFO_OFF

    ; framebuffer physbase (dword) at +40
    mov ax, VBE_BUF_SEG
    mov ds, ax
    mov si, VBE_BUF_OFF
    add si, 40
    mov eax, [ds:si]
    mov [es:di], eax

    ; pitch (word) at +16 -> offset 4
    mov si, VBE_BUF_OFF
    add si, 16
    mov ax, [ds:si]
    mov [es:di+4], ax

    ; width (word) at +18 -> offset 6
    mov si, VBE_BUF_OFF
    add si, 18
    mov ax, [ds:si]
    mov [es:di+6], ax

    ; height (word) at +20 -> offset 8
    mov si, VBE_BUF_OFF
    add si, 20
    mov ax, [ds:si]
    mov [es:di+8], ax

    ; bpp (byte) at +25 -> offset 10
    mov si, VBE_BUF_OFF
    add si, 25
    mov al, [ds:si]
    mov [es:di+10], al

    ; restore ds=cs
    push cs
    pop ds

    xor ax, ax
    ret

.fail:
    mov ax, 1
    ret

; ============================================================================
; 读取内核：从 LBA=KERNEL_LBA 开始读取 KERNEL_SECTORS 到 0x0000:KERNEL_OFFSET
; ============================================================================
load_kernel:
    xor ax, ax
    mov es, ax
    mov bx, KERNEL_OFFSET

    mov si, KERNEL_LBA
    mov cx, KERNEL_SECTORS
.progress:
    DBG 'l'
.loop:
    mov [last_lba], si
    push bx
    push cx
    push si

    mov ax, si
    call read_sector_lba16
    jc .error

    pop si
    pop cx
    pop bx

    DBG 'R'

    add bx, 512
    jnc .no_carry
    ; BX wrapped past 0xFFFF, meaning the linear address advanced by 0x10000.
    ; Compensate by increasing ES by 0x1000 paragraphs (0x10000 bytes).
    mov ax, es
    add ax, 0x1000
    mov es, ax
.no_carry:
    inc si
    ; occasional progress marker every 32 sectors
    test cl, 0x1F
    jnz .skip_mark
    DBG '.'
.skip_mark:
    loop .loop
    ret

.error:
    ; 输出 'K' 表示读盘失败
    mov ah, 0x0e
    mov al, 'K'
    int 0x10
    DBG 'K'
    ; Debugcon: 错误码与 LBA
    DBG 'E'
    mov al, [last_err]
    call dbg_hex8
    DBG 'L'
    mov ax, [last_lba]
    call dbg_hex16
    jmp $

; 输入：AX = LBA(0..), ES:BX = dst
; 输出：CF=0 成功，CF=1 失败
read_sector_lba16:
    pusha

    mov [last_lba], ax
    mov byte [last_err], 0
    ; First-read debug marker (avoid spamming the console).
    cmp word [last_lba], KERNEL_LBA
    jne .no_first_mark
    cmp byte [dbg_first], 0
    jne .no_first_mark
    DBG 'r'
.no_first_mark:
    mov di, 3
.try_edd:
    cmp byte [edd_ok], 0
    je .retry_chs
.retry_ext:
    cmp word [last_lba], KERNEL_LBA
    jne .no_edd_mark
    cmp byte [dbg_first], 0
    jne .no_edd_mark
    DBG 'e'
.no_edd_mark:
    mov word [dap+2], 1
    mov word [dap+4], bx
    mov word [dap+6], es
    mov ax, [last_lba]
    mov word [dap+8], ax
    mov word [dap+10], 0
    mov word [dap+12], 0
    mov word [dap+14], 0
    mov si, dap
    mov ah, 0x42
    mov dl, [boot_drive]
    sti
    nop
    int 0x13
    jnc .ok
    mov [last_err], ah
    xor ah, ah
    mov dl, [boot_drive]
    int 0x13
    dec di
    jnz .retry_ext

.retry_chs:
    cmp word [last_lba], KERNEL_LBA
    jne .no_chs_mark
    cmp byte [dbg_first], 0
    jne .no_chs_mark
    DBG 'h'
.no_chs_mark:
    mov di, 3
    mov ax, [spt]
    cmp ax, 0
    jne .spt_ok
    mov ax, SECTORS_PER_TRACK
    mov [spt], ax
.spt_ok:
    mov ax, [heads]
    cmp ax, 0
    jne .heads_ok
    mov ax, HEADS
    mov [heads], ax
.heads_ok:
    mov ax, [last_lba]
    xor dx, dx
    div word [spt]              ; AX = temp, DX = sector_index
    mov [tmp_secidx], dx
    mov [tmp_tmp], ax           ; temp
    mov ax, [tmp_tmp]
    xor dx, dx
    div word [heads]            ; AX = cylinder, DX = head
    mov [tmp_cyl], ax
    mov [tmp_head], dx

    mov ah, 0x02
    mov al, 1
    mov ch, byte [tmp_cyl]
    mov dh, byte [tmp_head]
    mov cl, byte [tmp_secidx]
    inc cl                      ; sector = index + 1
    mov al, byte [tmp_cyl+1]
    and al, 0x03
    shl al, 6
    or cl, al                   ; cylinder high bits into CL[6:7]
    mov dl, [boot_drive]
    sti
    nop
    int 0x13
    jnc .ok

    mov [last_err], ah
    xor ah, ah
    mov dl, [boot_drive]
    int 0x13
    dec di
    jnz .retry_chs
    jmp .fail

.ok:
    cmp word [last_lba], KERNEL_LBA
    jne .no_ok_mark
    cmp byte [dbg_first], 0
    jne .no_ok_mark
    DBG 'R'
    mov byte [dbg_first], 1
.no_ok_mark:
    popa
    clc
    ret

.fail:
    popa
    stc
    ret

; ============================================================================
; 进入保护模式（与阶段2一致）
; ============================================================================
gdt_start:
gdt_null: dq 0
gdt_code:
    dw 0xffff
    dw 0x0000
    db 0x00
    db 10011010b
    db 11001111b
    db 0x00
gdt_data:
    dw 0xffff
    dw 0x0000
    db 0x00
    db 10010010b
    db 11001111b
    db 0x00
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd LOADER_PHYS_BASE + gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

switch_to_pm:
    DBG 'P'
    cli

    ; A20
    in al, 0x92
    or al, 2
    out 0x92, al
    DBG 'a'

    lgdt [gdt_descriptor]
    DBG 'g'
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    DBG 'c'
    jmp CODE_SEG:init_pm

[bits 32]
init_pm:
    ; debugcon marker: entered protected mode
    mov dx, 0x00E9
    mov al, 'p'
    out dx, al
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov ebp, 0x90000
    mov esp, ebp

    mov eax, KERNEL_OFFSET
    mov dx, 0x00E9
    mov al, 'J'
    out dx, al
    jmp eax

[bits 16]
boot_drive: db 0
tmp_cyl: dw 0
tmp_head: dw 0
tmp_secidx: dw 0
tmp_tmp: dw 0
last_err: db 0
last_lba: dw 0
spt: dw SECTORS_PER_TRACK
heads: dw HEADS
edd_ok: db 0
dbg_first: db 0
dap:
    db 0x10
    db 0
    dw 1
    dw 0
    dw 0
    dw 0
    dw 0
    dw 0

; Debugcon hex helpers (port 0xE9)
dbg_hex8:
    push ax
    push dx
    mov dx, 0x00E9
    mov ah, al
    shr al, 4
    call dbg_hex_nibble
    mov al, ah
    and al, 0x0F
    call dbg_hex_nibble
    pop dx
    pop ax
    ret

dbg_hex16:
    push ax
    push bx
    mov bx, ax
    mov al, bh
    call dbg_hex8
    mov al, bl
    call dbg_hex8
    pop bx
    pop ax
    ret

dbg_hex_nibble:
    cmp al, 9
    jbe .digit
    add al, 'A' - 10
    mov dx, 0x00E9
    out dx, al
    ret
.digit:
    add al, '0'
    mov dx, 0x00E9
    out dx, al
    ret

; Detect disk geometry + EDD support
detect_disk:
    pusha
    mov byte [edd_ok], 0

    mov al, [boot_drive]
    cmp al, 0x80
    jb .noedd

    mov ax, 0x4100
    mov bx, 0x55AA
    mov dl, [boot_drive]
    int 0x13
    jc .noedd
    cmp bx, 0xAA55
    jne .noedd
    test cx, 1
    jz .noedd
    mov byte [edd_ok], 1
.noedd:
    mov ah, 0x08
    mov dl, [boot_drive]
    int 0x13
    jc .done
    mov ax, 0
    mov al, cl
    and ax, 0x3F                ; sectors per track
    mov [spt], ax
    mov ax, 0
    mov al, dh
    inc ax                      ; heads count
    mov [heads], ax
.done:
    popa
    ret
