#include <stdio.h>

enum { COUNT = 5 };

int main(void)
{
    int numbers[COUNT] = {0};

    printf("%d numbers: ", COUNT);
    for (int i = 0; i < COUNT; i++) {
        if (scanf("%d", &numbers[i]) != 1) {
            printf("That was not a number.\n");
            return 1;
        }
    }

    for (int i = COUNT - 1; i >= 0; i--) {
        printf("%d ", numbers[i]);
    }
    printf("\n");
    return 0;
}
