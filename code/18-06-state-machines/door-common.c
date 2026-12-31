#include "door.h"

int door_motor(enum door_state state)
{
    return state == OPENING ? 1 : state == CLOSING ? -1 : 0;
}

const char *door_state_name(enum door_state state)
{
    static const char *const names[DOOR_STATES] = {
        [CLOSED] = "closed", [OPENING] = "opening", [OPEN] = "open",
        [CLOSING] = "closing", [STOPPED] = "stopped"
    };

    return state < DOOR_STATES ? names[state] : "?";
}

const char *door_event_name(enum door_event event)
{
    static const char *const names[DOOR_EVENTS] = {
        [BUTTON] = "button", [TOP] = "top", [BOTTOM] = "bottom", [OBSTACLE] = "obstacle"
    };

    return event < DOOR_EVENTS ? names[event] : "?";
}
