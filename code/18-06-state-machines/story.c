#include <stdio.h>
#include "door.h"

int main(void)
{
    static const enum door_event story[] = {
        BUTTON, BUTTON, BUTTON, OBSTACLE, TOP, TOP, BUTTON, BOTTOM
    };
    enum door_state state = CLOSED;

    for (size_t i = 0; i < sizeof story / sizeof story[0]; i++) {
        enum door_state next = door_next(state, story[i]);

        printf("%-8s + %-8s -> %-8s motor %d\n", door_state_name(state),
               door_event_name(story[i]), door_state_name(next), door_motor(next));
        state = next;
    }
    return 0;
}
