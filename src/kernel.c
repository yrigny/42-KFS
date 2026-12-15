#include "vga.h"
#include "libk.h"
#include "keyboard.h"
#include "gdt.h"

void kernel_main(void)
{
	gdt_init();
	vga_init();
	gdt_dump();

    kprintk(KERN_DEBUG "VGA buffer at 0x%x\n", 0xB8000);
    kprintk(KERN_WARN  "Low memory: %d KB remaining\n", 512);
    kprintk(KERN_ERR   "Failed to load module: %s\n", "test.ko");
    kprintk(KERN_EMERG "Kernel panic: unhandled fault at 0x%x\n", 0xdeadbeef);
	kprintk(KERN_INFO  "System initialized successfully.\n");

	while (1) {
		__asm__ volatile ("hlt");
		// char c = keyboard_getc();
		// vga_putchar(c);
		// if (c == '\n') {
		// 	vga_print("> ");
		// }
	}
}
