#include <stdio.h>

int count_up(int door, int count)
{
    count++;
    printf("door %d: %d\n", door, count);
    return count;
}

int main(void)
{
    int door1 = 0;
    int door2 = 0;

    door1 = count_up(1, door1);
    door1 = count_up(1, door1);
    door2 = count_up(2, door2);
    printf("together: %d\n", door1 + door2);
    return 0;
}
