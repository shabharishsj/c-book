#include <stdio.h>

int read_number(int position)
{
    int number = 0;

    printf("Number %d: ", position);
    if (scanf("%d", &number) != 1) {
        return 0;
    }
    return number;
}

int main(void)
{
    int first = read_number(1);
    int second = read_number(2);
    int third = read_number(3);

    printf("Result: %d\n", first - second * third);
    return 0;
}
