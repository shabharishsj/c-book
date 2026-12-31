#include <stdio.h>

enum { MOST = 2 };

static int count = MOST;

static int take(void)
{
    if (count == 0) {
        return 0;
    }
    count--;
    return 1;
}

static int give(void)
{
    if (count == MOST) {
        return 0;
    }
    count++;
    return 1;
}

int main(void)
{
    const char *actions = "ttgtttggg";          /* t: take, g: give */

    for (const char *p = actions; *p != '\0'; p++) {
        int ok = *p == 't' ? take() : give();

        printf("%c %s, count %d\n", *p, ok ? "ok" : "no", count);
    }
    return 0;
}
