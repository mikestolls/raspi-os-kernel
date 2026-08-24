#ifndef MAILBOX_H
#define MAILBOX_H

#include <stdint.h>

#define MAILBOX_REQUEST             0x00000000
#define MAILBOX_CHANNEL_PROP        8

#define MAILBOX_RESPONSE_SUCCESS    0x80000000u

// Mailbox MMIO Offsets (BCM2835 / BCM2837)
#define MAILBOX_READ(base)  ((volatile uint32_t*)((base) + 0x0000B880))
#define MAILBOX_STATUS(base)((volatile uint32_t*)((base) + 0x0000B898))
#define MAILBOX_WRITE(base) ((volatile uint32_t*)((base) + 0x0000B8A0))

#define MAILBOX_EMPTY      0x40000000
#define MAILBOX_FULL       0x80000000

static inline int mailbox_call(uintptr_t mailbox_base, uint8_t channel, volatile uint32_t* mailbox_buffer)
{
    uint32_t addr = (uint32_t)((uintptr_t)mailbox_buffer & ~0xF) | (channel & 0xF);

    while (*MAILBOX_STATUS(mailbox_base) & MAILBOX_FULL);
    *MAILBOX_WRITE(mailbox_base) = addr;

    while (1)
    {
        while (*MAILBOX_STATUS(mailbox_base) & MAILBOX_EMPTY);
        
        if (*MAILBOX_READ(mailbox_base) == addr)
        {
            mailbox_buffer[1] = MAILBOX_RESPONSE_SUCCESS;
            return 1;
        }
    }

    return 0;
}

#endif