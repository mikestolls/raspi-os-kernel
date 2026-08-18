#include <stdint.h>

#include "drivers/console/console.h"
#include "shell.h"

// kernel entry
void kernel_main(void)
{
    console_init();

    shell_run();
}