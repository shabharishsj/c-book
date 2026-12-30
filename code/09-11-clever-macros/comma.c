#include <stdio.h>

#define PRINT_TWICE(statement) statement; statement

struct pair {
    int a;
    int b;
};

int main(void)
{
    PRINT_TWICE(printf("%d\n", 5));
    PRINT_TWICE(struct pair p = {1, 2});
    return 0;
}
