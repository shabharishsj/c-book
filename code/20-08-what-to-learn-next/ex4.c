#include <stdio.h>

#define MAX_NUMBERS 100
#define HEIGHT        5

int main(void)
{
    int numbers[MAX_NUMBERS];
    int count = 0;
    int largest = 0;

    while (count < MAX_NUMBERS && scanf("%6d", &numbers[count]) == 1) {
        if (numbers[count] > largest) {
            largest = numbers[count];
        }
        count++;
    }
    if (largest == 0) {
        printf("nothing to draw\n");
        return 0;
    }
    for (int line = HEIGHT; line >= 1; line--) {
        int spaces = 0;         /* not printed yet */

        for (int i = 0; i < count; i++) {
            int value = numbers[i] > 0 ? numbers[i] : 0;
            int height = (value * HEIGHT + largest - 1) / largest;      /* rounded up */

            if (height >= line) {
                printf("%*s#", spaces, "");
                spaces = 1;
            } else {
                spaces += 2;
            }
        }
        printf("\n");
    }
    for (int i = 0; i < 2 * count - 1; i++) {
        printf("-");
    }
    printf("\n");
    return 0;
}
