#include "duration.h"

#include <ctype.h>

enum { LONGEST = 24 * 60 };

/* Reads digits, and moves *text behind them. -1 if there are none,
   or if the number is larger than LONGEST. */
static int read_number(const char **text)
{
    int number = -1;

    while (isdigit((unsigned char)**text)) {
        number = (number < 0 ? 0 : number) * 10 + (**text - '0');
        if (number > LONGEST) {
            return -1;
        }
        (*text)++;
    }
    return number;
}

bool duration_parse(const char *text, int *minutes)
{
    int total = read_number(&text);

    if (total < 0) {
        return false;
    }
    if (*text == ':') {
        text++;

        const char *start = text;
        int rest = read_number(&text);

        if (rest < 0 || rest > 59 || text - start != 2) {
            return false;
        }
        total = total * 60 + rest;
    }
    if (*text != '\0' || total > LONGEST) {
        return false;
    }
    *minutes = total;
    return true;
}
