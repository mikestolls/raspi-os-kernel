#include "memory.h"

void memset(void* dest, int val, unsigned int len)
{
    unsigned char* ptr = (unsigned char*)dest;
    while (len--)
    {
        *ptr++ = (unsigned char)val;
    }
}