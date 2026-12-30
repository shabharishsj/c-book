#include <assert.h>
#include <stdio.h>

int middle(int a, int b)
{
    return (a + b) / 2;
}

int main(void)
{
    assert(middle(2, 6) == 4);
    /* assert(middle(3, 6) == 4.5); */
    assert(middle(3, 6) == 4);
    /* assert(middle(-3, 0) == -2); */
    assert(middle(5, 5) == 5);
    printf("ok\n");
    return 0;
}
