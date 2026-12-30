#include <stdio.h>

int main(void)
{
    int squares[5];

    for (int i = 1; i <= 5; i++) {
        squares[i] = i * i;
    }
    printf("Five squares are stored.\n");
    return squares[1] - 1;     /* only so that squares is used */
}
