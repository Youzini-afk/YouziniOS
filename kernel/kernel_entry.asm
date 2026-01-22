; ============================================================================
; kernel_entry.asm - 内核入口点
; ============================================================================
; 这是从引导程序跳转到的第一个内核代码
; 负责调用 C 语言的 kernel_main 函数
; ============================================================================

[bits 32]

[extern kernel_main]            ; 声明外部的 C 函数

section .text
global _start

_start:
    ; QEMU debugcon marker: reached kernel entry
    mov dx, 0x00E9
    mov al, 'K'
    out dx, al

    ; 调用 C 内核主函数
    call kernel_main

    ; 如果 kernel_main 返回，进入无限循环
    jmp $
