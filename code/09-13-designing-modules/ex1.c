#include <stdio.h>

/* --- the module --- */
struct sequence {
    int current;                /* begin with 1 */
};

static int sequence_next(struct sequence *s)
{
    int result = s->current;

    s->current *= 2;
    return result;
}

/* --- the user --- */
int main(void)
{
    struct sequence first = {1};
    struct sequence second = {1};
    int a = sequence_next(&first);
    int b = sequence_next(&first);

    printf("%d %d\n", a, b);

    int c = sequence_next(&second);

    printf("%d\n", c);
    return 0;
}
