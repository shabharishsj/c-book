#include <stdio.h>

int main(void)
{
    printf("Working ");
    for (int i = 0; i < 5; i++) {
        /* ... a long calculation would be here ... */
        printf(".");
        fflush(stdout);
    }
    printf(" done\n");
    return 0;
}
