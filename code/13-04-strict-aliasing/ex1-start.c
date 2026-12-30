#include <stdio.h>

int main(void)
{
    int number = -1;
    unsigned int *u = (unsigned int *)&number;
    unsigned char *bytes = (unsigned char *)&number;

    *u = 5;
    printf("%d\n", number);
    for (size_t i = 0; i < sizeof number; i++) {
        bytes[i] = 0;
    }
    printf("%d\n", number);
    printf("%u\n", *u);
    return 0;
}
