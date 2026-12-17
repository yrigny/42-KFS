#ifndef GDT_H
#define GDT_H

#include "libk.h"

#define GDT_ADDRESS	0x00000800
#define GDT_ENTRIES	7

#define SEL_KCODE	0x08
#define SEL_KDATA	0x10
#define SEL_KSTACK	0x18
#define SEL_UCODE	(0x20 | 3)     /* 0x23 */
#define SEL_UDATA	(0x28 | 3)     /* 0x2B */
#define SEL_USTACK	(0x30 | 3)     /* 0x33 */

struct gdt_entry {
	uint16_t limit_low;
	uint16_t base_low;
	uint8_t	base_mid;
	uint8_t	access;
	uint8_t	gran;
	uint8_t	base_high;
} __attribute__((packed));

struct gdt_ptr {
	uint16_t limit;
	uint32_t base;
} __attribute__((packed));

void gdt_init(void);
void gdt_dump(void);

#endif
