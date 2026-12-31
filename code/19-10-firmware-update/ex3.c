#include <stdbool.h>
#include <stdio.h>

/* Is version a newer than version b? */
static bool is_newer(const char *a, const char *b)
{
    int x[3] = {0};
    int y[3] = {0};

    if (sscanf(a, "%d.%d.%d", &x[0], &x[1], &x[2]) != 3
        || sscanf(b, "%d.%d.%d", &y[0], &y[1], &y[2]) != 3) {
        return false;                           /* not a version: never install it */
    }
    for (int i = 0; i < 3; i++) {
        if (x[i] != y[i]) {
            return x[i] > y[i];
        }
    }
    return false;                               /* equal */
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
