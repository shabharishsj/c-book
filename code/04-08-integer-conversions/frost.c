#include <stdio.h>

int main(void)
{
    int temperature = -5;
    unsigned int limit = 10;

    if (temperature < limit) {
        printf("Below the limit. Heating on.\n");
    } else {
        printf("Warm enough.\n");
    }
    return 0;
}
