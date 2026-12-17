#include "libk.h"
#include "vga.h"

struct fmt_spec {
	int	left_align;
	int	zero_pad;
	int	width;
};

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
							struct fmt_spec spec, int allow_zero_pad)
{
	int	prefix_len = (int)strlen(prefix);
	int	pad = spec.width - (prefix_len + len);
	int	zero_pad = allow_zero_pad && spec.zero_pad && !spec.left_align;

	if (!spec.left_align && !zero_pad)
		fprint_pad(' ', pad);
	vga_print(prefix);
	if (zero_pad)
		fprint_pad('0', pad);
	for (int i = 0; i < len; i++)
		vga_putchar(str[i]);
	if (spec.left_align)
		fprint_pad(' ', pad);
}

static struct fmt_spec	parse_fmt_spec(const char **ptr)
{
	struct fmt_spec	spec = {0, 0, 0};

	while (**ptr == '-' || **ptr == '0') {
		if (**ptr == '-')
			spec.left_align = 1;
		else
			spec.zero_pad = 1;
		(*ptr)++;
	}
	while (**ptr >= '0' && **ptr <= '9') {
		spec.width = spec.width * 10 + (**ptr - '0');
		(*ptr)++;
	}
	return spec;
}

void	kvprintf(const char *fstr, va_list ap)
{
	for (const char *ptr = fstr; *ptr != '\0'; ptr++) {
		if (*ptr != '%') {
			vga_putchar(*ptr);
			continue;
		}
		ptr++;

		struct fmt_spec	spec = parse_fmt_spec(&ptr);
		char			buf[33];
		int				len;

		switch (*ptr) {
			case 'c': {
				char c = (char)va_arg(ap, int);
				fprint_padded("", &c, 1, spec, 0);
				break;
			}
			case 's': {
				const char *s = va_arg(ap, const char *);
				if (!s)
					s = "(null)";
				fprint_padded("", s, (int)strlen(s), spec, 0);
				break;
			}
			case 'd':
			case 'i': {
				int32_t		v = va_arg(ap, int32_t);
				const char	*prefix = (v < 0) ? "-" : "";
				/* Avoid signed overflow when negating INT32_MIN. */
				uint32_t	uv = (v < 0) ? (uint32_t)(-(v + 1)) + 1u : (uint32_t)v;
				len = format_uint(buf, uv, 10, "0123456789");
				fprint_padded(prefix, buf, len, spec, 1);
				break;
			}
			case 'u':
				len = format_uint(buf, va_arg(ap, uint32_t), 10, "0123456789");
				fprint_padded("", buf, len, spec, 1);
				break;
			case 'x':
				len = format_uint(buf, va_arg(ap, uint32_t), 16, "0123456789abcdef");
				fprint_padded("", buf, len, spec, 1);
				break;
			case 'X':
				len = format_uint(buf, va_arg(ap, uint32_t), 16, "0123456789ABCDEF");
				fprint_padded("", buf, len, spec, 1);
				break;
			case 'p': {
				const void *p = va_arg(ap, const void *);
				if (p) {
					len = format_uint(buf, (uint32_t)p, 16, "0123456789abcdef");
					fprint_padded("0x", buf, len, spec, 1);
				} else {
					fprint_padded("", "(nil)", 5, spec, 0);
				}
				break;
			}
			case '%':
				vga_putchar('%');
				break;
			case '\0':
				return;
			default:
				vga_putchar('%');
				vga_putchar(*ptr);
				break;
		}
	}
}

void	kprintf(const char *fstr, ...)
{
	va_list	ap;

	va_start(ap, fstr);
	kvprintf(fstr, ap);
	va_end(ap);
}

static uint8_t	level_to_color(const char **fstr)
{
	static const struct {
		char		code;
		vga_color_t	fg;
		vga_color_t	bg;
	} level_colors[] = {
		{ 0x01, VGA_COLOR_WHITE,       VGA_COLOR_RED   },
		{ 0x02, VGA_COLOR_LIGHT_RED,   VGA_COLOR_BLACK },
		{ 0x03, VGA_COLOR_LIGHT_BROWN, VGA_COLOR_BLACK },
		{ 0x04, VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK },
		{ 0x05, VGA_COLOR_DARK_GREY,   VGA_COLOR_BLACK },
	};
	char	level = (*fstr)[0];

	for (size_t i = 0; i < sizeof(level_colors) / sizeof(level_colors[0]); i++) {
		if (level == level_colors[i].code) {
			*fstr += 1;
			return vga_make_color(level_colors[i].fg, level_colors[i].bg);
		}
	}
	return vga_make_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

void	kprintk(const char *fstr, ...)
{
	uint8_t	saved_color = vga_get_color();
	uint8_t	msg_color = level_to_color(&fstr);
	va_list	ap;

	vga_set_color_raw(msg_color);
	va_start(ap, fstr);
	kvprintf(fstr, ap);
	va_end(ap);
	vga_set_color_raw(saved_color);
}
