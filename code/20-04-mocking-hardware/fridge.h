#ifndef FRIDGE_H
#define FRIDGE_H

#include <stdbool.h>
#include <stdint.h>

#define TOO_WARM_TENTHS   80        /* 8.0 degrees */
#define ALARM_AFTER_S    600        /* too warm for so long */
#define SENSOR_FAILURES    3        /* in a row, then also an alarm */
#define MESSAGE_AGAIN_S   60        /* no network: try again after this */

/* Begin with {0}. */
struct fridge {
    uint32_t warm_since_s;
    uint32_t message_at_s;          /* the next try */
    int failures;                   /* of the sensor, in a row */
    bool is_warm;
    bool is_alarm;
    bool is_message_waiting;
};

/* Call this once a minute. */
void fridge_tick(struct fridge *f);

#endif
