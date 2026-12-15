#include "libk.h"
#include "vga.h"

static void	fprint_pad(char pad_char, int count)
{
	while (count-- > 0)
		vga_putchar(pad_char);
}

static int	format_uint(char *buf, uint32_t n, int base, const char *digits)
{
	char	tmp[32];
	int		len = 0;

	if (n == 0) {
		buf[0] = '0';
		buf[1] = '\0';
		return 1;
	}
	while (n > 0) {
		tmp[len++] = digits[n % (uint32_t)base];
		n /= (uint32_t)base;
	}
	for (int i = 0; i < len; i++)
		buf[i] = tmp[len - 1 - i];
	buf[len] = '\0';
	return len;
}

static void	fprint_padded(const char *prefix, const char *str, int len,
						int width, int left_align, int zero_pad)
{
	int	prefix_len = (int)strlen(prefix);
	int	pad = width - (prefix_len + len);

	if (!left_align && !zero_pad)
		fprint_pad(' ', pad);
	vga_print(prefix);
	if (!left_align && zero_pad)
		fprint_pad('0', pad);
	for (int i = 0; i < len; i++)
		vga_putchar(str[i]);
	if (left_align)
		fprint_pad(' ', pad);
}

void	kvprintf(const char *fstr, va_list ap)
{
	for (const char *ptr = fstr; *ptr != '\0'; ptr++) {
		if (*ptr != '%') {
			vga_putchar(*ptr);
			continue;
		}
		ptr++;	// Step to flags/width/specifier after '%'

		int left_align = 0;
		int zero_pad = 0;
		int width = 0;

		while (*ptr == '-' || *ptr == '0') {
			if (*ptr == '-')
				left_align = 1;
			else if (*ptr == '0')
				zero_pad = 1;
			ptr++;
		}
		if (left_align)
			zero_pad = 0;
		while (*ptr >= '0' && *ptr <= '9') {
			width = width * 10 + (*ptr - '0');
			ptr++;
		}

		char buf[33];
		int len;
		switch (*ptr) {
			case 'c': {	// Get the argument as int and cast to char
				char c = (char)va_arg(ap, int);
				fprint_padded("", &c, 1, width, left_align, 0);
				break;
			}
			case 's': {	// Handle null strings gracefully
				const char *s = va_arg(ap, const char *);
				if (!s)
					s = "(null)";
				fprint_padded("", s, (int)strlen(s), width, left_align, 0);
				break;
			}
			case 'd':	// Same as 'i' for signed decimal integers
			case 'i': {	// Get the argument as int32_t and print it
				int32_t v = va_arg(ap, int32_t);
				const char *prefix = (v < 0) ? "-" : "";
				uint32_t uv = (v < 0) ? (uint32_t)(-(v + 1)) + 1u : (uint32_t)v;
				len = format_uint(buf, uv, 10, "0123456789");
				fprint_padded(prefix, buf, len, width, left_align, zero_pad);
				break;
			}
			case 'u':	// Get the argument as uint32_t and print it in base 10
				len = format_uint(buf, va_arg(ap, uint32_t), 10, "0123456789");
				fprint_padded("", buf, len, width, left_align, zero_pad);
				break;
			case 'x':	// Get the argument as uint32_t and print it in base 16 (lowercase)
				len = format_uint(buf, va_arg(ap, uint32_t), 16, "0123456789abcdef");
				fprint_padded("", buf, len, width, left_align, zero_pad);
				break;
			case 'X':	// Get the argument as uint32_t and print it in base 16 (uppercase)
				len = format_uint(buf, va_arg(ap, uint32_t), 16, "0123456789ABCDEF");
				fprint_padded("", buf, len, width, left_align, zero_pad);
				break;
			case 'p': {	// Same as 'x' but with prefix "0x" for pointers
				const void *p = va_arg(ap, const void *);
				if (p) {
					len = format_uint(buf, (uint32_t)p, 16, "0123456789abcdef");
					fprint_padded("0x", buf, len, width, left_align, zero_pad);
				} else {	// handle null pointer gracefully
					fprint_padded("", "(nil)", 5, width, left_align, 0);
				}
				break;
			}
			case '%':	// Print a literal '%' character
				vga_putchar('%');
				break;
			case '\0':	// Format error: '%' at the end of the string with no specifier
				return;
			default:	// Handle unknown format specifiers by printing them literally
				vga_putchar('%');
				vga_putchar(*ptr);
				break;
		}
	}
}

void	kprintf(const char *fstr, ...)
{
	va_list	ap;	// A pointer to the variable arguments

	va_start(ap, fstr);	// Initialize ap to the address of the first argument after fstr
	kvprintf(fstr, ap);	// Call the function that handles the variable arguments
	va_end(ap);			// Clean up the variable argument list
}

static uint8_t	level_to_color(const char **fstr)
{
	unsigned char	level = (unsigned char)(*fstr)[0];
	uint8_t	color;

	switch (level) {
		case 0x01:	// KERN_EMERG
			color = vga_make_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
			*fstr += 1;
			break;
		case 0x02:	// KERN_ERR
			color = vga_make_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
			*fstr += 1;
			break;
		case 0x03:	// KERN_WARN
			color = vga_make_color(VGA_COLOR_LIGHT_BROWN, VGA_COLOR_BLACK);
			*fstr += 1;
			break;
		case 0x04:	// KERN_INFO
			color = vga_make_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
			*fstr += 1;
			break;
		case 0x05:	// KERN_DEBUG
			color = vga_make_color(VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK);
			*fstr += 1;
			break;
		default:
			color = vga_make_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
	}
	return color;
}

void	kprintk(const char *fstr, ...)
{
	uint8_t	saved_color = vga_get_color();	// Save the current VGA color
	uint8_t	msg_color = level_to_color(&fstr);	// Determine the color based on the log level

	vga_set_color(msg_color >> 4, msg_color & 0x0F);

	va_list	ap;
	va_start(ap, fstr);
	kvprintf(fstr, ap);	// Call the function that handles the variable arguments
	va_end(ap);

	vga_set_color_raw(saved_color);	// Restore the original VGA color
}
