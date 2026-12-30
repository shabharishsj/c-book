#include <stdio.h>

int main(void)
{
    int age = 0;

    printf("Your age: ");
    if (scanf("%d", age) != 1) {
        return 1;
    }
    printf("%d\n", age);
    return 0;
}
