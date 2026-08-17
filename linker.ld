ENTRY(_start)

SECTIONS
{
    . = 0x80000;

    .text :
    {
        KEEP(*(.text.boot))
        *(.text*)
    }

    .rodata : 
    {
        *(.rodata*)
    }

    .data :
    {
        *(.data*)
    }

    .bss : 
    {
        . = ALIGN(8);
        __bss_start = .;     /* Save starting memory address of .bss */
        *(.bss*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;       /* Save ending memory address of .bss */
    }

    _end = .;
}
