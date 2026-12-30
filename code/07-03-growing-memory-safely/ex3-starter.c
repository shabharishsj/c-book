#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t count = 0;
    size_t capacity = 2;
    int *numbers = malloc(capacity);
    int *largest = numbers;
    int value = 0;

    if (numbers == NULL) {
        return 1;
    }
    while (scanf("%d", &value) == 1) {
        if (count > capacity) {
            capacity *= 2;
            numbers = realloc(numbers, capacity * sizeof *numbers);
        }
        numbers[count] = value;
        if (value > *largest) {
            largest = &numbers[count];
        }
        count++;
    }
    if (count > 0) {
        printf("%zu numbers, the largest is %d\n", count, *largest);
    }
    free(numbers);
    return 0;
}
