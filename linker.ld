ENTRY(_start)

/* Program headers with segment permissions: R=4, W=2, X=1 */
PHDRS
{
	text   PT_LOAD FLAGS(5); /* R + X */
	rodata PT_LOAD FLAGS(4); /* R */
	data   PT_LOAD FLAGS(6); /* R + W */
}

SECTIONS
{
	. = 1M;					/* Load kernel starting at 1 MiB */

	.text :
	{
		*(.multiboot)		/* Keep Multiboot1 header within the first 8 KiB */
		*(.text)
	} :text

	.rodata :
	{
		*(.rodata)
	} :rodata

	.data :
	{
		*(.data)
	} :data

	.bss :
	{
		*(COMMON)			/* Merge any tentative globals into .bss */
		*(.bss)
	} :data
}
