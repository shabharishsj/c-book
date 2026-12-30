#include <stdio.h>

int main(void)
{
    for (int i = 5; i > 0; i--) {
        printf("%d ", i);
    }
    printf("\n");

    for (int i = 0; i <= 20; i += 5) {
        printf("%d ", i);
    }
    printf("\n");

    for (int i = 1; i < 1000; i *= 2) {
        printf("%d ", i);
    }
    printf("\n");

    for (char c = 'a'; c <= 'z'; c++) {
        printf("%c", c);
    }
    printf("\n");
    return 0;
}
