#include "shell.h"
#include "vga.h"
#include "libk.h"
#include "gdt.h"
#include "io.h"

/* Stack bounds exported by boot/boot.asm. */
extern uint8_t stack_bottom[];
extern uint8_t stack_top[];

#define DUMP_MAX_WORDS		12
#define BT_MAX_DEPTH		8

#define ACPI_PM1A_CNT_PORT	0x604
#define ACPI_SHUTDOWN_CMD	0x2000
#define KBD_CMD_PORT		0x64
#define KBD_INPUT_FULL		0x02
#define KBD_RESET_CMD		0xFE

struct shell_cmd {
	const char	*name;
	void		(*fn)(void);
};

void	help(void)
{
	kprintf("Available commands:\n");
	kprintf("  help   - Show this help message\n");
	kprintf("  clear  - Clear the screen\n");
	kprintf("  stack  - Dump the kernel stack and backtrace\n");
	kprintf("  gdt    - Dump the Global Descriptor Table (GDT)\n");
	kprintf("  halt   - Halt the CPU\n");
	kprintf("  reboot - Reboot the system\n");
	kprintf("  echo   - Echo the input string\n");
}

void	stack_dump(void)
{
	uint32_t	esp;
	uint32_t	ebp;
	uint32_t	ss;

	__asm__ volatile ("mov %%esp, %0" : "=r"(esp));
	__asm__ volatile ("mov %%ebp, %0" : "=r"(ebp));
	__asm__ volatile ("mov %%ss, %0"  : "=r"(ss));

	kprintf("== KERNEL STACK ==\n");
	kprintf("SS=0x%02x ESP=0x%08x EBP=0x%08x\n", ss, esp, ebp);
	kprintf("stack: 0x%08x .. 0x%08x (%u bytes, used %u)\n",
			(uint32_t)stack_bottom, (uint32_t)stack_top,
			(uint32_t)(stack_top - stack_bottom), (uint32_t)stack_top - esp);

	/* Dump words from ESP (low address) upward toward stack_top. */
	kprintf("-- dump (low -> high) --\n");
	uint32_t addr = esp;
	for (int n = 0; addr < (uint32_t)stack_top && n < DUMP_MAX_WORDS; n++, addr += 4) {
		kprintf("0x%08x: 0x%08x", addr, *(uint32_t *)addr);
		if (addr == esp)
			kprintf("  <- ESP");
		if (addr == ebp)
			kprintf("  <- EBP (saved EBP)");
		if (addr == ebp + 4)
			kprintf("  <- return addr");
		kprintf("\n");
	}

	/* Walk EBP chain: each frame stores [ebp]=prev_ebp and [ebp+4]=ret_addr. */
	kprintf("-- backtrace --\n");
	uint32_t *frame = (uint32_t *)ebp;
	for (int d = 0; d < BT_MAX_DEPTH; d++) {
		if ((uint8_t *)frame < stack_bottom || (uint8_t *)(frame + 2) > stack_top)
			break;
		kprintf("#%d frame=0x%08x ret=0x%08x\n", d, (uint32_t)frame, frame[1]);
		frame = (uint32_t *)frame[0];
	}
}

void	halt(void)
{
	kprintf("Halting the CPU...\n");
	__asm__ volatile ("cli");
	outw(ACPI_PM1A_CNT_PORT, ACPI_SHUTDOWN_CMD);
	for (;;)
		__asm__ volatile ("hlt");
}

void	reboot(void)
{
	struct {
		uint16_t	limit;
		uint32_t	base;
	} __attribute__((packed)) empty_idt = {0, 0};

	kprintf("Rebooting the system...\n");
	__asm__ volatile ("cli");
	for (unsigned int poll = 0; poll < 65536; ++poll) {
		if (!(inb(KBD_CMD_PORT) & KBD_INPUT_FULL)) {
			outb(KBD_CMD_PORT, KBD_RESET_CMD);
			break;
		}
	}
	/* Fallback: trigger a triple fault via an empty IDT. */
	__asm__ volatile ("lidt %0\n\tud2" : : "m"(empty_idt) : "memory");
	for (;;)
		__asm__ volatile ("hlt");
}

int	shell_execute(const char *cmd)
{
	static const struct shell_cmd cmds[] = {
		{ "help",   help       },
		{ "clear",  vga_clear  },
		{ "stack",  stack_dump },
		{ "gdt",    gdt_dump   },
		{ "halt",   halt       },
		{ "reboot", reboot     },
	};

	if (cmd[0] == '\0')
		return 0;

	for (size_t i = 0; i < sizeof(cmds) / sizeof(cmds[0]); i++) {
		if (strcmp(cmd, cmds[i].name) == 0) {
			cmds[i].fn();
			return 0;
		}
	}

	if (strcmp(cmd, "echo") == 0) {
		vga_putchar('\n');
		return 0;
	}
	if (strncmp(cmd, "echo ", 5) == 0) {
		kprintf("%s\n", cmd + 5);
		return 0;
	}

	kprintf("mybash: %s: command not found\n", cmd);
	return 127;
}
