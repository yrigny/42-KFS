#include "gdt.h"
#include "vga.h"

#define GDT_LIMIT_FLAT		0xFFFFF
#define GDT_FLAGS_4K_32		0xC0

#define GDT_ACCESS_KCODE	0x9A
#define GDT_ACCESS_KDATA	0x92
#define GDT_ACCESS_UCODE	0xFA
#define GDT_ACCESS_UDATA	0xF2

struct gdt_desc_spec {
	uint32_t	limit;
	uint8_t		access;
	uint8_t		flags;
};

static struct gdt_entry *const gdt = (struct gdt_entry *)GDT_ADDRESS;
static struct gdt_ptr gdtr;

static void	gdt_flush(const struct gdt_ptr *ptr)
{
	/* Reload GDTR, refresh data/stack segments, and far-jump to reload CS. */
	__asm__ volatile (
		"lgdt (%0)\n\t"
		"movw $0x10, %%ax\n\t"
		"movw %%ax, %%ds\n\t"
		"movw %%ax, %%es\n\t"
		"movw %%ax, %%fs\n\t"
		"movw %%ax, %%gs\n\t"
		"movw $0x18, %%ax\n\t"
		"movw %%ax, %%ss\n\t"
		"ljmp $0x08, $1f\n\t"
		"1:"
		:
		: "r"(ptr)
		: "eax", "memory"
	);
}

static void	gdt_set(int i, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags)
{
	gdt[i].limit_low = limit & 0xFFFF;
	gdt[i].base_low = base & 0xFFFF;
	gdt[i].base_mid = (base >> 16) & 0xFF;
	gdt[i].access = access;
	gdt[i].gran = ((limit >> 16) & 0x0F) | (flags & 0xF0);
	gdt[i].base_high = (base >> 24) & 0xFF;
}

static const char	*gdt_entry_type(uint8_t access)
{
	if (access == 0)
		return "-";
	if (!(access & 0x10))
		return "sys";
	return (access & 0x08) ? "code" : "data";
}

void	gdt_init(void)
{
	static const struct gdt_desc_spec specs[GDT_ENTRIES] = {
		{ 0,              0x00,             0x00            },
		{ GDT_LIMIT_FLAT, GDT_ACCESS_KCODE, GDT_FLAGS_4K_32 },
		{ GDT_LIMIT_FLAT, GDT_ACCESS_KDATA, GDT_FLAGS_4K_32 },
		{ GDT_LIMIT_FLAT, GDT_ACCESS_KDATA, GDT_FLAGS_4K_32 },
		{ GDT_LIMIT_FLAT, GDT_ACCESS_UCODE, GDT_FLAGS_4K_32 },
		{ GDT_LIMIT_FLAT, GDT_ACCESS_UDATA, GDT_FLAGS_4K_32 },
		{ GDT_LIMIT_FLAT, GDT_ACCESS_UDATA, GDT_FLAGS_4K_32 },
	};

	for (int i = 0; i < GDT_ENTRIES; i++)
		gdt_set(i, 0, specs[i].limit, specs[i].access, specs[i].flags);

	gdtr.limit = sizeof(struct gdt_entry) * GDT_ENTRIES - 1;
	gdtr.base = GDT_ADDRESS;

	gdt_flush(&gdtr);
}

void	gdt_dump(void)
{
	static const char *const names[GDT_ENTRIES] = {
		"null", "kcode", "kdata", "kstack", "ucode", "udata", "ustack"
	};
	struct gdt_ptr cur;
	uint32_t cs, ds, ss;

	/* Read the active GDTR and segment selectors directly from the CPU. */
	__asm__ volatile ("sgdt %0" : "=m"(cur));
	__asm__ volatile ("mov %%cs, %0" : "=r"(cs));
	__asm__ volatile ("mov %%ds, %0" : "=r"(ds));
	__asm__ volatile ("mov %%ss, %0" : "=r"(ss));

	kprintf("== GDT ==\n");
	kprintf("base=0x%08x limit=%u  CS=0x%02x DS=0x%02x SS=0x%02x\n",
			cur.base, (uint32_t)cur.limit, cs, ds, ss);
	kprintf("sel  name    base     limit acc fl type ring\n");

	struct gdt_entry *entries = (struct gdt_entry *)cur.base;
	int count = (cur.limit + 1) / 8;

	for (int i = 0; i < count; i++) {
		uint32_t base = entries[i].base_low
			| ((uint32_t)entries[i].base_mid << 16)
			| ((uint32_t)entries[i].base_high << 24);
		uint32_t limit = entries[i].limit_low
			| ((uint32_t)(entries[i].gran & 0x0F) << 16);
		const char *type = gdt_entry_type(entries[i].access);
		const char *name = (cur.base == GDT_ADDRESS && i < GDT_ENTRIES)
			? names[i] : type;

		kprintf("0x%02x %-7s %08x %05x %02x  %x  %-4s %d\n",
				i * 8, name, base, limit, entries[i].access,
				(entries[i].gran >> 4) & 0x0F,
				type, (entries[i].access >> 5) & 0x03);
	}
}
