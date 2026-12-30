#include <stdio.h>

void print_line(int length)
{
    for (int i = 0; i < length; i++) {
        printf("-");
    }
    printf("\n");
}

int smallest(int a, int b, int c)
{
    int result = a;

    if (b < result) {
        result = b;
    }
    if (c < result) {
        result = c;
    }
    return result;
}

int main(void)
{
    print_line(10);
    printf("smallest: %d\n", smallest(7, 3, 5));
    print_line(10);
    return 0;
}
