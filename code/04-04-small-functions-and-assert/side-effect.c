#include <assert.h>
#include <stdio.h>

int main(void)
{
    int number = 0;

    assert(++number == 1);
    printf("%d\n", number);
    return 0;
}
