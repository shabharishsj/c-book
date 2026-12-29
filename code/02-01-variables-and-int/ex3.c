#include <stdio.h>

int main(void)
{
    int battery = 80;
    printf("Battery: %d\n", battery);

    battery = battery - 5;
    printf("Battery: %d\n", battery);
    return 0;
}
