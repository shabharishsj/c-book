#include <stdio.h>
#include <stdlib.h>

enum light { RED, GREEN };

int main(void)
{
    enum light now = 1;
    int *numbers = malloc(3 * sizeof *numbers);
    int new = 5;

    if (numbers == NULL) {
        return 1;
    }
    numbers[0] = new + (now == GREEN);
    printf("%d\n", numbers[0]);
    free(numbers);
    return 0;
}
