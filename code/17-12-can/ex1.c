#include <stdio.h>

int main(void)
{
    const unsigned int ids[] = {0x4A0, 0x49F, 0x4B0};
    unsigned int smallest = 0x7FF;

    for (int i = 0; i < 3; i++) {
        if (ids[i] < smallest) {
            smallest = ids[i];
        }
    }
    for (int i = 0; i < 3; i++) {
        unsigned int different = ids[i] ^ smallest;
        int bit = -1;

        while (different != 0) {
            different >>= 1;
            bit++;
        }
        printf("%03X: %d\n", ids[i], bit);
    }
    return 0;
}
