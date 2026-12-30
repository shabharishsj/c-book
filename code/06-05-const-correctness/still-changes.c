#include <stdio.h>

int main(void)
{
    int level = 20;
    const int *view = &level;
    int before = *view;

    level = 90;
    printf("before %d, now %d\n", before, *view);
    return 0;
}
