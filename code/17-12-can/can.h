#ifndef CAN_H
#define CAN_H

#include <stdbool.h>
#include <stdint.h>

struct can_frame {
    uint32_t id;                        /* 0 to 0x7FF */
    uint8_t length;                     /* 0 to 8 */
    uint8_t data[8];
};

/* The message 0x0B4. */
struct speed {
    unsigned int centi_kmh;             /* hundredths of a km/h, 0 to 65535 */
    bool brake;
    unsigned int counter;               /* 0 to 15 */
};

struct can_frame speed_pack(const struct speed *s);

/* false if the frame is a different message, or too short. */
bool speed_unpack(const struct can_frame *f, struct speed *s);

#endif
