#include <stdio.h>

typedef int (*Operation)(int, int);

int add(int a, int b) { return a + b; }
int subtract(int a, int b) { return a - b; }
int multiply(int a, int b) { return a * b; }
int divide(int a, int b) { return b != 0 ? a / b : 0; }
int rest(int a, int b) { return b != 0 ? a % b : 0; }

int main(void)
{
    static const char signs[] = "+-*/%";
    static const Operation operations[] = {add, subtract, multiply, divide, rest};
    int a = 0;
    int b = 0;
    char sign = '?';

    printf("> ");
    if (scanf("%d %c %d", &a, &sign, &b) != 3) {
        return 1;
    }

    for (size_t i = 0; signs[i] != '\0'; i++) {
        if (signs[i] == sign) {
            printf("%d\n", operations[i](a, b));
            return 0;
        }
    }
    printf("Unknown sign.\n");
    return 1;
}
