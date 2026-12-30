#include <stdio.h>

int main(void)
{
    int age = 0;

    printf("Your age: ");
    scanf("%d", &age);

    printf("In ten years, you will be %d.\n", age + 10);
    return 0;
}
