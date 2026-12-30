#include <stdio.h>

int main(void)
{
    for (int i = 0; i < 4; i++) {
        printf("%d ", i);
    }
    printf("\n");

    for (int i = 10; i >= 4; i -= 3) {
        printf("%d ", i);
    }
    printf("\n");

    int count = 0;
    for (int i = 15; i <= 25; i++) {
        count++;
    }
    printf("%d\n", count);
    return 0;
}
