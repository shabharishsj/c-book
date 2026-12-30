#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *texts[] = {"42", "  -7", "42 years", "4o", "forty", ""};

    for (size_t i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        char *end = NULL;
        long n = strtol(texts[i], &end, 10);

        printf("%-9s value %3ld, read %td, rest [%s]\n", texts[i], n, end - texts[i], end);
    }
    return 0;
}
