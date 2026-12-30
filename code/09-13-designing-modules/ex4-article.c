#include "ex4-article.h"

#include <stdio.h>

enum { DISCOUNT_FROM = 10, DISCOUNT_PERCENT = 10 };

bool article_read(struct article *a)
{
    return scanf("%31s %d %d", a->name, &a->cents, &a->pieces) == 3;
}

long article_price(const struct article *a)
{
    long price = (long)a->cents * a->pieces;

    if (a->pieces >= DISCOUNT_FROM) {
        price = price * (100 - DISCOUNT_PERCENT) / 100;
    }
    return price;
}
