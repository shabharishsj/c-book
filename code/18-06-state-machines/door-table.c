#include "door.h"

/* One row for each state, one column for each event. Every place is filled in. */
static const unsigned char next[DOOR_STATES][DOOR_EVENTS] = {
    /*             BUTTON               TOP               BOTTOM              OBSTACLE */
    [CLOSED]  = {[BUTTON] = OPENING, [TOP] = CLOSED,  [BOTTOM] = CLOSED,  [OBSTACLE] = CLOSED},
    [OPENING] = {[BUTTON] = STOPPED, [TOP] = OPEN,    [BOTTOM] = OPENING, [OBSTACLE] = OPENING},
    [OPEN]    = {[BUTTON] = CLOSING, [TOP] = OPEN,    [BOTTOM] = OPEN,    [OBSTACLE] = OPEN},
    [CLOSING] = {[BUTTON] = STOPPED, [TOP] = CLOSING, [BOTTOM] = CLOSED,  [OBSTACLE] = OPENING},
    [STOPPED] = {[BUTTON] = CLOSING, [TOP] = STOPPED, [BOTTOM] = STOPPED, [OBSTACLE] = STOPPED}
};

enum door_state door_next(enum door_state state, enum door_event event)
{
    if (state >= DOOR_STATES || event >= DOOR_EVENTS) {
        return STOPPED;                         /* a broken value: the safe side */
    }
    return (enum door_state)next[state][event];
}
