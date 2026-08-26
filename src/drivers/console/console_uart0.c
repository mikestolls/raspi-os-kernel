#include "console.h"

// ============================================================================
// PL011 Register Offsets (BCM2835 / BCM2837 Peripheral Manual)
// ============================================================================
#define UART0_DR(base)        ((volatile uint32_t*)((base) + 0x00201000)) // Data Register
#define UART0_RSRECR(base)    ((volatile uint32_t*)((base) + 0x00201004)) // Receive Status / Error Clear
#define UART0_FR(base)        ((volatile uint32_t*)((base) + 0x00201018)) // Flag Register
#define UART0_IBRD(base)      ((volatile uint32_t*)((base) + 0x00201024)) // Integer Baud Rate Divisor
#define UART0_FBRD(base)      ((volatile uint32_t*)((base) + 0x00201028)) // Fractional Baud Rate Divisor
#define UART0_LCRH(base)      ((volatile uint32_t*)((base) + 0x0020102C)) // Line Control Register
#define UART0_CR(base)        ((volatile uint32_t*)((base) + 0x00201030)) // Control Register
#define UART0_IFLS(base)      ((volatile uint32_t*)((base) + 0x00201034)) // Interrupt FIFO Level Select
#define UART0_IMSC(base)      ((volatile uint32_t*)((base) + 0x00201038)) // Interrupt Mask Set/Clear
#define UART0_RIS(base)       ((volatile uint32_t*)((base) + 0x0020103C)) // Raw Interrupt Status
#define UART0_MIS(base)       ((volatile uint32_t*)((base) + 0x00201040)) // Masked Interrupt Status
#define UART0_ICR(base)       ((volatile uint32_t*)((base) + 0x00201044)) // Interrupt Clear Register

// Flag Register Bits
#define FR_TXFF (1 << 5) // Transmit FIFO Full
#define FR_RXFE (1 << 4) // Receive FIFO Empty
#define FR_BUSY (1 << 3) // UART Busy

// Line Control Register Bits
#define LCRH_FEN  (1 << 4) // Enable FIFOs
#define LCRH_WLEN (3 << 5) // 8-bit word length

// Control Register Bits
#define CR_UARTEN (1 << 0) // Enable UART
#define CR_TXE    (1 << 8) // Transmit Enable
#define CR_RXE    (1 << 9) // Receive Enable

#define ANSI_CURSOR_VISIBLE     "\x1b[?25h" // set cursor visible
#define ANSI_CURSOR_BAR_BLINK   "\x1b[5 q"  // Narrow vertical bar (blinking)
#define ANSI_CURSOR_BAR_SOLID   "\x1b[6 q"  // Narrow vertical bar (steady)
#define ANSI_CLEAR_SCREEN       "\x1b[2J\x1b[H" // Clears terminal & moves cursor to top-left

static void uart0_puts(device_t* device, const char* str);

static int uart0_probe(device_t* device)
{
    return (device && device->base_addr != 0) ? 0 : -1;
}

static int uart0_init(device_t* device)
{
    uintptr_t base = device->base_addr;

    *UART0_CR(base) = 0x00000000; // disable uart0 during config
    *UART0_ICR(base) = 0x07FF; // clear pending interupts

    // Set Baud Rate to 115200 (Assuming 48 MHz Reference Clock)
    // Divider = 48,000,000 / (16 * 115200) = 26.041666
    // IBRD = 26
    // FBRD = (0.041666 * 64) + 0.5 = 3
    *UART0_IBRD(base) = 26;
    *UART0_FBRD(base) = 3;

    *UART0_LCRH(base) = LCRH_WLEN | LCRH_FEN; // set line formating - 8 bit and fifo

    *UART0_IMSC(base) = 0x00000000; // disable all interupts

    *UART0_CR(base) = CR_UARTEN | CR_TXE | CR_RXE; // enable UART0 with transmit and receive lines

    // set up cursor
    uart0_puts(device, ANSI_CURSOR_BAR_BLINK);
    uart0_puts(device, ANSI_CURSOR_VISIBLE);

    return 0;
}

static void uart0_putc(device_t* device, char c)
{
    uintptr_t base = device->base_addr;

    // wait until transmit fifo is not full
    while (*UART0_FR(base) & FR_TXFF);

    // write the character to data register
    *UART0_DR(base) = (uint32_t)c;
}

static char uart0_getc(device_t* device)
{
    uintptr_t base = device->base_addr;

    if (*UART0_FR(base) & FR_RXFE)
    {
        // return non blocking 0 if receving fifo is empty
        return 0;
    }

    // read and return byte from data register
    return (char)(*UART0_DR(base) & 0xFF);
}

static void uart0_puts(device_t* device, const char* str)
{
    if (str == NULL)
    {
        return;
    }

    while (*str)
    {
        uart0_putc(device, *str++);
    }
}

static void uart0_clear_screen(device_t* device)
{
    uart0_puts(device, ANSI_CLEAR_SCREEN);
}

const console_ops_t console_uart0_ops = {
    .name = "PL011 Hardware UART0",
    .priority = 0,
    .probe = uart0_probe,
    .init = uart0_init,
    .putc = uart0_putc,
    .getc = uart0_getc,
    .clear_screen = uart0_clear_screen
};