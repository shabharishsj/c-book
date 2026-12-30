#include "ex4-bill.h"

#include <stdio.h>
#include "ex4-article.h"

static void print_money(long cents)
{
    printf(" %8ld.%02ld\n", cents / 100, cents % 100);
}

void bill_print(const struct article *articles, size_t count)
{
    long total = 0;

    for (size_t i = 0; i < count; i++) {
        long price = article_price(&articles[i]);

        printf("%-10s %3d", articles[i].name, articles[i].pieces);
        print_money(price);
        total += price;
    }
    printf("%-14s", "total");
    print_money(total);
}
