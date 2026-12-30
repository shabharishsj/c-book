#include <stdio.h>

int main(void)
{
    int count = 300;
    unsigned char packed = (unsigned char)count;

    printf("%d parcels, %d packed\n", count, packed);
    return 0;
}
