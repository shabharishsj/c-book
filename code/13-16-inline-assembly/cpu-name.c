#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    uint32_t a = 0;             /* question number 0: "who made you?" */
    uint32_t b = 0;
    uint32_t c = 0;
    uint32_t d = 0;
    char name[13] = "";

    __asm__ ("cpuid" : "+a" (a), "=b" (b), "+c" (c), "=d" (d));

    memcpy(name, &b, 4);
    memcpy(name + 4, &d, 4);
    memcpy(name + 8, &c, 4);
    printf("%s\n", name);
    return 0;
}
