#include <stdio.h>

int main(void)
{
    int temperature = 23;
    int window_open = 0;

    if (temperature < 20)
        if (window_open == 1)
            printf("Close the window!\n");
    else
        printf("Warm enough.\n");

    printf("End.\n");
    return 0;
}
