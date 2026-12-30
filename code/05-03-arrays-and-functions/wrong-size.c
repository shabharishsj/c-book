#include <stdio.h>

int count_elements(int list[])
{
    return (int)(sizeof list / sizeof list[0]);
}

int main(void)
{
    int numbers[10] = {0};

    printf("in main:         %zu\n", sizeof numbers / sizeof numbers[0]);
    printf("in the function: %d\n", count_elements(numbers));
    return 0;
}
