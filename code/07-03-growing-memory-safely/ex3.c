#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t count = 0;
    size_t capacity = 2;
    int *numbers = malloc(capacity * sizeof *numbers);
    size_t largest = 0;
    int value = 0;

    if (numbers == NULL) {
        return 1;
    }
    while (scanf("%d", &value) == 1) {
        if (count == capacity) {
            int *larger = realloc(numbers, 2 * capacity * sizeof *larger);

            if (larger == NULL) {
                free(numbers);
                return 1;
            }
            numbers = larger;
            capacity *= 2;
        }
        numbers[count] = value;
        if (value > numbers[largest]) {
            largest = count;
        }
        count++;
    }
    if (count > 0) {
        printf("%zu numbers, the largest is %d\n", count, numbers[largest]);
    }
    free(numbers);
    return 0;
}
