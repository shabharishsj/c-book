#include <stdio.h>

void print_stars(int count)
{
    for (int i = 0; i < count; i++) {
        printf("*");
    }
    printf("\n");
}

int main(void)
{
    print_stars(3);
    print_stars(8);

    int width = 5;
    print_stars(width + 1);
    return 0;
}
