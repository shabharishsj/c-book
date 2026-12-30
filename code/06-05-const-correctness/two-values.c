#include <stdio.h>

int main(void)
{
    const int limit = 5;
    int *p = (int *)&limit;

    *p = 6;
    printf("limit = %d, *p = %d\n", limit, *p);
    printf("same place: %d\n", &limit == p);
    return 0;
}
