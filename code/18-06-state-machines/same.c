#include <stdio.h>
#include "door.h"

enum door_state switch_next(enum door_state state, enum door_event event);

int main(void)
{
    int different = 0;

    for (enum door_state s = CLOSED; s < DOOR_STATES; s++) {
        for (enum door_event e = BUTTON; e < DOOR_EVENTS; e++) {
            if (door_next(s, e) != switch_next(s, e)) {
                printf("%s + %s differs\n", door_state_name(s), door_event_name(e));
                different++;
            }
        }
    }
    printf("%d of %d are different\n", different, DOOR_STATES * DOOR_EVENTS);
    return 0;
}
