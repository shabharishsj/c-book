#include "ex4-text.h"

#include <string.h>

size_t count_words(const char *line)
{
    static const char separators[] = " \t\n";
    size_t count = 0;

    line += strspn(line, separators);
    while (*line != '\0') {
        count++;
        line += strcspn(line, separators);
        line += strspn(line, separators);
    }
    return count;
}
