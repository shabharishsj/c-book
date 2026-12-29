#include <stdio.h>

int main(void)
{
    int floor = 0;

    floor = floor + 5;
    printf("Floor %d\n", floor);

    floor = floor - 2;
    printf("Floor %d\n", floor);

    floor = floor + floor;
    printf("Floor %d\n", floor);
    return 0;
}
