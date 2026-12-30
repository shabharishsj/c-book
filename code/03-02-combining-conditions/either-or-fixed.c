#include <stdio.h>

int main(void)
{
    char answer = 'n';

    if (answer == 'y' || answer == 'Y') {
        printf("You said yes.\n");
    } else {
        printf("You said something else.\n");
    }
    return 0;
}
