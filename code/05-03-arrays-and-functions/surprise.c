#include <stdio.h>

void clear_number(int n)
{
    n = 0;
    printf("in clear_number: %d\n", n);
}

void clear_list(int list[], int count)
{
    for (int i = 0; i < count; i++) {
        list[i] = 0;
    }
}

int main(void)
{
    int number = 7;
    int numbers[3] = {7, 7, 7};

    clear_number(number);
    clear_list(numbers, 3);
    printf("%d\n", number);
    printf("%d %d %d\n", numbers[0], numbers[1], numbers[2]);
    return 0;
}
