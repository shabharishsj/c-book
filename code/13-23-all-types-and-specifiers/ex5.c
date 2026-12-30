#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { TYPES = 5, SYSTEMS = 3 };

static const char *const signed_names[TYPES] = {
    "signed char", "short", "int", "long", "long long",
};
static const char *const unsigned_names[TYPES] = {
    "unsigned char", "unsigned short", "unsigned int", "unsigned long", "unsigned long long",
};

/* The number of bits of each type. Only long is different. */
static const int bits[SYSTEMS][TYPES] = {
    {8, 16, 32, 64, 64},        /* LP64, Linux */
    {8, 16, 32, 32, 64},        /* LLP64, Windows */
    {8, 16, 32, 32, 64},        /* ILP32, Cortex-M */
};

static const char *smallest_type(int64_t low, uint64_t high, const int *sizes)
{
    for (int i = 0; i < TYPES; i++) {
        uint64_t all = UINT64_MAX >> (64 - sizes[i]);
        int64_t top = (int64_t)(all >> 1);

        if (low >= -top - 1 && high <= (uint64_t)top) {
            return signed_names[i];
        }
        if (low >= 0 && high <= all) {
            return unsigned_names[i];
        }
    }
    return "none";
}

int main(void)
{
    int64_t low = 0;
    uint64_t high = 0;

    while (scanf("%" SCNd64 " %" SCNu64, &low, &high) == 2) {
        for (int i = 0; i < SYSTEMS; i++) {
            printf("%s%s", i > 0 ? ", " : "", smallest_type(low, high, bits[i]));
        }
        printf("\n");
    }
    return 0;
}
