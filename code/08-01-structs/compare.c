#include <stdio.h>

struct point {
    int x;
    int y;
};

int main(void)
{
    struct point a = {1, 2};
    struct point b = {1, 2};

    printf("%d\n", a == b);
    return 0;
}
