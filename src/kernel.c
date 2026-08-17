#include <stdint.h>

#include "shell.h"

// used to freeze cpu until interupt
void freeze_cpu()
{
    // freeze cpu in infinite loop
    while (1)
    {
        __asm__ volatile("wfi");
    }
}

// kernel entry
void kernel_main(void)
{
    terminal_shell();
}