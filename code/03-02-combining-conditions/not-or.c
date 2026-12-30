#include <stdio.h>

int main(void)
{
    char answer = 'y';

    if (answer != 'y' || answer != 'n') {
        printf("Please answer y or n.\n");
    }
    return 0;
}
