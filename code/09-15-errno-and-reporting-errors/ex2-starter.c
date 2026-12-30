#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

enum price_error {
    PRICE_OK,
    PRICE_EMPTY,        /* no digits at all */
    PRICE_GARBAGE,      /* something else behind the number */
    PRICE_NEGATIVE,
    PRICE_TOO_LARGE     /* also if it does not even fit into a long */
};

/* *price is changed only for PRICE_OK. */
static enum price_error parse_price(const char *text, int *price)
{
    /* your code here */
}

int main(void)
{
    int price = -1;

    assert(parse_price("250", &price) == PRICE_OK && price == 250);
    assert(parse_price("", &price) == PRICE_EMPTY);
    assert(parse_price("abc", &price) == PRICE_EMPTY);
    assert(parse_price("1OO", &price) == PRICE_GARBAGE);
    assert(parse_price("-5", &price) == PRICE_NEGATIVE);
    assert(parse_price("100001", &price) == PRICE_TOO_LARGE);
    assert(parse_price("99999999999999999999", &price) == PRICE_TOO_LARGE);
    assert(parse_price("-99999999999999999999", &price) == PRICE_NEGATIVE);
    assert(price == 250);
    assert(parse_price("0", &price) == PRICE_OK && price == 0);
    printf("All tests passed.\n");
    return 0;
}
