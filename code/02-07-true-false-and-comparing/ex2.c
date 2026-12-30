#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int age = 12;

    bool is_free = age <= 12;
    bool is_half_price = age >= 65;

    printf("free: %d\n", is_free);
    printf("half price: %d\n", is_half_price);
    return 0;
}
