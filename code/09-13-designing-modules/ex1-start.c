#include <stdio.h>

/* --- the module --- */
static int current = 1;

static int sequence_next(void)
{
    int result = current;

    current *= 2;
    return result;
}

/* --- the user --- */
int main(void)
{
    int a = sequence_next();
    int b = sequence_next();

    printf("%d %d\n", a, b);

    /* a second sequence, please */
    int c = sequence_next();

    printf("%d\n", c);
    return 0;
}
