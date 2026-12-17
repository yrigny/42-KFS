#include "vga.h"
#include "io.h"

#define VGA_WIDTH		80
#define VGA_HEIGHT		25
#define VGA_MEMORY		((uint16_t *)0xB8000)

/* VGA CRTC registers for hardware cursor updates. */
#define VGA_CTRL_REG	0x3D4
#define VGA_DATA_REG	0x3D5
#define VGA_CURSOR_HI	0x0E
#define VGA_CURSOR_LO	0x0F

static size_t	vga_row;
static size_t	vga_col;
static uint8_t	vga_color;

static uint16_t	vga_entry(char c, uint8_t color)
{
	return (uint16_t)(unsigned char)c | ((uint16_t)color << 8);
}

static void	vga_scroll(void)
{
	uint16_t	*vga = VGA_MEMORY;
	uint8_t		blank_color = vga_make_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
	uint16_t	blank = vga_entry(' ', blank_color);

	memmove(vga, vga + VGA_WIDTH, sizeof(uint16_t) * VGA_WIDTH * (VGA_HEIGHT - 1));
	for (size_t i = (VGA_HEIGHT - 1) * VGA_WIDTH; i < VGA_WIDTH * VGA_HEIGHT; i++)
		vga[i] = blank;

	vga_row = VGA_HEIGHT - 1;
	vga_col = 0;
}

uint8_t	vga_make_color(vga_color_t fg, vga_color_t bg)
{
	return (uint8_t)(fg | (bg << 4));
}

void	vga_set_color(vga_color_t fg, vga_color_t bg)
{
	vga_color = vga_make_color(fg, bg);
}

void	vga_set_color_raw(uint8_t color)
{
	vga_color = color;
}

uint8_t	vga_get_color(void)
{
	return vga_color;
}

void	vga_init(void)
{
	vga_color = vga_make_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
	vga_clear();
}

void	vga_clear(void)
{
	uint16_t	*vga = VGA_MEMORY;
	uint16_t	blank = vga_entry(' ', vga_color);

	for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
		vga[i] = blank;
	vga_row = 0;
	vga_col = 0;
	vga_update_cursor();
}

void	vga_putchar(char c)
{
	uint16_t	*vga = VGA_MEMORY;

	if (c == '\n') {
		vga_row++;
		vga_col = 0;
	} else if (c == '\b') {
		if (vga_col > 0 || vga_row > 0) {
			if (vga_col > 0) {
				vga_col--;
			} else {
				vga_row--;
				vga_col = VGA_WIDTH - 1;
			}
			vga[vga_row * VGA_WIDTH + vga_col] = vga_entry(' ', vga_color);
		}
	} else if (c == '\t') {
		vga_col = (vga_col + 8) & ~(size_t)7;
	} else {
		vga[vga_row * VGA_WIDTH + vga_col] = vga_entry(c, vga_color);
		vga_col++;
	}

	if (vga_col >= VGA_WIDTH) {
		vga_col = 0;
		vga_row++;
	}
	if (vga_row >= VGA_HEIGHT)
		vga_scroll();

	vga_update_cursor();
}

void	vga_print(const char *str)
{
	while (*str)
		vga_putchar(*str++);
}

void	vga_update_cursor(void)
{
	uint16_t	pos = vga_row * VGA_WIDTH + vga_col;

	outb(VGA_CTRL_REG, VGA_CURSOR_HI);
	outb(VGA_DATA_REG, (uint8_t)(pos >> 8));
	outb(VGA_CTRL_REG, VGA_CURSOR_LO);
	outb(VGA_DATA_REG, (uint8_t)(pos & 0xFF));
}
