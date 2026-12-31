#include <stdio.h>
#include "door.h"

struct rule {
    enum door_state from;
    enum door_event event;
    enum door_state to;
    void (*action)(void);               /* NULL: nothing special */
};

static void lamp_on(void)
{
    printf("  lamp on\n");
}

static void warn(void)
{
    printf("  beep! something is in the way\n");
}

static const struct rule rules[] = {
    {CLOSED,  BUTTON,   OPENING, lamp_on},
    {OPENING, BUTTON,   STOPPED, NULL},
    {OPENING, TOP,      OPEN,    NULL},
    {OPEN,    BUTTON,   CLOSING, NULL},
    {CLOSING, BUTTON,   STOPPED, NULL},
    {CLOSING, BOTTOM,   CLOSED,  NULL},
    {CLOSING, OBSTACLE, OPENING, warn},
    {STOPPED, BUTTON,   CLOSING, NULL}
};

static enum door_state step(enum door_state state, enum door_event event)
{
    for (size_t i = 0; i < sizeof rules / sizeof rules[0]; i++) {
        const struct rule *r = &rules[i];

        if (r->from == state && r->event == event) {
            if (r->action != NULL) {
                r->action();
            }
            return r->to;
        }
    }
    return state;                       /* no rule: ignore it */
}

int main(void)
{
    static const enum door_event story[] = {BUTTON, TOP, BUTTON, OBSTACLE};
    enum door_state state = CLOSED;

    for (size_t i = 0; i < sizeof story / sizeof story[0]; i++) {
        printf("%s\n", door_event_name(story[i]));
        state = step(state, story[i]);
        printf("  now %s\n", door_state_name(state));
    }
    return 0;
}
