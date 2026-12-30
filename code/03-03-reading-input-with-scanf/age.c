#include <stdio.h>

int main(void)
{
    int age = 0;

    printf("Your age: ");
    if (scanf("%d", &age) != 1) {
        printf("That is not a number.\n");
        return 1;
    }

    printf("In ten years, you will be %d.\n", age + 10);
    return 0;
}
