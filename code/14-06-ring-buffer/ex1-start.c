#include <stdio.h>

int main(void)
{
    int items[4];
    unsigned int in = 0;
    unsigned int out = 0;

    for (int i = 1; i <= 3; i++) {
        items[in++ % 4] = i;
    }
    out += 2;
    for (int i = 4; i <= 6; i++) {
        items[in++ % 4] = i;
    }
    printf("%d %d, count %u\n", items[0], items[out % 4], in - out);
    return 0;
}
