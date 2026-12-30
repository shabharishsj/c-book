#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct book {
    const char *title;
    double price;
    short year;
    bool lent;
};

_Static_assert(sizeof(struct book) <= 24, "a book has become too large");

static bool same_book(const struct book *a, const struct book *b)
{
    return strcmp(a->title, b->title) == 0 && a->year == b->year
           && a->lent == b->lent && !(a->price < b->price) && !(a->price > b->price);
}

int main(void)
{
    struct book *books = malloc(2 * sizeof *books);

    if (books == NULL) {
        return 1;
    }
    books[0] = (struct book){.title = "Emma", .year = 1815, .price = 9.5};
    books[1] = (struct book){
        .title = "Dracula", .year = 1897, .price = 12.0, .lent = true
    };

    struct book wanted = {.title = "Dracula", .year = 1897, .price = 12.0, .lent = true};

    for (int i = 0; i < 2; i++) {
        if (same_book(&books[i], &wanted)) {
            printf("found at %d\n", i);
        }
    }
    free(books);
    return 0;
}
