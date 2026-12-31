#include "door.h"

enum door_state door_next(enum door_state state, enum door_event event)
{
    switch (state) {
    case CLOSED:
        return event == BUTTON ? OPENING : CLOSED;
    case OPENING:
        return event == BUTTON ? STOPPED : event == TOP ? OPEN : OPENING;
    case OPEN:
        return event == BUTTON ? CLOSING : OPEN;
    case CLOSING:
        switch (event) {
        case BUTTON:
            return STOPPED;
        case BOTTOM:
            return CLOSED;
        case OBSTACLE:
            return OPENING;                     /* never press on somebody */
        case TOP:
        case DOOR_EVENTS:                       /* only the number of events */
            break;                              /* no meaning here */
        }
        return CLOSING;
    case STOPPED:
        return event == BUTTON ? CLOSING : STOPPED;
    case DOOR_STATES:
        break;
    }
    return STOPPED;                             /* a broken value: the safe side */
}
