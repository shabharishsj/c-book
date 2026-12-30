#include <stdio.h>

int main(void)
{
    int days = 7;
    int stars = 0;

    for (int i = 0; i <= days; i++) {
        printf("*");
        stars++;
    }
    printf(" %d\n", stars);
    return 0;
}
