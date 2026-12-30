#include <stdio.h>

int square(int x)
{
    return x * x / 4;
}

int falling(int x)
{
    return 16 - 2 * x;
}

int steps(int x)
{
    return x / 3 * 5;
}

void plot(const char *title, int (*curve)(int))
{
    printf("%s\n", title);
    for (int x = 0; x <= 8; x += 2) {
        for (int i = 0; i < curve(x); i++) {
            printf(" ");
        }
        printf("*\n");
    }
}

int main(void)
{
    plot("square", square);
    plot("falling", falling);
    plot("steps", steps);
    return 0;
}
