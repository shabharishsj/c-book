#ifndef DOOR_H
#define DOOR_H

enum door_state { CLOSED, OPENING, OPEN, CLOSING, STOPPED, DOOR_STATES };
enum door_event { BUTTON, TOP, BOTTOM, OBSTACLE, DOOR_EVENTS };

/* The next state. The same one if the event has no meaning here. */
enum door_state door_next(enum door_state state, enum door_event event);

/* 1 up, -1 down, 0 off. */
int door_motor(enum door_state state);

const char *door_state_name(enum door_state state);
const char *door_event_name(enum door_event event);

#endif
