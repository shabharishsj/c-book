#include <stdio.h>

int main(void)
{
    char name[8] = "";

    printf("Name: ");
    if (scanf("%7s", name) != 1) {
        return 1;
    }
    printf("Hello, %s!\n", name);

    int c = getchar();
    if (c != '\n' && c != EOF) {
        printf("(There was more, starting with '%c'.)\n", c);
    }
    return 0;
}
