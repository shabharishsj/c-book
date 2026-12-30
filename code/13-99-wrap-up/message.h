#ifndef MESSAGE_H
#define MESSAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    TEXT_MAX = 31,
    PAYLOAD_MAX = 32,
    FRAME_MAX = PAYLOAD_MAX + 3
};

enum message_kind { MESSAGE_TEMPERATURE = 1, MESSAGE_DOOR = 2, MESSAGE_TEXT = 3 };

struct message {
    enum message_kind kind;
    int sensor;                         /* 0 to 63 */
    int number;                         /* 0 to 63 */
    union {
        struct {
            int tenths;                 /* -2048 to 2047 */
            int battery;                /* 0 to 15 */
        } temperature;
        struct {
            bool open;
            int count;                  /* 0 to 1023 */
        } door;
        char text[TEXT_MAX + 1];        /* 1 to 31 printable characters */
    } as;
};

enum decode_result {
    DECODE_OK,
    DECODE_SHORT,
    DECODE_START,
    DECODE_LENGTH,
    DECODE_DAMAGED,
    DECODE_CONTENT
};

/* The number of bytes, or 0 if the message is not possible or does not fit. */
size_t message_encode(const struct message *m, uint8_t *frame, size_t size);

/* Writes to *m only if the result is DECODE_OK. */
enum decode_result message_decode(struct message *m, const uint8_t *frame, size_t size);

#endif
