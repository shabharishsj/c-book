#include <stdio.h>

int calls = 0;    /* counts the calls of trace */

int trace(int id, int value)
{
    (void)id;     /* only needed for printing */
    calls++;
    return value;
}

int main(void)
{
    /* order: not guaranteed; result: guaranteed */
    int difference = trace(1, 5) - trace(2, 3);
    printf("%d\n", difference);

    /* order: guaranteed, and trace(2, 1) is never called */
    int both = trace(1, 0) && trace(2, 1);
    printf("%d\n", both);

    /* order: not guaranteed; result: guaranteed */
    int sum = trace(1, 2) + trace(2, 3) * trace(3, 4);
    printf("%d\n", sum);

    printf("%d calls\n", calls);
    return 0;
}
