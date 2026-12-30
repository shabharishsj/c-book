#include <stdio.h>

int count_char(const char text[], char wanted)
{
    int count = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] == wanted) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    printf("%d\n", count_char("banana", 'a'));
    printf("%d\n", count_char("banana", 'x'));
    printf("%d\n", count_char("", 'a'));
    return 0;
}
