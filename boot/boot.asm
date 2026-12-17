; Multiboot1 kernel entry point.
; GRUB scans the first 8 KiB of kernel.bin for the 4-byte aligned .multiboot
; header, loads PT_LOAD segments at 1 MiB, zeros .bss, switches to 32-bit
; protected mode, and jumps to _start with eax=0x2BADB002 and ebx=&mboot_info.

MAGICNB		equ 0x1BADB002
MBFLAGS		equ 0x00000003				; Bit 0: page-align modules, Bit 1: memory map
CHECKSUM	equ -(MAGICNB + MBFLAGS)	; Must satisfy magic + flags + checksum == 0

section .multiboot
align 4
	dd MAGICNB
	dd MBFLAGS
	dd CHECKSUM

; 16 KiB uninitialized kernel stack in .bss (zeroed by GRUB at load time).
; x86 stacks grow downward, so stack_top is placed after the reserved buffer.
section .bss
align 16
global stack_bottom
global stack_top

stack_bottom:
	resb 16384
stack_top:

section .text
global _start
extern kernel_main

_start:
	mov esp, stack_top
	xor ebp, ebp				; Terminate stack backtrace cleanly at the outermost frame
	call kernel_main
	cli
.hang:
	hlt
	jmp .hang

; Tell GNU ld that this object does not require an executable stack.
section .note.GNU-stack noalloc noexec nowrite progbits
