; ============================================================================
; boot_stage2.asm - YouziniOS 引导扇区（阶段 2：加载内核 + 进入保护模式）
; ============================================================================
; 说明：
; - 阶段 2/2C（文本模式 + Shell）使用本引导扇区
; - 阶段 3 起将引入二阶段 loader，以容纳 VBE/图形初始化等功能
; ============================================================================

[bits 16]
[org 0x7c00]

; ----------------------------------------------------------------------------
; 常量定义
; ----------------------------------------------------------------------------
KERNEL_OFFSET equ 0x1000        ; 内核加载到内存的位置
; 注意：BIOS int 13h 的 CHS 读取一次不能跨越太多扇区；阶段 2 先用小值确保稳定
KERNEL_SECTORS equ 16           ; 要加载的扇区数（8KB，上限 2..17 扇区，适合软盘一磁道）

; ============================================================================
; 程序入口
; ============================================================================
start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    cld                         ; 确保字符串指令向前读取

    ; 保存启动驱动器号
    mov [BOOT_DRIVE], dl

    ; 清屏
    mov ax, 0x0003
    int 0x10
    ; BIOS 中断可能修改段寄存器，这里恢复到我们期望的状态
    xor ax, ax
    mov ds, ax
    mov es, ax

    ; 显示启动信息
    mov si, msg_booting
    call print_string
    xor ax, ax
    mov ds, ax
    mov es, ax

    ; 加载内核
    call load_kernel

    ; 切换到保护模式
    call switch_to_pm

    jmp $                       ; 不应该到达这里

; ============================================================================
; 函数：print_string
; 功能：打印字符串
; 输入：SI = 字符串地址
; ============================================================================
print_string:
    pusha
.loop:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0e
    int 0x10
    jmp .loop
.done:
    popa
    ret

; ============================================================================
; 函数：load_kernel
; 功能：从磁盘加载内核到内存
; ============================================================================
load_kernel:
    mov si, msg_loading
    call print_string
    xor ax, ax
    mov ds, ax
    mov es, ax
    
    ; 设置参数
    ; 注意：确保 ES=0，否则 BIOS 读盘会把数据写到错误位置
    xor ax, ax
    mov es, ax
    mov bx, KERNEL_OFFSET       ; ES:BX = 目标地址
    mov al, KERNEL_SECTORS      ; 要读取的扇区数
    mov dl, [BOOT_DRIVE]        ; 驱动器号
    mov cl, 2                   ; 从第 2 扇区开始（第 1 扇区是引导扇区）
    mov dh, 0                   ; 磁头 0
    mov ch, 0                   ; 柱面 0
    
    ; 读盘前先 reset 一下（更稳）
    mov ah, 0x00
    int 0x13

    call disk_read

    mov si, msg_loaded
    call print_string
    ret

; ============================================================================
; 函数：disk_read
; 功能：读取磁盘扇区
; 输入：AL = 扇区数, CH = 柱面, CL = 起始扇区, DH = 磁头, DL = 驱动器, ES:BX = 目标
; ============================================================================
disk_read:
    pusha
    push ax                     ; 保存要读取的扇区数
    
    mov ah, 0x02                ; BIOS 读取扇区功能
    int 0x13

    jc .error                   ; 如果出错（CF=1）

    pop bx                      ; 恢复期望的扇区数到 BX（BL）
    cmp al, bl                  ; 比较实际读取的扇区数
    jne .error

    popa
    ret

.error:
    mov si, msg_disk_error
    call print_string
    jmp $

; ============================================================================
; GDT（全局描述符表）
; ============================================================================
gdt_start:

; 空描述符（必须）
gdt_null:
    dq 0

; 代码段描述符
gdt_code:
    dw 0xffff                   ; 段限长 0-15
    dw 0x0000                   ; 基地址 0-15
    db 0x00                     ; 基地址 16-23
    db 10011010b                ; 访问字节
    db 11001111b                ; 标志 + 段限长 16-19
    db 0x00                     ; 基地址 24-31

; 数据段描述符
gdt_data:
    dw 0xffff
    dw 0x0000
    db 0x00
    db 10010010b
    db 11001111b
    db 0x00

gdt_end:

; GDT 描述符
gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; GDT 大小
    dd gdt_start                ; GDT 地址

; 段选择子
CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

; ============================================================================
; 函数：switch_to_pm
; 功能：切换到 32 位保护模式
; ============================================================================
switch_to_pm:
    cli                         ; 关闭中断

    ; 启用 A20 地址线
    in al, 0x92
    or al, 2
    out 0x92, al

    ; 加载 GDT
    lgdt [gdt_descriptor]

    ; 设置 CR0 的 PE 位，进入保护模式
    mov eax, cr0
    or eax, 1
    mov cr0, eax

    ; 远跳转到 32 位代码，刷新 CPU 流水线
    jmp CODE_SEG:init_pm

; ============================================================================
; 32 位保护模式代码
; ============================================================================
[bits 32]

init_pm:
    ; 初始化段寄存器
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; 设置栈指针
    mov ebp, 0x90000
    mov esp, ebp
    
    ; 跳转到内核
    mov eax, KERNEL_OFFSET
    jmp eax

; ============================================================================
; 数据区
; ============================================================================
[bits 16]
BOOT_DRIVE:     db 0
msg_booting:    db "YouziniOS Bootloader v0.1", 13, 10, 0
msg_loading:    db "Loading kernel...", 13, 10, 0
msg_loaded:     db "Kernel loaded. Switching to protected mode...", 13, 10, 0
msg_disk_error: db "Disk read error!", 13, 10, 0

; ============================================================================
; 引导扇区填充和签名
; ============================================================================
times 510-($-$$) db 0
dw 0xaa55

