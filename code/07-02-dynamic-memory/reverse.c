#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t count = 0;

    printf("How many? ");
    if (scanf("%zu", &count) != 1 || count == 0 || count > 1000000) {
        return 1;
    }

    int *numbers = malloc(count * sizeof *numbers);

    if (numbers == NULL) {
        printf("Not enough memory.\n");
        return 1;
    }
    for (size_t i = 0; i < count; i++) {
        if (scanf("%d", &numbers[i]) != 1) {
            free(numbers);
            return 1;
        }
    }
    for (size_t i = count; i > 0; i--) {
        printf("%d ", numbers[i - 1]);
    }
    printf("\n");

    free(numbers);
    return 0;
}
