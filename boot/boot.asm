; miniOS - Boot entry point
; Architecture: x86 32-bit
; Boot protocol: Multiboot 1

section .multiboot
align 4

MB_MAGIC    equ 0x1BADB002
MB_FLAGS    equ 0x00000003
MB_CHECKSUM equ -(MB_MAGIC + MB_FLAGS)

dd MB_MAGIC
dd MB_FLAGS
dd MB_CHECKSUM

section .bss
align 16

stack_bottom:
    resb 16384
stack_top:

section .text
global _start
extern kernel_main

_start:
    cli

    ; Initialize the kernel stack
    mov esp, stack_top
    and esp, 0xFFFFFFF0

    xor ebp, ebp

    ; Transfer control to the C kernel
    call kernel_main

.hang:
    hlt
    jmp .hang

section .note.GNU-stack noalloc noexec nowrite progbits