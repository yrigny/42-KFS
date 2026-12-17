#include "keyboard.h"
#include "io.h"

#define KEYBOARD_DATA_PORT		0x60
#define KEYBOARD_STATUS_PORT	0x64
#define KEYBOARD_OUTPUT_READY	0x01
#define KEYBOARD_RELEASE_MASK	0x80

/* Translation table for PS/2 Scan Code Set 1 (index = scancode). */
static const char	scancode_ascii_map[] = {
	0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
	'\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
	0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',
	'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
};

uint8_t	keyboard_read_scancode(void)
{
	while (!(inb(KEYBOARD_STATUS_PORT) & KEYBOARD_OUTPUT_READY))
		;
	return inb(KEYBOARD_DATA_PORT);
}

char	keyboard_getc(void)
{
	while (1) {
		uint8_t	scancode = keyboard_read_scancode();

		/* Ignore key releases (break codes have bit 7 set). */
		if (scancode & KEYBOARD_RELEASE_MASK)
			continue;

		if (scancode < sizeof(scancode_ascii_map)) {
			char	ascii = scancode_ascii_map[scancode];
			if (ascii != 0)
				return ascii;
		}
	}
}
