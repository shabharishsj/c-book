#include <stdio.h>
#include <string.h>

void reset(int *list, size_t count)
{
    (void)count;    /* not used. This line only stops a warning */
    memset(list, 0, sizeof list);
}

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};

    reset(a, 5);
    printf("%d %d %d %d %d\n", a[0], a[1], a[2], a[3], a[4]);
    return 0;
}
