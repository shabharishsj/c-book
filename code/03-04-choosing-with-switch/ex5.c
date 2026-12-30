#include <stdio.h>

int main(void)
{
    double a = 0.0;
    double b = 0.0;
    char sign = '?';
    double result = 0.0;

    printf("Calculation: ");
    if (scanf("%lf %c %lf", &a, &sign, &b) != 3) {
        printf("I do not understand.\n");
        return 1;
    }

    switch (sign) {
    case '+':
        result = a + b;
        break;
    case '-':
        result = a - b;
        break;
    case '*':
        result = a * b;
        break;
    case '/':
        if (b == 0.0) {
            printf("Division by zero.\n");
            return 1;
        }
        result = a / b;
        break;
    case '%':
        if (a != (int)a || b != (int)b) {
            printf("Whole numbers only.\n");
            return 1;
        }
        if (b == 0.0) {
            printf("Division by zero.\n");
            return 1;
        }
        result = (int)a % (int)b;
        break;
    default:
        printf("I do not understand.\n");
        return 1;
    }

    printf("= %.2f\n", result);
    return 0;
}
