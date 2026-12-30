#include <stdio.h>

static int passed;
static int failed;

#define EXPECT_EQ(actual, expected)                          \
    do {                                                     \
        int expect_a = (actual);                             \
        int expect_e = (expected);                           \
                                                             \
        if (expect_a == expect_e) {                          \
            passed++;                                        \
        } else {                                             \
            failed++;                                        \
            printf("line %d: %s is %d, expected %d\n",       \
                   __LINE__, #actual, expect_a, expect_e);   \
        }                                                    \
    } while (0)

static int add(int a, int b)
{
    return a + b;
}

static int calls;

static int count(void)
{
    calls++;
    return calls;
}

int main(void)
{
    EXPECT_EQ(add(2, 3), 5);
    EXPECT_EQ(count(), 1);
    EXPECT_EQ(add(2, 2), 5);
    EXPECT_EQ(calls, 1);
    printf("%d passed, %d failed\n", passed, failed);
    return 0;
}
