#include <stdio.h>

static int remove_negative(int *numbers, int count)
{
    for (int i = 0; i < count; i++) {
        if (numbers[i] < 0) {
            for (int k = i; k < count - 1; k++) {
                numbers[k] = numbers[k + 1];
            }
            count--;
        }
    }
    return count;
}

int main(void)
{
    int numbers[] = {4, -1, -2, 7, -3, 9};
    int count = remove_negative(numbers, 6);

    for (int i = 0; i < count; i++) {
        printf("%d ", numbers[i]);
    }
    printf("\n");
    return 0;
}
