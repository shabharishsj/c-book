#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct booking {
    char row;
    int number;
    double price;
};

/* Fills a booking in memory that was not empty before. */
static void book(struct booking *b, int rubbish, char row, int number, double price)
{
    memset(b, rubbish, sizeof *b);
    b->row = row;
    b->number = number;
    b->price = price;
}

static bool equal(const struct booking *a, const struct booking *b)
{
    return a->row == b->row && a->number == b->number && a->price == b->price;
}

int main(void)
{
    struct booking list[6];
    int different = 0;

    book(&list[0], 0x11, 'C', 5, 12.50);
    book(&list[1], 0x22, 'C', 6, 0.0);
    book(&list[2], 0x33, 'C', 5, 12.50);
    book(&list[3], 0x44, 'C', 5, 0.0);
    book(&list[4], 0x55, 'C', 6, -0.0);
    book(&list[5], 0x66, 'C', 5, 12.50);
    for (int i = 0; i < 6; i++) {
        bool seen = false;

        for (int k = 0; k < i; k++) {
            seen = seen || equal(&list[i], &list[k]);
        }
        if (!seen) {
            different++;
        }
    }
    printf("%d different bookings\n", different);
    return 0;
}
