#include <stdio.h>

int main(void)
{
    int age = 0;
    char name[20] = "";

    printf("Age: ");
    if (scanf("%d", &age) != 1) {
        return 1;
    }
    printf("Name: ");
    if (fgets(name, sizeof name, stdin) == NULL) {
        return 1;
    }
    printf("[%s] is %d\n", name, age);
    return 0;
}
