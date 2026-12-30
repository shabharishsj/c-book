#include <stdio.h>

int count_door(int door)
{
    static int count = 0;

    count++;
    printf("door %d: %d\n", door, count);
    return count;
}

int main(void)
{
    count_door(1);
    count_door(1);
    count_door(2);
    return 0;
}
