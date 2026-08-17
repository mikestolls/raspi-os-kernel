.section ".text.boot"

.global _start

_start:
    // Read CPU ID; if not CPU 0, park in infinite loop
    mrs     x0, mpidr_el1       // read system register into x0
    and     x0, x0, #0xFF       // mask off all but first byte which is cpu id
    cbnz    x0, halt            // compare and branch if not zero. cpu !+ 0 jump to halt

    // set stack pointer to start before our code at 0x80000
    ldr     x0, =_start         // put addr 0x80000 into reg x0
    mov     sp, x0              // set stack pointer to 0x80000

    // zero out the .bss section
    ldr     x1, =__bss_start    // load x1 with bss start
    ldr     x2, =__bss_end      // load x2 with bss end
    
clear_bss:
    cmp     x1, x2
    b.ge    run_kernel          // if start addr >= end addr, skip to kernel_main
    str     xzr, [x1], #8       // write 8 byte zero and inc x1 by 8 bits
    b       clear_bss           // loop back around until run_kernel

run_kernel:
    bl      kernel_main         // call c function

halt:
    wfe                         // wait for an event
    b halt                      // branch back to infinite loop on halt
