#include <stdio.h>

int main(void)
{
    int *p = NULL;

    {
        int inside = 42;
        p = &inside;
    }
    printf("%d\n", *p);
    return 0;
}
