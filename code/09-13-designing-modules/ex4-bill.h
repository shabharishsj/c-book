#ifndef BILL_H
#define BILL_H

#include <stddef.h>

struct article;

void bill_print(const struct article *articles, size_t count);

#endif
