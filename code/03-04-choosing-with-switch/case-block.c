#include <stdio.h>

int main(void)
{
    int product = 1;

    switch (product) {
    case 1: {
        int price = 5;
        printf("tea: %d\n", price);
        break;
    }
    default:
        printf("unknown\n");
        break;
    }
    return 0;
}
