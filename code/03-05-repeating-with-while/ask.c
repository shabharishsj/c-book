#include <stdio.h>

int main(void)
{
    int age = 0;

    printf("Your age: ");
    while (scanf("%d", &age) != 1) {
        int c = getchar();
        while (c != '\n' && c != EOF) {
            c = getchar();
        }
        if (c == EOF) {
            return 1;
        }
        printf("Please type a number: ");
    }

    printf("Next year: %d\n", age + 1);
    return 0;
}
