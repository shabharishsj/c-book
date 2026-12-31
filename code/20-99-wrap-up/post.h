#ifndef POST_H
#define POST_H

#include <stdbool.h>
#include <stdint.h>
#include "device.h"
#include "heater.h"

/* The only connection between the parts of the program. Each part has a box
   for its messages. post-pc.c uses rings, post-rtos.c queues of FreeRTOS. */

enum box { BOX_CONTROL, BOX_TALK, BOX_SAVER, BOXES };

enum kind {
    /* to the control */
    ASK_STATUS, ASK_RECENT, ASK_UNLOCK, ASK_RESTART,
    SET_TARGET,                         /* value: tenths of a degree */
    SET_MODE,                           /* value: enum mode */
    /* to the saver */
    SAVE, SAVE_AND_RESTART,             /* settings */
    /* to the command line */
    CHARACTER,                          /* value: from the serial port */
    OK, NOT_POSSIBLE, NOT_LOCKED, SAVED, NOT_SAVED,
    NEWS_STATUS,                        /* status */
    NEWS_RECENT,                        /* recent */
    NEWS_HEATING,                       /* event */
    NEWS_HEATER,                        /* value: enum heater_state */
    NEWS_THERMOMETER,                   /* value: 1 found, 0 lost */
    NEWS_TARGET,                        /* value: changed with a button */
    NEWS_NO_EFFECT                      /* the guard has switched the heating off */
};

enum { RECENT = 5 };

struct message {
    enum kind kind;
    union {
        int value;
        struct settings settings;
        struct event event;
        struct {
            struct settings settings;
            int room;
            bool room_known;
            enum heater_state heater;
            uint32_t late;              /* the control, at most, in ms */
            bool no_effect;             /* the guard has tripped */
        } status;
        struct {
            int count;                  /* of all readings that are kept */
            int average;
            int last[RECENT];           /* the oldest first */
        } recent;
    } as;
};

/* Never waits. false: the box is full, and the message is lost. Whoever cannot
   do anything about it may ignore the result, because it is counted here. */
bool post_send(enum box box, const struct message *m);

/* So many messages were lost since the start, in all boxes together. */
unsigned int post_lost(void);

/* Waits at most so long. On the PC, never. false: nothing has come. */
bool post_receive(enum box box, struct message *m, uint32_t wait_ms);

#endif
