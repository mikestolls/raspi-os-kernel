ENTRY(_start)

PHDRS
{
    text   PT_LOAD FLAGS(5); /* Read and execute */
    rodata PT_LOAD FLAGS(4); /* Read only */
    data   PT_LOAD FLAGS(6); /* Read and write */
}

SECTIONS
{
    . = 0x80000;

    .text :
    {
        KEEP(*(.text.boot))
        *(.text*)
    } :text

    .rodata : 
    {
        *(.rodata*)
    } :rodata

    .data :
    {
        *(.data*)
    } :data

    .bss : 
    {
        . = ALIGN(8);
        __bss_start = .;     /* Save starting memory address of .bss */
        *(.bss*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;       /* Save ending memory address of .bss */
    } :data

    _end = .;
}
