#include "shell.h"

#include <stdint.h>
#include "memory.h"
#include "string.h"

#include "drivers/console/console.h"

#define SHELL_BUFFER_SIZE       64

void init_cursor(void) 
{

}

void process_command(const char* command)
{
    if (strcmp(command, "clear") == 0)
    {
        console_clear_screen();
    }
    else if (strcmp(command, "help") == 0) 
    {
        console_puts("Available commands:\r\n");
        console_puts("  clear - Wipes the terminal screen\r\n");
        console_puts("  help  - Displays this menu\r\n");
    }
    else if (command[0] != '\0') 
    {
        console_puts("Unknown command: ");
        console_puts(command);
        console_puts("\r\nType 'help' for available commands.\r\n");
    }
}

void shell_prompt()
{
    console_puts("> ");
}

// main terminal shell
void shell_run()
{
    init_cursor();

    console_puts("\n==============================================\n");
    console_puts("     Bare-Metal AArch64 Interactive Shell     \n");
    console_puts("==============================================\n");

    // create the buffer
    char buffer[SHELL_BUFFER_SIZE];
    uint32_t buf_idx = 0;
    memset(buffer, 0x0, SHELL_BUFFER_SIZE);

    shell_prompt();
    
    while (1)
    {
        char c = console_getc();

        if (c == 0)
        {
            continue;
        }

        if (c == '\r' || c == '\n')
        {
            // enter key pressed
            console_puts("\r\n");
            buffer[buf_idx] = '\0'; // null terminate the shell_buffer

            process_command(buffer);

            // reset the buffer 
            buf_idx = 0;
            memset(buffer, 0x0, SHELL_BUFFER_SIZE);
            shell_prompt();
        }
        else if (c == '\b' || c == 0x7F)
        {
            // backspace or delete 
            if (buf_idx > 0)
            {
                buf_idx--;
                buffer[buf_idx] = '\0';
                console_puts("\b \b"); // erase char on screen (backspace cursor, space char, backspace cursor again)
            }
        }
        else if (buf_idx < SHELL_BUFFER_SIZE - 1)
        {
            buffer[buf_idx++] = c;
            console_putc(c);
        }
    }
}