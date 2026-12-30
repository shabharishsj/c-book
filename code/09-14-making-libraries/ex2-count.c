#include "ex2-texts.h"

size_t texts_count(const char *text, char c)
{
    size_t count = 0;

    for (; *text != '\0'; text++) {
        if (*text == c) {
            count++;
        }
    }
    return count;
}
