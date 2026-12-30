#include <stdio.h>

static void locate(int count, int size, int index)
{
    int region = count * size;
    int offset = index * size;

    if (offset >= region) {
        printf("%d bytes after %d-byte region\n", offset - region, region);
    } else if (offset < 0) {
        printf("%d bytes before %d-byte region\n", -offset, region);
    } else {
        printf("%d bytes inside of %d-byte region\n", offset, region);
    }
}

int main(void)
{
    locate(10, 4, 10);
    locate(10, 4, 12);
    locate(5, 8, -1);
    locate(16, 1, 3);
    return 0;
}
