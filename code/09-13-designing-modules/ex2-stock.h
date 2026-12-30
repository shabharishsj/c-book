#ifndef STOCK_H
#define STOCK_H

#include <stdbool.h>

/* The stock of one article. Create it with {0}. */
struct stock {
    int pieces;
    int reserved;
};

/* Adds pieces. A negative number is ignored. */
void stock_deliver(struct stock *s, int pieces);

/* Reserves pieces for a customer. Returns false, and changes nothing,
   if fewer are free, or if the number is not positive. */
bool stock_reserve(struct stock *s, int pieces);

/* Hands out up to pieces of the reserved ones. They leave the stock.
   Returns how many it was: 0 for a negative number. */
int stock_ship(struct stock *s, int pieces);

/* Pieces that are neither reserved nor shipped. */
int stock_free(const struct stock *s);

#endif
