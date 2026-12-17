#include "libk.h"
#include "vga.h"
#include "keyboard.h"
#include "gdt.h"
#include "shell.h"

#define LINE_BUF_SIZE	128
#define ASCII_PRINT_MIN	32
#define ASCII_PRINT_MAX	126

static void	shell_readline(char *buf, size_t cap)
{
	size_t	len = 0;

	while (1) {
		char	c = keyboard_getc();

		if (c == '\n' || c == '\r') {
			vga_putchar('\n');
			buf[len] = '\0';
			return;
		}
		if (c == '\b') {
			if (len > 0) {
				len--;
				vga_putchar('\b');
			}
		} else if (c >= ASCII_PRINT_MIN && c <= ASCII_PRINT_MAX && len + 1 < cap) {
			buf[len++] = c;
			vga_putchar(c);
		}
	}
}

void	kernel_main(void)
{
	char	line[LINE_BUF_SIZE];

	gdt_init();
	vga_init();
	gdt_dump();

	while (1) {
		vga_print("> ");
		shell_readline(line, sizeof(line));
		shell_execute(line);
	}
}
