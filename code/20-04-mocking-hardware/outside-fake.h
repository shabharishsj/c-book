#ifndef OUTSIDE_FAKE_H
#define OUTSIDE_FAKE_H

#include "outside.h"

struct outside {
    /* The test decides: */
    int tenths;
    uint32_t now_s;
    bool is_sensor_broken;
    bool is_network_down;
    /* The test looks at: */
    int reads;
    bool siren;
    int messages;                   /* really sent */
    int tries;                      /* also those that failed */
    char last_message[40];
};

extern struct outside outside;

void outside_reset(void);           /* call this before each test */

#endif
