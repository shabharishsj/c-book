#include <stdio.h>

int main(void)
{
    int days = 30;
    int seconds = days * 24 * 60 * 60;
    int milliseconds = seconds * 1000;

    printf("%d\n", milliseconds);
    return 0;
}
