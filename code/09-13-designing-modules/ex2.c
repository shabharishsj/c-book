#include <assert.h>
#include <stdio.h>
#include "ex2-stock.h"

int main(void)
{
    struct stock s = {0};

    assert(!stock_reserve(&s, 1));
    stock_deliver(&s, 10);
    stock_deliver(&s, -5);
    assert(stock_free(&s) == 10);
    assert(stock_reserve(&s, 7) && stock_free(&s) == 3);
    assert(!stock_reserve(&s, 4) && !stock_reserve(&s, 0));
    assert(stock_free(&s) == 3);
    assert(stock_ship(&s, 5) == 5);
    assert(stock_ship(&s, 5) == 2);
    assert(stock_ship(&s, -1) == 0);
    assert(s.pieces == 3 && stock_free(&s) == 3);
    printf("All tests passed.\n");
    return 0;
}
