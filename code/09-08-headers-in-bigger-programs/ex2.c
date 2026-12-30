#include <stdio.h>
#include "ex2-order.h"
#include "ex2-customer.h"
#include "ex2-product.h"

int main(void)
{
    struct customer ada = {"Ada", 10};
    struct product lamp = {"lamp", 2500};
    struct order o = {.customer = &ada, .product = &lamp, .count = 5};

    printf("%s: %d x %s, %ld cents, %s\n", o.customer->name, o.count, o.product->name,
           order_price(&o), order_is_large(&o) ? "large" : "small");
    return 0;
}
