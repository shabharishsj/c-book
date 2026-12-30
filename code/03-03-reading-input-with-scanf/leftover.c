#include <stdio.h>

int main(void)
{
    int count = 0;
    char answer = '?';

    printf("How many? ");
    if (scanf("%d", &count) != 1) {
        return 1;
    }
    printf("Gift wrapping (y/n)? ");
    if (scanf("%c", &answer) != 1) {
        return 1;
    }
    printf("count %d, answer is character number %d\n", count, answer);
    return 0;
}
