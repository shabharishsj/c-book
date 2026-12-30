#include <stdio.h>

int main(void)
{
    int temperature = -5;
    unsigned int limit = 10;

    if (temperature < 0 || (unsigned int)temperature < limit) {
        printf("Below the limit.\n");
    }
    return 0;
}
