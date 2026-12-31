#include <stdio.h>

int main(void)
{
    int target = 0;

    printf("target? ");
    fflush(stdout);
    if (scanf("%d", &target) == 1) {
        printf("heating to %d degrees\n", target);
    } else {
        printf("this is not a number\n");
    }
    return 0;
}
