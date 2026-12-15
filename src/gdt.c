#include "gdt.h"
#include "vga.h"

extern void gdt_flush(struct gdt_ptr *gdtr);

static struct gdt_entry *const gdt = (struct gdt_entry *)GDT_ADDRESS;
static struct gdt_ptr gdtr;

static void gdt_set(int i, u32 base, u32 limit, u8 access, u8 flags)
{
	gdt[i].limit_low = limit & 0xFFFF;
	gdt[i].base_low = base & 0xFFFF;
	gdt[i].base_mid = (base >> 16) & (0xFF);
	gdt[i].access = access;
	gdt[i].gran = ((limit >> 16) & 0x0F) | (flags & 0xF0);
	gdt[i].base_high = (base >> 24) & 0xFF;
}

void gdt_init(void)
{
	gdt_set(0, 0, 0, 0x00, 0x00);
	gdt_set(1, 0, 0xFFFFF, 0x9A, 0xC0);
	gdt_set(2, 0, 0xFFFFF, 0x92, 0xC0);
	gdt_set(3, 0, 0xFFFFF, 0x92, 0xC0);
	gdt_set(4, 0, 0xFFFFF, 0xFA, 0xC0);
	gdt_set(5, 0, 0xFFFFF, 0xF2, 0xC0);
	gdt_set(6, 0, 0xFFFFF, 0xF2, 0xC0);

	gdtr.limit = sizeof(struct gdt_entry) * GDT_ENTRIES - 1;
	gdtr.base = GDT_ADDRESS;

	gdt_flush(&gdtr);
}

void gdt_dump(void)
{
	struct gdt_ptr cur;
    u32 cs, ds, ss;

    /* sgdt：让 CPU 把它【当前正在用】的 GDT 位置报告出来 */
    __asm__ volatile ("sgdt %0" : "=m"(cur));
    __asm__ volatile ("mov %%cs, %0" : "=r"(cs));
    __asm__ volatile ("mov %%ds, %0" : "=r"(ds));
    __asm__ volatile ("mov %%ss, %0" : "=r"(ss));

    kprintf("== GDT ==\n");
    kprintf("base=0x%08x limit=%u  CS=0x%02x DS=0x%02x SS=0x%02x\n",
            cur.base, (u32)cur.limit, cs, ds, ss);
    kprintf("sel  name    base     limit acc fl type ring\n");

    static const char *const names[GDT_ENTRIES] = {
        "null", "kcode", "kdata", "kstack", "ucode", "udata", "ustack"
    };

    struct gdt_entry *e = (struct gdt_entry *)cur.base;
    int count = (cur.limit + 1) / 8;
    for (int i = 0; i < count; i++) {
        u32 base  = e[i].base_low | ((u32)e[i].base_mid << 16) | ((u32)e[i].base_high << 24);
        u32 limit = e[i].limit_low | ((u32)(e[i].gran & 0x0F) << 16);
        const char *type = (e[i].access == 0) ? "-"
                         : !(e[i].access & 0x10) ? "sys"
                         : (e[i].access & 0x08) ? "code" : "data";
        const char *name = (cur.base == GDT_ADDRESS && i < GDT_ENTRIES) ? names[i] : type;
        kprintf("0x%02x %-7s %08x %05x %02x  %x  %-4s %d\n",
				i * 8, name, base, limit, e[i].access, (e[i].gran >> 4) & 0x0F,
				type, (e[i].access >> 5) & 0x03);
    }
}