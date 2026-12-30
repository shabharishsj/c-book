#include <stdio.h>

int main(void)
{
    int temperature = 23;

    if (temperature < 20) {
        printf("Heating on.\n");
    } else {
        printf("Heating off.\n");
    }

    printf("Done.\n");
    return 0;
}
