#include <stdio.h>

int main(void)
{
    for (int i = 3; i >= 0; i--) {
        printf("%d ", i);
    }
    printf("\n");

    unsigned int have = 7;
    unsigned int need = 10;
    if (have < need) {
        printf("missing: %u\n", need - have);
    }
    return 0;
}
