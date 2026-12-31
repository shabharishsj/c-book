#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 8 };

static bool same_hash(const unsigned char a[SIZE], const unsigned char b[SIZE])
{
    unsigned char different = 0;

    for (int i = 0; i < SIZE; i++) {
        different |= a[i] ^ b[i];
    }
    return different == 0;
}

int main(void)
{
    const unsigned char right[SIZE] = {0x3a, 0x00, 0x91, 0x44, 0xc2, 0x18, 0x77, 0x05};
    const unsigned char forged[SIZE] = {0x3a, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    const unsigned char other[SIZE] = {0x3b, 0x00, 0x91, 0x44, 0xc2, 0x18, 0x77, 0x05};

    printf("right: %s\n", same_hash(right, right) ? "same" : "different");
    printf("forged: %s\n", same_hash(right, forged) ? "same" : "different");
    printf("other: %s\n", same_hash(right, other) ? "same" : "different");
    return 0;
}
