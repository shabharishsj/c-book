#include <stdio.h>

int sum(const int *list, int count);
int largest(const int *list, int count);

int main(void)
{
    const int list[] = {1, 2, 3, 4};

    printf("sum %d, largest %d\n", sum(list, 4), largest(list, 4));
    return 0;
}
