#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

enum outcome { GOOD, NOT_A_NUMBER, TOO_LARGE, TOO_SMALL };

static enum outcome read_int(const char *text, int *result)
{
    bool negative = *text == '-';
    bool fits = true;
    int number = 0;                     /* always 0 or negative */

    if (*text == '-' || *text == '+') {
        text++;
    }
    if (*text == '\0') {
        return NOT_A_NUMBER;
    }
    for (; *text != '\0'; text++) {
        if (!isdigit((unsigned char)*text)) {
            return NOT_A_NUMBER;
        }

        int digit = *text - '0';

        if (number < (INT_MIN + digit) / 10) {
            fits = false;               /* go on: there could be a letter */
        } else {
            number = number * 10 - digit;
        }
    }
    if (!fits || (!negative && number == INT_MIN)) {
        return negative ? TOO_SMALL : TOO_LARGE;
    }
    *result = negative ? number : -number;
    return GOOD;
}

int main(void)
{
    char word[31] = "";

    while (scanf("%30s", word) == 1) {
        int number = 0;

        switch (read_int(word, &number)) {
        case GOOD:
            printf("%d\n", number);
            break;
        case NOT_A_NUMBER:
            printf("not a number\n");
            break;
        case TOO_LARGE:
            printf("too large\n");
            break;
        case TOO_SMALL:
            printf("too small\n");
            break;
        }
    }
    return 0;
}
