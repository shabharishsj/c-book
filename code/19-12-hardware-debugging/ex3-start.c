#include <stdio.h>

static int longest_high(const char *recording)
{
    int longest = 0;
    int length = 0;

    for (const char *p = recording; *p != '\0'; p++) {
        if (*p == '1') {
            length++;
        } else {
            if (length > longest) {
                longest = length;
            }
        }
    }
    return longest;
}

int main(void)
{
    printf("%d\n", longest_high("0011100"));
    printf("%d\n", longest_high("0110111100"));
    printf("%d\n", longest_high("010111111"));
    return 0;
}
