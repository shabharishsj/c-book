#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* X(name, default, smallest, largest) */
#define SETTINGS(X)           \
    X(volume, 5, 0, 10)       \
    X(brightness, 80, 10, 100) \
    X(timeout, 30, 1, 600)

#define AS_MEMBER(member, preset, low, high) int member;
#define AS_DEFAULT(member, preset, low, high) .member = (preset),

struct settings { SETTINGS(AS_MEMBER) };

static const struct settings defaults = { SETTINGS(AS_DEFAULT) };

/* false: unknown name, or outside of the limits */
static bool settings_set(struct settings *s, const char *name, int value)
{
#define AS_SETTER(member, preset, low, high)      \
    if (strcmp(name, #member) == 0) {             \
        if (value < (low) || value > (high)) {    \
            return false;                         \
        }                                         \
        s->member = value;                        \
        return true;                              \
    }

    SETTINGS(AS_SETTER)
    return false;
}

static void settings_print(const struct settings *s)
{
#define AS_PRINT(member, preset, low, high) printf("%s = %d\n", #member, s->member);

    SETTINGS(AS_PRINT)
}

int main(void)
{
    struct settings s = defaults;
    char name[32] = "";
    int value = 0;

    while (scanf("%31s %d", name, &value) == 2) {
        if (!settings_set(&s, name, value)) {
            printf("cannot set %s\n", name);
        }
    }
    settings_print(&s);
    return 0;
}
