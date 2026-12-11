#include "vga.h"
#include "types.h"

/* 这两个符号在 boot.asm 里定义（栈的最低/最高地址） */
extern u8 stack_bottom[];
extern u8 stack_top[];

#define DUMP_MAX_WORDS 12
#define BT_MAX_DEPTH   8

void stack_dump(void)
{
	u32 esp, ebp, ss;

    /* 直接把 CPU 寄存器的值读到 C 变量里 */
    __asm__ volatile ("mov %%esp, %0" : "=r"(esp));
    __asm__ volatile ("mov %%ebp, %0" : "=r"(ebp));
    __asm__ volatile ("mov %%ss, %0"  : "=r"(ss));

    kprintf("== KERNEL STACK ==\n");
    kprintf("SS=0x%02x ESP=0x%08x EBP=0x%08x\n", ss, esp, ebp);
    kprintf("stack: 0x%08x .. 0x%08x (%u bytes, used %u)\n",
            (u32)stack_bottom, (u32)stack_top,
            (u32)(stack_top - stack_bottom), (u32)stack_top - esp);

    /* 1) 从 ESP（栈顶，地址最低）往上逐个 4 字节打印 */
    kprintf("-- dump (low -> high) --\n");
    u32 addr = esp;
    for (int n = 0; addr < (u32)stack_top && n < DUMP_MAX_WORDS; n++, addr += 4) {
        kprintf("0x%08x: 0x%08x", addr, *(u32 *)addr);
        if (addr == esp)     kprintf("  <- ESP");
        if (addr == ebp)     kprintf("  <- EBP (saved EBP)");
        if (addr == ebp + 4) kprintf("  <- return addr");
        kprintf("\n");
    }

    /* 2) 沿着 EBP 链回溯：每帧 [ebp]=上一帧 ebp，[ebp+4]=返回地址 */
    kprintf("-- backtrace --\n");
    u32 *frame = (u32 *)ebp;
    for (int d = 0; d < BT_MAX_DEPTH; d++) {
        if ((u8 *)frame < stack_bottom || (u8 *)(frame + 2) > stack_top)
            break;                       /* 超出栈范围（含 ebp==0）：到头了 */
        kprintf("#%d frame=0x%08x ret=0x%08x\n", d, (u32)frame, frame[1]);
        frame = (u32 *)frame[0];
    }
}
