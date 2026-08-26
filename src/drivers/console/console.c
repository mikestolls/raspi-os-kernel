#include "console.h"

#define BSP_MMIO_BASE           0x3F000000 // this is base addr for raspberry pi 2 and 3
#define MAX_ACTIVE_CONSOLES     4

typedef struct
{
    device_t device;
    const console_ops_t* ops;
} console_instance_t;

// state management
static console_instance_t active_consoles[MAX_ACTIVE_CONSOLES];
static int active_count = 0;
static console_instance_t* primary_input = NULL;

// registered candidate driver lists
static const console_ops_t* candidate_drivers[] = {
    &console_uart0_ops,
    &console_uart1_ops,
    &console_fb_ops
};

void console_init(void)
{
    int candidate_count = sizeof(candidate_drivers) / sizeof(candidate_drivers[0]);

    // probe each driver to see if they can be activated
    for (int i = 0; i < candidate_count; i++)
    {
        const console_ops_t* ops = candidate_drivers[i];

        device_t device = {
            .name = ops->name,
            .base_addr = BSP_MMIO_BASE
        };

        // check if hardware exist
        if (ops->probe && ops->probe(&device) == 0)
        {
            // attempt to init if hardware is there
            if (ops->init && ops->init(&device) == 0)
            {
                if (active_count < MAX_ACTIVE_CONSOLES)
                {
                    active_consoles[active_count].device = device;
                    active_consoles[active_count].ops = ops;

                    if (ops->getc != NULL && (primary_input == NULL || ops->priority > primary_input->ops->priority))
                    {
                        // prioritize to highest number for input
                        primary_input = &active_consoles[active_count];
                    }

                    active_count++;
                }
            }
        }
    }
}

void console_putc(char c)
{
    // send the putc through to all active consoles
    for (int i = 0; i < active_count; i++)
    {
        if (active_consoles[i].ops->putc != NULL)
        {
            active_consoles[i].ops->putc(&active_consoles[i].device, c);
        }
    }
}

void console_puts(const char* str)
{
    if (str == NULL)
    {
        return;
    }

    while (*str)
    {
        console_putc(*str++);
    }
}

char console_getc(void)
{
    if (primary_input && primary_input->ops->getc)
    {
        return primary_input->ops->getc(&primary_input->device);
    }

    return 0;
}

void console_clear_screen(void)
{
    // send the clear command through
    for (int i = 0; i < active_count; i++)
    {
        if (active_consoles[i].ops->clear_screen != NULL)
        {
            active_consoles[i].ops->clear_screen(&active_consoles[i].device);
        }
    }
}