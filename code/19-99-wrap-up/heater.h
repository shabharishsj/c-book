#ifndef HEATER_H
#define HEATER_H

#include <stdbool.h>
#include <stdint.h>

/* A gas burner as a state machine. It knows no pins and no clock. */

enum heater_state {
    HEATER_OFF,
    HEATER_PURGE,               /* the fan blows old gas out */
    HEATER_IGNITION,            /* gas and spark, waiting for the flame */
    HEATER_BURNING,
    HEATER_COOLDOWN,            /* the fan runs on */
    HEATER_LOCKED,              /* something is wrong: a person has to look */
    HEATER_STATES
};

enum { HEATER_ATTEMPTS = 3 };

struct heater_input {
    bool wanted;                /* it should be warm */
    bool flame;                 /* the sensor sees a flame */
    bool time_over;             /* the state has lasted as long as it may */
    bool last_attempt;          /* no further ignition is allowed */
};

struct heater_output {
    bool fan;
    bool valve;                 /* gas flows */
    bool spark;
};

/* Begin with {0} and the limits. */
struct heater {
    enum heater_state state;
    uint32_t since;
    int attempts;               /* ignitions since the heating was switched on */
    uint32_t limits[HEATER_STATES];     /* in ms. 0: for ever */
};

/* The next state. Has no memory, so it can be tested completely. */
enum heater_state heater_next(enum heater_state state, struct heater_input in);

struct heater_output heater_output(enum heater_state state);
const char *heater_name(enum heater_state state);

/* Call it in each round. true: the state has changed. */
bool heater_update(struct heater *h, uint32_t now, bool wanted, bool flame);

/* Somebody has looked at it. Only does something if it is locked. */
void heater_unlock(struct heater *h, uint32_t now);

#endif
