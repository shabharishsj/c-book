#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t message[] = {9, 'H', 'i', '!'};
    const size_t arrived = sizeof message;

    if (arrived < 1 || message[0] != arrived - 1) {
        printf("refused: the length is wrong\n");
        return 0;
    }
    for (int i = 1; i <= message[0]; i++) {
        printf("%c", message[i]);
    }
    printf("\n");
    return 0;
}
