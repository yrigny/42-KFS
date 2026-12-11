; =============================================================================
; GRUB 如何使用本文件：
; 1. 本文件经 NASM 汇编为 boot.o，再由 linker.ld 链接进 kernel.bin，最后由
;    grub.cfg 中的 `multiboot /boot/kernel.bin` 按 Multiboot1 规范引导。
; 2. GRUB 启动时扫描 kernel.bin 前 8 KiB 内 4 字节对齐的 .multiboot 头部，
;    校验魔数与校验和通过后，按 ELF Program Headers (PT_LOAD) 将内核加载到
;    1 MiB 物理内存，分配并清零 .bss，切换 CPU 到 32 位保护模式（关中断/关分页），
;    随后在 eax=0x2BADB002、ebx=&multiboot_info 的状态下跳转到入口 _start。
; =============================================================================

MAGICNB		equ 0x1BADB002			; Multiboot1 固定魔数，供 GRUB 识别可引导内核
MBFLAGS		equ 0x00000003			; Bit0(0x1)=页对齐模块，Bit1(0x2)=请求 GRUB 提供内存映射信息
CHECKSUM	equ - (MAGICNB + MBFLAGS)	; 校验和：必须满足 magic + flags + checksum == 0（32位溢出语义）


; ===== Multiboot1 头部：GRUB 扫描前 8 KiB 以识别并加载内核 =====
section .multiboot
align 4							; Multiboot1 规范要求头部必须 4 字节对齐
	dd MAGICNB
	dd MBFLAGS
	dd CHECKSUM

; ===== 内核栈区（.bss 段）=====
; BSS = Block Started by Symbol（未初始化数据段）：
;   不占用磁盘上 kernel.bin 的实际字节，GRUB 加载时在内存中分配并清零。
section .bss
align 16
global stack_bottom
global stack_top

stack_bottom:
	; resb = Reserve Bytes（保留字节）：预留 16384 字节 (16 KiB) 空间但不写入磁盘。
	; 16 KiB 是早期内核常用的经验值（非固定要求，可按需改大；成熟系统会为每个线程/中断单独分配栈）。
	resb 16384
stack_top:
; stack_bottom / stack_top 只是地址标签（常量），并非可赋值的内存变量：
; x86 栈从高地址向低地址增长，因此栈顶标签 stack_top 放在 16 KiB 缓冲区末尾。

; ===== 内核代码入口（.text 段）=====
section .text
; global：将符号导出为全局可见，供链接器识别（linker.ld 中 ENTRY(_start) 依赖此导出）
; extern：声明外部符号（定义在 src/kernel.c），汇编阶段先占位，由 ld 链接时填入实际地址
global _start
extern kernel_main

_start:
	; esp = Extended Stack Pointer（32 位扩展栈指针寄存器），始终指向当前栈顶地址。
	; Multiboot1 不保证跳转时 esp 有效，运行 C 代码前必须先将其指向分配好的栈顶。
	; 注：GRUB 此时已将 multiboot_info 指针放在 ebx、魔数放在 eax，如需读取可先 push ebx / push eax。
	mov esp, stack_top
	call kernel_main			; 压入返回地址并跳转到 C 内核主函数
	cli							; 安全兜底：关闭硬件中断
.hang:
	hlt							; 让 CPU 休眠停机，防止返回后执行栈后方的无效内存
	jmp .hang

; 元数据段（GRUB 运行时不使用）：告诉 ld 本目标文件不需要可执行栈，消除链接警告
section .note.GNU-stack noalloc noexec nowrite progbits