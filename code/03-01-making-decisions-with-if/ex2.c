#include <stdio.h>

int main(void)
{
    int age = 17;
    int price = 12;

    if (age < 6) {
        price = 0;
    } else if (age < 18) {
        price = 5;
    }

    printf("Price: %d\n", price);
    return 0;
}
