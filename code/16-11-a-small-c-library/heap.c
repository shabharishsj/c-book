#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "say.h"

extern char heap_begin[];
void *_sbrk(ptrdiff_t bytes);

/* _sbrk(0) takes nothing, and only says where the end is. */
static uint32_t used(void)
{
    return (uint32_t)((char *)_sbrk(0) - heap_begin);
}

int main(void)
{
    int blocks = 0;

    say_number("heap at the beginning:", used());
    printf("hello\n");
    say_number("after the first printf:", used());
    printf("hello again\n");
    say_number("after the second one:", used());
    while (malloc(1000) != NULL) {
        blocks++;
    }
    say_number("blocks of 1000 bytes:", (uint32_t)blocks);
    return 0;
}
