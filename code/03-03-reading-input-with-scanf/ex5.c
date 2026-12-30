#include <stdio.h>

int main(void)
{
    int a = 0;
    int b = 0;
    char sign = '?';

    printf("Calculation: ");
    if (scanf("%d %c %d", &a, &sign, &b) != 3) {
        printf("I do not understand.\n");
        return 1;
    }

    int result = 0;
    if (sign == '+') {
        result = a + b;
    } else if (sign == '-') {
        result = a - b;
    } else if (sign == '*') {
        result = a * b;
    } else if (sign == '/' && b == 0) {
        printf("Division by zero.\n");
        return 1;
    } else if (sign == '/') {
        result = a / b;
    } else {
        printf("I do not understand.\n");
        return 1;
    }

    printf("= %d\n", result);
    return 0;
}
