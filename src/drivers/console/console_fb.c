#include "console.h"
#include "drivers/mailbox/mailbox.h"
#include "drivers/console/font8x16.h"

// Screen dimensions
#define FB_DEFAULT_WIDTH    1024
#define FB_DEFAULT_HEIGHT   768
#define FB_DEFAULT_DEPTH    32

// Basic Colors (32-bit ARGB)
#define COLOR_BLACK         0xFF000000
#define COLOR_WHITE         0xFFFFFFFF
#define COLOR_RED           0xFFFF0000
#define COLOR_GREEN         0xFF00FF00
#define COLOR_BLUE          0xFF0000FF

#define COLOR_BACKGROUND    COLOR_RED
#define COLOR_FOREGROUND    COLOR_WHITE

// Mailbox Constants
#define MAILBOX_CHANNEL_PROP        8
#define MAILBOX_REQUEST             0x00000000
#define MAILBOX_TAG_GET_PHY_WH      0x00040003
#define MAILBOX_TAG_SET_PHY_WH      0x00048003
#define MAILBOX_TAG_SET_VIR_WH      0x00048004
#define MAILBOX_TAG_SET_DEPTH       0x00048005
#define MAILBOX_TAG_SET_PIX_ORD     0x00048006
#define MAILBOX_TAG_ALLOC_FB        0x00040001
#define MAILBOX_TAG_GET_PITCH       0x00040008
#define MAILBOX_TAG_LAST            0x00000000

#define CURSOR_CHAR_WIDTH           8
#define CURSOR_CHAR_HEIGHT          16
#define CURSOR_CHAR_X_GAP           4
#define CURSOR_CHAR_Y_GAP           4

static volatile uint32_t __attribute__((aligned(16))) mailbox_buffer[36];

static void fb_clear_screen(device_t* device);

static struct 
{
    uint32_t* fb_ptr;
    uint32_t width;
    uint32_t height;
    uint32_t depth;
    uint32_t pitch;
    uint32_t cursor_x;
    uint16_t cursor_y;
} fb_device = {0};

static int fb_probe(device_t* device)
{
    mailbox_buffer[0] = 8 * sizeof(uint32_t);
    mailbox_buffer[1] = MAILBOX_REQUEST;

    // get the physicak width and height
    mailbox_buffer[2] = MAILBOX_TAG_GET_PHY_WH;
    mailbox_buffer[3] = 8; // buffer size
    mailbox_buffer[4] = 0; // request length
    mailbox_buffer[5] = 0; // val placeholder width
    mailbox_buffer[6] = 0; // val placeholder height

    mailbox_buffer[7] = MAILBOX_TAG_LAST;

    // send via mailbox channel 8 (prop tags)
    if (!mailbox_call(device->base_addr, MAILBOX_CHANNEL_PROP, mailbox_buffer))
    {
        return -1;
    }

    // save hadware info
    fb_device.fb_ptr = NULL;
    fb_device.width = mailbox_buffer[5];
    fb_device.height = mailbox_buffer[6];
    fb_device.depth = FB_DEFAULT_DEPTH;

    return 0;
}

