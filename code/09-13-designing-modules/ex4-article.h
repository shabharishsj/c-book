#ifndef ARTICLE_H
#define ARTICLE_H

#include <stdbool.h>

struct article {
    char name[32];
    int cents;                  /* for one piece */
    int pieces;
};

/* Reads "name cents pieces". Returns false at the end of the input. */
bool article_read(struct article *a);

/* In cents, for all pieces, with the discount for large numbers. */
long article_price(const struct article *a);

#endif
