#include <stdio.h>

#define CHECK(condition)                                        \
    do {                                                        \
        if (!(condition)) {                                     \
            printf("%s:%d: %s: not true: %s\n",                 \
                   __FILE__, __LINE__, __func__, #condition);   \
        }                                                       \
    } while (0)

static void test_tank(int level)
{
    CHECK(level >= 0);
    CHECK(level <= 100);
}

int main(void)
{
    test_tank(120);
    return 0;
}
