#include <stdio.h>

static unsigned long check_number(const char *text)
{
    unsigned long hash = 2166136261;

    while (*text != '\0') {
        hash ^= (unsigned long)*text;
        hash *= 16777619;
        text++;
    }
    return hash;
}

int main(void)
{
    printf("check: %lu\n", check_number("hello"));
    return 0;
}
