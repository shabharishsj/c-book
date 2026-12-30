#include <stdio.h>

int main(void)
{
    int floor = 1;

    switch (floor) {
        printf("You are on this floor:\n");
    case 1:
        printf("Shoes\n");
        break;
    default:
        printf("Unknown\n");
        break;
    }
    return 0;
}
