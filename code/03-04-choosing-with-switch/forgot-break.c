#include <stdio.h>

int main(void)
{
    int floor = 1;

    switch (floor) {
    case 1:
        printf("Shoes\n");
    case 2:
        printf("Toys\n");
        break;
    case 3:
        printf("Books\n");
        break;
    default:
        printf("No such floor\n");
        break;
    }
    return 0;
}
