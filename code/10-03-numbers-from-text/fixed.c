#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    uint8_t channel = 0;
    uint16_t address = 0;
    int64_t total = INT64_C(-5000000000);

    if (sscanf("7 1f40", "%" SCNu8 " %" SCNx16, &channel, &address) != 2) {
        return 1;
    }
    printf("channel %" PRIu8 ", address 0x%04" PRIX16 "\n", channel, address);
    printf("total %" PRId64 "\n", total);

    intmax_t largest = INTMAX_MAX;

    printf("largest %jd\n", largest);
    return 0;
}
