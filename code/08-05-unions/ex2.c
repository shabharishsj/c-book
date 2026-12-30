#include <stdio.h>

enum event_kind { EVENT_KEY, EVENT_MOUSE, EVENT_QUIT };

struct event {
    enum event_kind kind;
    union {
        char key;
        struct { int x; int y; } mouse;
    };
};

static void event_print(const struct event *e)
{
    switch (e->kind) {
    case EVENT_KEY:
        printf("key %c\n", e->key);
        break;
    case EVENT_MOUSE:
        printf("mouse %d,%d\n", e->mouse.x, e->mouse.y);
        break;
    case EVENT_QUIT:
        printf("quit\n");
        break;
    }
}

int main(void)
{
    const struct event events[] = {
        {.kind = EVENT_KEY, .key = 'x'},
        {.kind = EVENT_MOUSE, .mouse = {.x = 40, .y = 7}},
        {.kind = EVENT_QUIT}
    };

    for (size_t i = 0; i < sizeof events / sizeof events[0]; i++) {
        event_print(&events[i]);
    }
    return 0;
}
