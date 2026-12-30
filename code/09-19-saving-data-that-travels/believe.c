#include <stdint.h>
#include <stdio.h>

int main(void)
{
    /* the first byte says how many letters follow */
    const uint8_t message[] = {9, 'H', 'i', '!'};

    for (int i = 1; i <= message[0]; i++) {
        printf("%c", message[i]);
    }
    printf("\n");
    return 0;
}
