#ifndef COMMAND_H
#define COMMAND_H

#include <stdbool.h>

enum { LINE_LENGTH = 30 };

/** Collects characters until a line is complete. Begin with {0}. */
struct line {
    char text[LINE_LENGTH + 1];
    int length;
    bool too_long;
};

/**
 * @brief Adds a character. Knows backspace, and both kinds of Enter.
 * @return true if a line is complete. Then its text is in l->text, until the
 *         next call. If it was too long, the text is "?".
 */
bool line_add(struct line *l, char c);

enum command_kind {
    COMMAND_NONE,               /**< an empty line */
    COMMAND_STATUS,
    COMMAND_LOG,
    COMMAND_ACK,
    COMMAND_MAX,                /**< value: tenths of a degree, 0 to 999 */
    COMMAND_HANG,               /**< only for tests of the watchdog */
    COMMAND_UNKNOWN
};

struct command {
    enum command_kind kind;
    int value;
};

/** Understands a line such as "max 8.5". Whether 8.5 is sensible, the
    program must decide. */
struct command command_parse(const char *text);

#endif
