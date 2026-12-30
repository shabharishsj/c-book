#include <stdio.h>

int main(void)
{
    int points = 95;

    if (points >= 50) {
        printf("passed\n");
    } else if (points >= 90) {
        printf("excellent\n");
    } else {
        printf("failed\n");
    }
    return 0;
}
