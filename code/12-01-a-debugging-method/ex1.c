#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int number = 0;
    int largest = 0;
    bool found = false;

    while (scanf("%d", &number) == 1) {
        if (!found || number > largest) {
            largest = number;
            found = true;
        }
    }
    if (found) {
        printf("largest %d\n", largest);
    } else {
        printf("no numbers\n");
    }
    return 0;
}
