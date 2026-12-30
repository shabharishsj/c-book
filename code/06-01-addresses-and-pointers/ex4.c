#include <stdio.h>

int main(void)
{
    int red = 0;
    int blue = 0;
    int *active = &red;
    int c = 0;

    printf("Input: ");
    c = getchar();
    while (c != '\n' && c != EOF) {
        if (c == '+') {
            *active += 1;
        } else if (c == '-') {
            *active -= 1;
        } else if (c == 'x') {
            active = active == &red ? &blue : &red;
        }
        c = getchar();
    }
    printf("red %d, blue %d\n", red, blue);
    return 0;
}
