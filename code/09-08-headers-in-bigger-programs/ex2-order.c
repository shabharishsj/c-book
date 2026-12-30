#include "ex2-order.h"

#include "ex2-customer.h"
#include "ex2-product.h"

long order_price(const struct order *o)
{
    return (long)o->product->cents * o->count * (100 - o->customer->discount) / 100;
}

bool order_is_large(const struct order *o)
{
    return order_price(o) > 10000;
}
