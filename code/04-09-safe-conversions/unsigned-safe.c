#include <assert.h>
#include <stdio.h>

/* How far are two unsigned numbers apart? */
unsigned int distance(unsigned int a, unsigned int b)
{
    return a > b ? a - b : b - a;
}

int main(void)
{
    assert(distance(7, 10) == 3);
    assert(distance(10, 7) == 3);
    assert(distance(5, 5) == 0);

    for (unsigned int i = 3; i-- > 0; ) {
        printf("%u ", i);
    }
    printf("\n");
    return 0;
}