static int fb_init(device_t* device)
{
    // build a request to allocate the framebuffer
    mailbox_buffer[0] = 30 * sizeof(uint32_t);
    mailbox_buffer[1] = MAILBOX_REQUEST;

    // set the physical width and height
    mailbox_buffer[2] = MAILBOX_TAG_SET_PHY_WH;
    mailbox_buffer[3] = 8;
    mailbox_buffer[4] = 8;
    mailbox_buffer[5] = fb_device.width;
    mailbox_buffer[6] = fb_device.height;

    // set the virtual width and height
    mailbox_buffer[7] = MAILBOX_TAG_SET_VIR_WH;
    mailbox_buffer[8] = 8;
    mailbox_buffer[9] = 8;
    mailbox_buffer[10] = fb_device.width;
    mailbox_buffer[11] = fb_device.height;

    // set the depth 
    mailbox_buffer[12] = MAILBOX_TAG_SET_DEPTH;
    mailbox_buffer[13] = 4;
    mailbox_buffer[14] = 4;
    mailbox_buffer[15] = fb_device.depth;

    // set the pixel order: 0 - BGR. 1 = RGB
    mailbox_buffer[16] = MAILBOX_TAG_SET_PIX_ORD;
    mailbox_buffer[17] = 4;
    mailbox_buffer[18] = 4;
    mailbox_buffer[19] = 0;

    // allocate the framebuffer, align to 16 bytes
    mailbox_buffer[20] = MAILBOX_TAG_ALLOC_FB;
    mailbox_buffer[21] = 8;
    mailbox_buffer[22] = 0;
    mailbox_buffer[23] = 16;
    mailbox_buffer[24] = 0;

    // get pitch
    mailbox_buffer[25] = MAILBOX_TAG_GET_PITCH;
    mailbox_buffer[26] = 4;
    mailbox_buffer[27] = 0;
    mailbox_buffer[28] = 0;

    // end tags
    mailbox_buffer[29] = MAILBOX_TAG_LAST;

    // send via mailbox channel 8 (prop tags)
    if (!mailbox_call(device->base_addr, MAILBOX_CHANNEL_PROP, mailbox_buffer))
    {
        return -1;
    }

    // check if framebuffer was created
    if (mailbox_buffer[23] == 0)
    {
        return -1;
    }

    fb_device.fb_ptr = (uint32_t*)(uintptr_t)(mailbox_buffer[23] & 0x3FFFFFFFu); // masking th ebus addr away for raspberry pi 2/3
    fb_device.pitch = mailbox_buffer[28];
  
    fb_clear_screen(device);

    return 0;
}

static void fb_putc(device_t* device, char c)
{
    if (fb_device.fb_ptr == NULL)
    {
        return;
    }

    // handle return
    if (c == '\r')
    {
        fb_device.cursor_x = 0;
        return;
    }

    // handle newline
    if (c == '\n')
    {
        fb_device.cursor_x = 0;
        fb_device.cursor_y++;
        return;
    }

    // handle clear

    // handle backspace
    if (c == '\b')
    {
        if (fb_device.cursor_x > 0)
        {
            fb_device.cursor_x--;
        }

        return;
    }

    uint8_t* pixel = (uint8_t*)fb_device.fb_ptr + 
        (fb_device.cursor_y * (CURSOR_CHAR_HEIGHT + CURSOR_CHAR_Y_GAP) * fb_device.pitch) +
        (fb_device.cursor_x * (CURSOR_CHAR_WIDTH + CURSOR_CHAR_X_GAP) * sizeof(uint32_t));

    uint8_t glyph = (uint8_t)c;

    if (glyph >= 128)
    {
        glyph = '?';
    }

    for (uint32_t row = 0; row < CURSOR_CHAR_HEIGHT; row++)
    {
        uint32_t* ptr = (uint32_t*)(pixel + row * fb_device.pitch);

        for (uint32_t col = 0; col < CURSOR_CHAR_WIDTH; col++)
        {  
            if ((font8x16_basic[glyph][row] >> (8 - col)) & 0x1)
            {
                ptr[col] = COLOR_FOREGROUND;
            }
            else
            {
                ptr[col] = COLOR_BACKGROUND;
            }
        }
    }

    // move cursor to the right
    fb_device.cursor_x++;
}

static void fb_clear_screen(device_t* device)
{
    if (fb_device.fb_ptr == NULL)
    {
        return;
    }

    // clear the framebuffer
    for (uint32_t y = 0; y < fb_device.height; y++) 
    {
        uint32_t* row = (uint32_t*)((uintptr_t)fb_device.fb_ptr + y * fb_device.pitch);

        for (uint32_t x = 0; x < fb_device.width; x++) 
        {
            row[x] = COLOR_BACKGROUND;
        }
    }
}

const console_ops_t console_fb_ops = {
    .name = "Framebuffer Console",
    .priority = 0,
    .probe = fb_probe,
    .init = fb_init,
    .putc = fb_putc,
    .getc = NULL,
    .clear_screen = fb_clear_screen
};