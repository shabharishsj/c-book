#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

struct text {
    char data[32];
    size_t used;                        /* letters without the end mark */
    bool full;                          /* something did not fit */
};

__attribute__((format(printf, 2, 3)))
static void append(struct text *t, const char *format, ...)
{
    size_t room = sizeof t->data - t->used;
    va_list args;

    if (t->full) {
        return;
    }
    va_start(args, format);

    int length = vsnprintf(t->data + t->used, room, format, args);

    va_end(args);
    if (length < 0 || (size_t)length >= room) {
        t->data[t->used] = '\0';        /* take the half piece away again */
        t->full = true;
    } else {
        t->used += (size_t)length;
    }
}

int main(void)
{
    struct text t = {.used = 0};

    append(&t, "%d", 1);
    for (int i = 2; i <= 6; i++) {
        append(&t, " + %d", i);
    }
    append(&t, " = %.1f", 21.0);
    printf("[%s] %zu %s\n", t.data, t.used, t.full ? "full" : "ok");
    append(&t, "!");
    append(&t, "?");
    printf("[%s] %zu %s\n", t.data, t.used, t.full ? "full" : "ok");
    append(&t, "%s", "much more text");
    printf("[%s] %zu %s\n", t.data, t.used, t.full ? "full" : "ok");
    return 0;
}
