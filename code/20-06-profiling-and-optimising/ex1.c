#include <stdio.h>
#include <string.h>

static long steps;

static size_t length_of(const char *text)       /* like strlen, but it counts */
{
    size_t length = 0;

    while (text[length] != '\0') {
        steps++;
        length++;
    }
    return length;
}

int main(void)
{
    char text[1001];
    int count = 0;

    memset(text, 'a', 1000);
    text[1000] = '\0';

    size_t length = length_of(text);

    for (size_t i = 0; i < length; i++) {
        if (text[i] == 'a') {
            count++;
        }
    }
    printf("%d letters, %ld steps\n", count, steps);
    return 0;
}
