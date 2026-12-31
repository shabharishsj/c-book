#include "command.h"

#include <string.h>

enum { BACKSPACE = 8, DELETE = 127 };

bool line_add(struct line *l, char c)
{
    if (c == '\r' || c == '\n') {
        if (l->too_long) {
            l->text[0] = '?';
            l->length = 1;
        }
        l->text[l->length] = '\0';
        l->length = 0;
        l->too_long = false;
        return true;
    }
    if (c == BACKSPACE || c == DELETE) {
        l->length -= l->length > 0;
    } else if (l->length == LINE_LENGTH) {
        l->too_long = true;
    } else if (c >= ' ' && c <= '~') {
        l->text[l->length] = c;
        l->length++;
    }
    return false;
}

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

/* "8" or "8.5", at most two digits in front of the point. */
static bool parse_tenths(const char *text, int *tenths)
{
    int value = 0;
    int digits = 0;

    for (; is_digit(*text); text++) {
        digits++;
        if (digits > 2) {
            return false;
        }
        value = value * 10 + (*text - '0');
    }
    if (digits == 0) {
        return false;
    }
    value *= 10;
    if (text[0] == '.' && is_digit(text[1])) {
        value += text[1] - '0';
        text += 2;
    }
    if (*text != '\0') {
        return false;
    }
    *tenths = value;
    return true;
}

struct command command_parse(const char *text)
{
    static const struct {
        const char *name;
        enum command_kind kind;
    } names[] = {
        {"", COMMAND_NONE}, {"status", COMMAND_STATUS}, {"log", COMMAND_LOG},
        {"ack", COMMAND_ACK}, {"hang", COMMAND_HANG},
    };
    struct command c = {.kind = COMMAND_UNKNOWN};

    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        if (strcmp(text, names[i].name) == 0) {
            c.kind = names[i].kind;
            return c;
        }
    }
    if (strncmp(text, "max ", 4) == 0 && parse_tenths(text + 4, &c.value)) {
        c.kind = COMMAND_MAX;
    }
    return c;
}
