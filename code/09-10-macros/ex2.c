#include <stdio.h>

static int passed;
static int failed;

#define CHECK(condition)   \
    do {                   \
        if (condition) {   \
            passed++;      \
        } else {           \
            failed++;      \
        }                  \
    } while (0)

static int next(void)
{
    static int n = 0;

    n++;
    return n;
}

int main(void)
{
    CHECK(1 + 1 == 2);
    CHECK(next() == 1);
    CHECK(next() == 2);
    if (passed == 3)
        CHECK(5 > 7);
    else
        printf("unexpected\n");
    printf("%d passed, %d failed\n", passed, failed);
    return 0;
}
