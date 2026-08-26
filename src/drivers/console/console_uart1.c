#include "console.h"

// ============================================================================
// BCM Aux / Mini UART (UART1) Register Offsets
// Base offset: 0x00215000 relative to MMIO Base
// ============================================================================
#define AUX_ENABLES(base)     ((volatile uint32_t*)((base) + 0x00215004))
#define AUX_MU_IO_REG(base)   ((volatile uint32_t*)((base) + 0x00215040))
#define AUX_MU_IER_REG(base)  ((volatile uint32_t*)((base) + 0x00215044))
#define AUX_MU_IIR_REG(base)  ((volatile uint32_t*)((base) + 0x00215048))
#define AUX_MU_LCR_REG(base)  ((volatile uint32_t*)((base) + 0x0021504C))
#define AUX_MU_MCR_REG(base)  ((volatile uint32_t*)((base) + 0x00215050))
#define AUX_MU_LSR_REG(base)  ((volatile uint32_t*)((base) + 0x00215054))
#define AUX_MU_CNTL_REG(base) ((volatile uint32_t*)((base) + 0x00215060))
#define AUX_MU_BAUD_REG(base) ((volatile uint32_t*)((base) + 0x00215068))

// Line Status Register Flags
#define LSR_DATA_READY (1 << 0) // At least 1 byte available in RX FIFO
#define LSR_TX_EMPTY   (1 << 5) // Transmitter FIFO empty / ready for byte

#define ANSI_CURSOR_VISIBLE     "\x1b[?25h" // set cursor visible
#define ANSI_CURSOR_BAR_BLINK   "\x1b[5 q"  // Narrow vertical bar (blinking)
#define ANSI_CURSOR_BAR_SOLID   "\x1b[6 q"  // Narrow vertical bar (steady)
#define ANSI_CLEAR_SCREEN       "\x1b[2J\x1b[H" // Clears terminal & moves cursor to top-left

static void uart1_puts(device_t* device, const char* str);

static int uart1_probe(device_t* device)
{
    return (device && device->base_addr != 0) ? 0 : -1;
}

static int uart1_init(device_t* device)
{
    uintptr_t base = device->base_addr;

    // Enable Mini UART peripheral block
    *AUX_ENABLES(base) |= 1;

    // Disable TX and RX during setup
    *AUX_MU_CNTL_REG(base) = 0;

    // Disable interrupts
    *AUX_MU_IER_REG(base) = 0;

    // Set data size to 8-bit mode (LCR bit 0 and 1 set)
    *AUX_MU_LCR_REG(base) = 3;

    // Set Modem Control (RTS line high)
    *AUX_MU_MCR_REG(base) = 0;

    // Clear both receive and transmit FIFOs
    *AUX_MU_IIR_REG(base) = 0xC6;

    // Set Baud Rate to 115200 @ 250 MHz Core Clock
    // Baudrate = system_clock / (8 * (baud_reg + 1))
    // 250,000,000 / (8 * 115200) - 1 = 270
    *AUX_MU_BAUD_REG(base) = 270;

    // Re-enable Transmitter and Receiver
    *AUX_MU_CNTL_REG(base) = 3;

    // set up cursor
    uart1_puts(device, ANSI_CURSOR_BAR_BLINK);
    uart1_puts(device, ANSI_CURSOR_VISIBLE);

    return 0;
}

static void uart1_putc(device_t* device, char c)
{
    uintptr_t base = device->base_addr;

    // wait until transmit fifo is not full
    while (!(*AUX_MU_LSR_REG(base) & LSR_TX_EMPTY));

    // write the character to data register
    *AUX_MU_IO_REG(base) = (uint32_t)c;
}

static char uart1_getc(device_t* device)
{
    uintptr_t base = device->base_addr;

    if (!(*AUX_MU_LSR_REG(base) & LSR_DATA_READY)) 
    {
        // return non blocking 0 if receving fifo is empty
        return 0;
    }

    // read and return byte from data register
    return (char)(*AUX_MU_IO_REG(base) & 0xFF);
}

static void uart1_puts(device_t* device, const char* str)
{
    if (str == NULL)
    {
        return;
    }

    while (*str)
    {
        uart1_putc(device, *str++);
    }
}

static void uart1_clear_screen(device_t* device)
{
    uart1_puts(device, ANSI_CLEAR_SCREEN);
}

const console_ops_t console_uart1_ops = {
    .name = "BCM Auxiliary UART1",
    .priority = -1,
    .probe = uart1_probe,
    .init = uart1_init,
    .putc = uart1_putc,
    .getc = uart1_getc,
    .clear_screen = uart1_clear_screen
};