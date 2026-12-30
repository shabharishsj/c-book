#include <stdio.h>

int main(void)
{
    char c = 0;
    int count = 0;

    while ((c = getchar()) != EOF) {
        count++;
    }
    printf("%d characters\n", count);
    return 0;
}
