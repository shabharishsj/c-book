#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint32_t rounds[] = {0, 40, 55, 100, 170, 175, 200};
    uint32_t last = 0;

    for (size_t i = 0; i < sizeof rounds / sizeof rounds[0]; i++) {
        uint32_t now = rounds[i];

        if (now - last >= 50) {
            last += 50;
            printf("%u ", (unsigned)now);
        }
    }
    printf("\n");
    return 0;
}
