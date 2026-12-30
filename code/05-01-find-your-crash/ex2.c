#include <assert.h>
#include <stdio.h>

int average(int total, int count)
{
    assert(count > 0);
    return total / count;
}

int main(void)
{
    int total = 90;

    for (int count = 3; count >= 0; count--) {
        if (count > 0) {
            printf("%d\n", average(total, count));
        } else {
            printf("no values\n");
        }
    }
    return 0;
}
