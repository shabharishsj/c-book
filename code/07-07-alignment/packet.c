#include <stdio.h>

int main(void)
{
    unsigned char packet[5] = {7, 0x10, 0x27, 0, 0};
    int *value = (int *)(packet + 1);

    printf("%d\n", *value);
    return 0;
}
