#include <stdio.h>

int main(void)
{
    for (unsigned int i = 3; i >= 0; i--) {
        printf("%u ", i);
    }
    printf("\n");

    unsigned int have = 7;
    unsigned int need = 10;
    if (have - need < 0) {
        printf("missing: %u\n", need - have);
    }
    return 0;
}
