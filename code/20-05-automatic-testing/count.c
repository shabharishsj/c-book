#include "count.h"

int count_char(const char *text, char c)
{
    int count = 0;

    for (; *text != '\0'; text++) {
        if (*text == c) {
            count++;
        }
    }
    return count;
}
