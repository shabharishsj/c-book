#include <stdio.h>

int main(void)
{
    int tries = 0;

    if (printf("left\n") > 0 || printf("right\n") > 0) {
        tries++;
    }
    printf("%d\n", tries);
    return 0;
}
