#include <stdio.h>

enum level { ERROR, WARN, INFO, DEBUG };

static enum level current = WARN;

static void message(enum level level, const char *text)
{
    if (level <= current) {
        printf("%d %s\n", level, text);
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
    return 0;
}
