#include <stdio.h>

void print_box(int width, int height)
{
    for (int row = 0; row < height; row++) {
        for (int column = 0; column < width; column++) {
            printf("#");
        }
        printf("\n");
    }
}

int main(void)
{
    print_box(6, 2);
    return 0;
}
