#include <stdio.h>

int main(void)
{
    unsigned _BitInt(256) ways = 1;
    char text[80] = {};
    char *p = &text[79];

    for (unsigned int i = 2; i <= 50; i++) {
        ways *= i;
    }
    while (ways > 0) {
        *--p = (char)('0' + (int)(ways % 10));
        ways /= 10;
    }
    printf("%s\n", p);
    return 0;
}
