#include <stdio.h>

enum event_kind { EVENT_KEY, EVENT_MOUSE, EVENT_QUIT };

struct event {
    enum event_kind kind;
    /* your code here: an anonymous union with
       key: one character
       mouse: a structure with x and y
       (EVENT_QUIT needs no data) */
};

static void event_print(const struct event *e)
{
    /* your code here */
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
