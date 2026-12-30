#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { VALUES = 256 };

static bool survives(unsigned char x)
{
    unsigned char doubled = (unsigned char)(x * 2);

    return doubled / 2 == x;
}

int main(void)
{
    int failures = 0;
    int smallest = 0;

    srand(1);
    while (survives((unsigned char)(rand() % VALUES))) {
        /* go on until one fails */
    }
    printf("found something\n");

    while (survives((unsigned char)smallest)) {
        smallest++;
    }
    printf("smallest: %d\n", smallest);

    for (int x = 0; x < VALUES; x++) {
        if (!survives((unsigned char)x)) {
            failures++;
        }
    }
    printf("%d of %d fail\n", failures, VALUES);
    return 0;
}
