#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    volatile size_t wanted = PTRDIFF_MAX / 2;
    char *volatile all = malloc(wanted);

    printf("%s\n", all == NULL ? "no memory, going on" : "got it");
    free(all);
    return 0;
}
