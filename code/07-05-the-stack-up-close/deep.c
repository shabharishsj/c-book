#include <stdio.h>

long count_down(long n)
{
    char room[100];

    room[n % 100] = 1;
    if (n == 0) {
        return room[0];
    }
    return count_down(n - 1) + room[n % 100];
}

int main(void)
{
    printf("start\n");
    printf("%ld\n", count_down(1000000));
    return 0;
}
