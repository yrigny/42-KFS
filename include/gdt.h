#ifndef GDT_H
#define GDT_H

#include "types.h"

#define GDT_ADDRESS	0x00000800
#define GDT_ENTRIES	7

#define SEL_KCODE	0x08
#define SEL_KDATA	0x10
#define SEL_KSTACK	0x18
#define SEL_UCODE	(0x20 | 3)     /* 0x23 */
#define SEL_UDATA	(0x28 | 3)     /* 0x2B */
#define SEL_USTACK	(0x30 | 3)     /* 0x33 */

struct gdt_entry {
	u16 limit_low;
	u16 base_low;
	u8	base_mid;
	u8	access;
	u8	gran;
	u8	base_high;
} __attribute__((packed));

struct gdt_ptr {
	u16 limit;
	u32 base;
} __attribute__((packed));

void gdt_init(void);
void gdt_dump(void);

#endif
