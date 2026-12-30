#include <stdio.h>

enum level { ERROR, WARN, INFO, DEBUG, LEVELS };

static enum level current = WARN;
static int hidden = 0;

static void message(enum level level, const char *text)
{
    static const char *const names[] = {"ERROR", "WARN", "INFO", "DEBUG"};
    _Static_assert(sizeof names / sizeof names[0] == LEVELS,
                   "each level needs a name");

    if (level <= current) {
        printf("%s %s\n", names[level], text);
    } else {
        hidden++;
    }
}

int main(void)
{
    message(INFO, "started");
    message(WARN, "disk is nearly full");
    current = INFO;
    message(DEBUG, "17 files left");
    message(INFO, "cleaning up");
    message(ERROR, "cannot delete old.log");
    printf("%d messages not shown\n", hidden);
    return 0;
}
