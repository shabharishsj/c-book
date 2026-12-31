#ifndef PARKING_H
#define PARKING_H

#include <stdbool.h>

enum weekday { MONDAY = 1, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY, SUNDAY };

/* The price in cents for parking on one day. */
int parking_price_cents(int minutes, enum weekday day, bool is_resident);

#endif
