#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Is version a newer than version b? */
static bool is_newer(const char *a, const char *b)
{
    return strcmp(a, b) > 0;
}

int main(void)
{
    const char *const versions[] = {"1.2.11", "1.9.3", "1.10.0", "0.99.99", "1.9.12"};
    const char *newest = versions[0];

    for (int i = 1; i < 5; i++) {
        if (is_newer(versions[i], newest)) {
            newest = versions[i];
        }
    }
    printf("newest: %s\n", newest);
    return 0;
}
