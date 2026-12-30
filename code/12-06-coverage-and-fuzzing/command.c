#include "command.h"

int command_parse(const char *text, size_t length)
{
    char name[8];
    size_t used = 0;
    int number = 0;

    if (length < 4 || text[0] != 's' || text[1] != 'e' || text[2] != 't'
        || text[3] != ' ') {
        return -1;
    }

    size_t i = 4;

    while (i < length && text[i] != '=') {
        name[used] = text[i];
        used++;
        i++;
    }
    if (i == length || used == 0 || name[0] == ' ') {
        return -1;
    }
    for (i++; i < length; i++) {
        if (text[i] < '0' || text[i] > '9' || number > 9999) {
            return -1;
        }
        number = number * 10 + (text[i] - '0');
    }
    return number;
}
