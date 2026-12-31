#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t message[] = {
        2, 0x01, 0x06, 7, 0x09, 'R', 'o', 'o', 'm', ' ', '5', 3, 0x03, 0x1A, 0x18
    };
    const int size = sizeof message;

    for (int i = 0; i < size && message[i] > 0; i += 1 + message[i]) {
        int length = message[i];

        if (i + 1 + length > size) {
            printf("cut off\n");                /* never trust a length */
            break;
        }
        printf("kind %02X:", (unsigned)message[i + 1]);
        for (int k = 2; k <= length; k++) {
            if (message[i + 1] == 0x09) {
                putchar(message[i + k]);
            } else {
                printf(" %02X", (unsigned)message[i + k]);
            }
        }
        printf("\n");
    }
    return 0;
}
