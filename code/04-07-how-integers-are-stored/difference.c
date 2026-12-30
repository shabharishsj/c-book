#include <stdio.h>

int main(void)
{
    unsigned int needed = 10;
    unsigned int in_stock = 7;

    if (in_stock - needed > 0) {
        printf("We have %u too many.\n", in_stock - needed);
    } else {
        printf("Order more!\n");
    }
    return 0;
}
