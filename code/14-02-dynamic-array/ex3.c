#include <stdio.h>

static int remove_negative(int *numbers, int count)
{
    int write = 0;

    for (int read = 0; read < count; read++) {
        if (numbers[read] >= 0) {
            numbers[write] = numbers[read];
            write++;
        }
    }
    return write;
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
