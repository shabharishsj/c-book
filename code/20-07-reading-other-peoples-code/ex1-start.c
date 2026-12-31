#include <stdio.h>

static int fn(const char *p)
{
    int a = 0, b = 0;
    while (*p) {
        if (*p == ' ')
            b = 0;
        else if (!b) {
            b = 1;
            a++;
        }
        p++;
    }
    return a;
}

int main(void)
{
    printf("%d %d %d\n", fn("to be or not"), fn("  hello  "), fn(""));
    return 0;
}
