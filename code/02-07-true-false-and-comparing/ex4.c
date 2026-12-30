#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int number = 45;

    bool is_even = number % 2 == 0;
    bool is_divisible_by_5 = number % 5 == 0;
    bool is_short = number <= 99;

    printf("even: %d\n", is_even);
    printf("divisible by 5: %d\n", is_divisible_by_5);
    printf("two digits or fewer: %d\n", is_short);
    return 0;
}
