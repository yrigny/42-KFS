; void gdt_flush(struct gdt_ptr *gdtr);
; global：导出 gdt_flush 符号，使 C 代码（src/gdt.c）在链接后能够调用它
global gdt_flush

section .text
gdt_flush:
	; esp 指向栈顶：call gdt_flush 时将返回地址压在 [esp]，
	; 因此 C 调用者传入的第一个参数 gdtr 位于 [esp + 4]
	mov eax, [esp + 4]
	lgdt [eax]

	mov ax, 0x10
	mov ds, ax
	mov es, ax
	mov fs, ax
	mov gs, ax
	mov ax, 0x18
	mov ss, ax

	jmp 0x08:.reload_cs
.reload_cs:
	ret

; 告诉链接器 ld 不需要可执行栈，消除链接警告
section .note.GNU-stack noalloc noexec nowrite progbits
