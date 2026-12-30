#include <stdio.h>

enum { SIDES = 6 };

int main(void)
{
    int count[SIDES] = {0};
    int number = 0;

    printf("Throws (0 to end): ");
    while (scanf("%d", &number) == 1 && number >= 1 && number <= SIDES) {
        count[number - 1]++;
    }

    for (int i = 0; i < SIDES; i++) {
        printf("%d: ", i + 1);
        for (int k = 0; k < count[i]; k++) {
            printf("*");
        }
        printf("\n");
    }
    return 0;
}
