#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int in_data = 5;
int in_bss;
const int in_read_only = 7;

int main(void)
{
    int on_stack = 1;
    int *on_heap = malloc(sizeof *on_heap);

    if (on_heap == NULL) {
        return 1;
    }
    printf("code           %p\n", (void *)(uintptr_t)main);
    printf("read-only data %p\n", (const void *)&in_read_only);
    printf("data           %p\n", (void *)&in_data);
    printf("BSS            %p\n", (void *)&in_bss);
    printf("heap           %p\n", (void *)on_heap);
    printf("stack          %p\n", (void *)&on_stack);
    free(on_heap);
    return 0;
}
