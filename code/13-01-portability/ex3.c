#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t check_number(const char *text)
{
    uint32_t hash = UINT32_C(2166136261);

    while (*text != '\0') {
        hash ^= (unsigned char)*text;
        hash *= UINT32_C(16777619);
        text++;
    }
    return hash;
}

int main(void)
{
    printf("check: %" PRIu32 "\n", check_number("hello"));
    return 0;
}
