#include <stdio.h>

struct box {
    int width;
    int height;
    int depth;
};

int main(void)
{
    struct box a = {.width = 2, .height = 3};
    struct box b = a;

    b.width = 10;
    b.depth = a.depth + 5;
    printf("%d %d %d\n", a.width, a.height, a.depth);
    printf("%d %d %d\n", b.width, b.height, b.depth);
    return 0;
}
