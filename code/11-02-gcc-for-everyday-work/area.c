#include <stdio.h>

static int area(int width, int height)
{
    int result = width * height;

    return result;
}

int main(int argc, char *argv[])
{
    (void)argv;

    int size = area(argc + 2, 4);

    printf("%d\n", size);
    return 0;
}
