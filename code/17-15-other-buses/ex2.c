#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static const uint8_t *find(const uint8_t *message, size_t size, uint8_t kind, size_t *length)
{
    size_t i = 0;

    while (i < size && message[i] > 0) {
        size_t piece = message[i];

        if (piece > size - i - 1) {
            return NULL;                                /* reaches beyond the end */
        }
        if (message[i + 1] == kind) {
            *length = piece - 1;
            return message + i + 2;
        }
        i += 1 + piece;
    }
    return NULL;
}

int main(void)
{
    const uint8_t message[] = {2, 0x01, 0x06, 5, 0x09, 'L', 'a', 'm', 'p', 1, 0x0A, 9, 0xFF, 1};
    const uint8_t kinds[] = {0x01, 0x09, 0x0A, 0xFF, 0x33};

    for (int i = 0; i < 5; i++) {
        size_t length = 0;
        const uint8_t *content = find(message, sizeof message, kinds[i], &length);

        if (content == NULL) {
            printf("%02X: not there\n", (unsigned)kinds[i]);
        } else {
            printf("%02X: %zu bytes\n", (unsigned)kinds[i], length);
        }
    }
    return 0;
}
