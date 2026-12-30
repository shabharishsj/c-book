#include "ex2-texts.h"

#include <ctype.h>
#include <string.h>

char *texts_trim(char *text)
{
    const char *begin = text;
    size_t length = 0;

    while (isspace((unsigned char)*begin)) {
        begin++;
    }
    length = strlen(begin);
    while (length > 0 && isspace((unsigned char)begin[length - 1])) {
        length--;
    }
    memmove(text, begin, length);
    text[length] = '\0';
    return text;
}
