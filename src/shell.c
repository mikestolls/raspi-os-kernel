#include "shell.h"

#include <stdint.h>
#include "memory.h"
#include "string.h"

// Raspberry PI 3 MMIO Base and UART0 Data Register Address
#define MMIO_BASE       0x3F000000
#define UART0_DR        ((volatile uint32_t*)(MMIO_BASE + 0x201000))
#define UART0_FR        ((volatile uint32_t*)(MMIO_BASE + 0x201018))

// Flag Register Bit 4: RXFE (Receive FIFO Empty)
#define UART_FR_RXFE    (1 << 4)

#define ANSI_CURSOR_VISIBLE     "\x1b[?25h" // set cursor visible
#define ANSI_CURSOR_BAR_BLINK   "\x1b[5 q"  // Narrow vertical bar (blinking)
#define ANSI_CURSOR_BAR_SOLID   "\x1b[6 q"  // Narrow vertical bar (steady)
#define ANSI_CLEAR_SCREEN       "\x1b[2J\x1b[H" // Clears terminal & moves cursor to top-left

#define SHELL_BUFFER_SIZE       64

void uart_putc(char c)
{
    *UART0_DR = (uint32_t)c;
}

void uart_puts(const char* str)
{
    while (*str)
    {
        uart_putc(*str++);
    }
}

char uart_getc(void)
{
    while (*UART0_FR & UART_FR_RXFE)
    {
        // wait for incoming character byte in hardware RX FIFO
    }

    return (char)(*UART0_DR);
}

void init_cursor(void) 
{
    uart_puts(ANSI_CURSOR_BAR_BLINK);
    uart_puts(ANSI_CURSOR_VISIBLE);
}

void process_command(const char* command)
{
    if (strcmp(command, "clear") == 0)
    {
        uart_puts(ANSI_CLEAR_SCREEN);
    }
    else if (strcmp(command, "help") == 0) 
    {
        uart_puts("Available commands:\r\n");
        uart_puts("  clear - Wipes the terminal screen\r\n");
        uart_puts("  help  - Displays this menu\r\n");
    }
    else if (command[0] != '\0') 
    {
        uart_puts("Unknown command: ");
        uart_puts(command);
        uart_puts("\r\nType 'help' for available commands.\r\n");
    }
}

// main terminal shell
void terminal_shell()
{
    init_cursor();

    uart_puts("\n=============================================\n");
    uart_puts("     Bare-Metal AArch64 Interactive Shell     \n");
    uart_puts("==============================================\n");

    // create the buffer
    char buffer[SHELL_BUFFER_SIZE];
    uint32_t buf_idx = 0;
    memset(buffer, 0x0, SHELL_BUFFER_SIZE);

    uart_puts("> ");
    
    while (1)
    {
        char c = uart_getc();

        if (c == '\r' || c == '\n')
        {
            // enter key pressed
            uart_puts("\r\n");
            buffer[buf_idx] = '\0'; // null terminate the shell_buffer

            process_command(buffer);

            // reset the buffer
            buf_idx = 0;
            memset(buffer, 0x0, SHELL_BUFFER_SIZE);
            uart_puts("> ");
        }
        else if (c == '\b' || c == 0x7F)
        {
            // backspace or delete 
            if (buf_idx > 0)
            {
                buf_idx--;
                buffer[buf_idx] = '\0';
                uart_puts("\b \b"); // erase char on screen (backspace cursor, space char, backspace cursor again)
            }
        }
        else if (buf_idx < SHELL_BUFFER_SIZE - 1)
        {
            buffer[buf_idx++] = c;
            uart_putc(c);
        }
    }
}