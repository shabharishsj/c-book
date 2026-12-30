#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum level { LEVEL_ERROR, LEVEL_WARN, LEVEL_INFO, LEVEL_DEBUG, LEVELS };

static const char *const names[] = {"error", "warn", "info", "debug"};

_Static_assert(sizeof names / sizeof names[0] == LEVELS, "a name is missing");

static bool level_from_text(const char *text, enum level *level)
{
    /* your code here */
    return false;
}

int main(void)
{
    const char *texts[] = {"debug", "1", "loud", "", "10", "error"};
    enum level level = LEVEL_INFO;

    for (int i = 0; i < 6; i++) {
        bool ok = level_from_text(texts[i], &level);

        printf("[%s] %s, level %s\n", texts[i], ok ? "ok" : "unknown", names[level]);
    }
    return 0;
}
