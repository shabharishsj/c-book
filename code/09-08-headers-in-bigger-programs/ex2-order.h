#ifndef ORDER_H
#define ORDER_H

#include <stdbool.h>
#include <stdint.h>

struct customer;
struct product;

struct order {
    const struct customer *customer;
    const struct product *product;
    uint16_t count;
};

long order_price(const struct order *o);        /* in cents */
bool order_is_large(const struct order *o);

#endif
