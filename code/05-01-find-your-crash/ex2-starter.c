#include <assert.h>
#include <stdio.h>

int average(int total, int count)
{
    return total / count;
}

int main(void)
{
    int total = 90;

    for (int count = 3; count >= 0; count--) {
        printf("%d\n", average(total, count));
    }
    return 0;
}
