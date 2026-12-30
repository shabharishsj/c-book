#include <stdint.h>
#include <stdio.h>

struct before {
    uint8_t station;
    double degrees;
    uint8_t humidity;
};

struct after {
    double degrees;
    uint8_t station;
    uint8_t humidity;
};

int main(void)
{
    printf("before: %zu bytes, a million: %zu MB\n",
           sizeof(struct before), sizeof(struct before) * 1000000 / 1000000);
    printf("after:  %zu bytes, a million: %zu MB\n",
           sizeof(struct after), sizeof(struct after) * 1000000 / 1000000);
    return 0;
}
