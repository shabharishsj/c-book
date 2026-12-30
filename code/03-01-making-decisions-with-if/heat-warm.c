#include <stdio.h>

int main(void)
{
    int temperature = 23;

    if (temperature < 20) {
        printf("It is cold.\n");
        printf("Heating on.\n");
    }

    printf("Room: %d degrees\n", temperature);
    return 0;
}
