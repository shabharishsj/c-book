#include <stdio.h>

int main(void)
{
    int width = 0;
    int height = 0;

    printf("Width and height: ");
    if (scanf("%d %d", &width, &height) != 2) {
        printf("I need two whole numbers.\n");
        return 1;
    }

    printf("Area: %d\n", width * height);
    return 0;
}
