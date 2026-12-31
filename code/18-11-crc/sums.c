#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint8_t sum_of(const char *text)
{
    uint8_t sum = 0;

    for (; *text != '\0'; text++) {
        sum = (uint8_t)(sum + (unsigned char)*text);
    }
    return sum;
}

static void compare(const char *sent, const char *received)
{
    printf("%s -> %s: %s\n", sent, received,
           strcmp(sent, received) == 0             ? "no mistake"
           : sum_of(sent) == sum_of(received) ? "WRONG, and not noticed"
                                              : "noticed");
}

int main(void)
{
    compare("set 19", "set 18");
    compare("set 19", "set 91");
    compare("set 19", "set 28");
    return 0;
}
