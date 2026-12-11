/* 指定 ELF 入口符号（对应 boot/boot.asm 中 global 导出的 _start） */
ENTRY(_start)

/*
 * PHDRS 定义 ELF 的 Program Header（运行期内存加载段）：
 * PT_LOAD 表示“可加载段”，告诉 GRUB 启动时必须把这些段加载到物理内存中。
 * FLAGS 权限位：R(可读)=4, W(可写)=2, X(可执行)=1
 */
PHDRS
{
	text   PT_LOAD FLAGS(5); /* 5 = R(4)+X(1)：代码段只读可执行 */
	rodata PT_LOAD FLAGS(4); /* 4 = R：常量数据段仅可读 */
	data   PT_LOAD FLAGS(6); /* 6 = R(4)+W(2)：读写数据段与 BSS 共用 */
}

/*
 * SECTIONS 中每个输出段的语法结构为：
 *   输出段名 : { 输入段匹配规则 } :归属的PHDR
 * 例如下面的 .rodata : { *(.rodata) } :rodata：
 *   - 冒号前 `.rodata`：最终生成在 kernel.bin 里的输出段名称
 *   - 花括号内 `*(.rodata)`：`*` 匹配所有输入 .o 文件，收集其中所有 .rodata 输入段合并进来
 *   - 尾行冒号后 `:rodata`：将该输出段映射进上方 PHDRS 定义的 `rodata` PT_LOAD 段中以获得 FLAGS(4) 权限
 */
SECTIONS
{
	. = 1M;					/* 内核从物理地址 1 MiB (0x100000) 开始布局 */

	.text :
	{
		*(.multiboot)		/* 必须放在最前：GRUB 只扫描文件前 8 KiB 寻找 Multiboot1 头部 */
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
		/*
		 * COMMON 是编译器/汇编器自动生成的特殊伪段，用于存放未初始化的非 static 全局变量
		 * （试探性定义，由 ld 在链接时合并去重）。放入 .bss 可确保其随 .bss 一起被分配和清零。
		 */
		*(COMMON)
		*(.bss)
	} :data
}
