#include <stdio.h>

struct box {
    int width;
    int height;
};

static int area(const struct box *b)
{
    return b->width * b->height;
}

static int border(const struct box *b)
{
    return 2 * (b->width + b->height);
}

int main(void)
{
    struct box b = {.width = 4, .height = 3};

    printf("area %d, border %d\n", area(&b), border(&b));
    return 0;
}
