#ifndef ALARM_H
#define ALARM_H

#include <stdbool.h>
#include <stdint.h>

/* When does the siren howl, and when is the lamp on? Knows no pins and no clock. */

enum alarm_state {
    ALARM_OK,                   /**< everything is all right */
    ALARM_WAITING,              /**< something is wrong, but not for long yet */
    ALARM_LOUD,                 /**< too long: siren and lamp */
    ALARM_QUIET,                /**< still wrong, but somebody knows: only the lamp */
    ALARM_PAST,                 /**< all right again, but nobody has noticed it: lamp */
    ALARM_STATES
};

struct alarm_input {
    bool bad;                   /**< the temperature is wrong right now */
    bool time_over;             /**< the state has lasted as long as it may */
    bool acknowledged;          /**< somebody has typed "ack" */
};

struct alarm {
    enum alarm_state state;
    uint32_t since_ms;
    uint32_t delay_ms;          /**< so long may it be wrong without an alarm */
};

/** The next state. Has no memory, so it can be tested completely. */
enum alarm_state alarm_next(enum alarm_state state, struct alarm_input in);

/** Call it in each round. @return true if the state has changed. */
bool alarm_update(struct alarm *a, uint32_t now_ms, bool bad, bool acknowledged);

bool alarm_siren(enum alarm_state state);
bool alarm_lamp(enum alarm_state state);

/** A word for people, for example "ALARM". */
const char *alarm_name(enum alarm_state state);

#endif
