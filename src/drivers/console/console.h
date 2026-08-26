#ifndef DRIVERS_CONSOLE_H
#define DRIVERS_CONSOLE_H

#include <stdint.h>
#include <stddef.h>

// device handle passed to driver implementations
typedef struct
{
    const char* name;
    uintptr_t base_addr;
} device_t;

// console driver operations table
typedef struct console_ops
{
    const char* name;
    int priority;
    int (*probe)(device_t* device);
    int (*init)(device_t* device);
    void (*putc)(device_t* device, char c);
    char (*getc)(device_t* device);
    void (*clear_screen)(device_t* device);
} console_ops_t;

/**
 * init and interate through driver candidates,
 * probes and initializes functional drivers, selects primary input handle
 */
void console_init(void);

/**
 * broadcast a single character to all activated console outputs
 */
void console_putc(char c);

/** 
 * helper function to send a null terminated string to all consoles
 */
void console_puts(const char* str);

/**
 * reads a ssingle character from primary input console
 * returns 0 if no character is available
 */
char console_getc(void);

/**
 * clears the console screen
 */
void console_clear_screen(void);

// exported driver ops handles
extern const console_ops_t console_uart0_ops;   // PL011 UART0
extern const console_ops_t console_uart1_ops;   // BCM Auxiliary UART1
extern const console_ops_t console_fb_ops;      // Framebuffer Console

#endif
