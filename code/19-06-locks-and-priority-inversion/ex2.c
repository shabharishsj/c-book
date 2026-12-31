#include <stdbool.h>
#include <stdio.h>

enum { NOBODY = -1 };

struct mutex {
    int owner;
};

static bool mutex_take(struct mutex *m, int task)
{
    if (m->owner != NOBODY) {
        return false;
    }
    m->owner = task;
    return true;
}

static bool mutex_give(struct mutex *m, int task)
{
    if (m->owner != task) {
        return false;
    }
    m->owner = NOBODY;
    return true;
}

static void show(const char *what, bool ok, const struct mutex *m)
{
    printf("%s: %s, owner %d\n", what, ok ? "ok" : "refused", m->owner);
}

int main(void)
{
    struct mutex m = {.owner = NOBODY};

    show("1 takes", mutex_take(&m, 1), &m);
    show("2 takes", mutex_take(&m, 2), &m);
    show("2 gives", mutex_give(&m, 2), &m);
    show("1 takes again", mutex_take(&m, 1), &m);
    show("1 gives", mutex_give(&m, 1), &m);
    show("1 gives again", mutex_give(&m, 1), &m);
    show("2 takes", mutex_take(&m, 2), &m);
    return 0;
}
