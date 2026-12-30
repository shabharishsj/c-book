#include <stdio.h>

int main(void)
{
    int temperature = 17;
    int window_open = 1;

    if (temperature < 20 && window_open == 0) {
        printf("Heating on.\n");
    }
    if (temperature < 20 && window_open == 1) {
        printf("Close the window first!\n");
    }
    if (temperature < 5 || temperature > 40) {
        printf("The sensor may be broken.\n");
    }
    return 0;
}
