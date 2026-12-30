#include <stdio.h>

struct beep {
    int hertz;
    int milliseconds;
    int repeat;
};

static void beep(const struct beep *b)
{
    printf("%d Hz, %d ms, %d times\n", b->hertz, b->milliseconds, b->repeat);
}

int main(void)
{
    beep(&(struct beep){.hertz = 440, .milliseconds = 200, .repeat = 3});
    return 0;
}
