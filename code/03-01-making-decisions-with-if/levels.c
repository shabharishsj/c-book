#include <stdio.h>

int main(void)
{
    int temperature = 18;

    if (temperature < 5) {
        printf("Frost! Full power.\n");
    } else if (temperature < 20) {
        printf("Cold. Heating on.\n");
    } else if (temperature < 26) {
        printf("Pleasant. Heating off.\n");
    } else {
        printf("Hot. Open a window.\n");
    }
    return 0;
}
