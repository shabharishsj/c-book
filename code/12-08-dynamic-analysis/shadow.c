#include <stdio.h>

static void show(int size)
{
    printf("%2d bytes: fa", size);
    for (int rest = size; rest > 0; rest -= 8) {
        printf(" %02x", rest >= 8 ? 0U : (unsigned)rest);
    }
    printf(" fa\n");
}

int main(void)
{
    show(8);
    show(13);
    show(24);
    return 0;
}
