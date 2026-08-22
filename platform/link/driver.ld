OUTPUT_FORMAT("elf32-i386")
ENTRY(main)

SECTIONS
{
	. = 0x1000; /* leave NULL page unmapped in logic; avoid code at address 0 */

	.text :
	{
		*(.text)
		*(.text.*)
		*(.gnu.linkonce.t*)
	}

	.data :
	{
		*(.data)
		*(.rodata*)
	}

	.bss :
	{
		*(COMMON*)
		*(.bss*)
	}
}
