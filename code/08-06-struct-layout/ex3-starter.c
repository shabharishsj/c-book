#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct book {
    bool lent;
    const char *title;
    short year;
    double price;
};

int main(void)
{
    size_t bytes = sizeof(bool) + sizeof(char *) + sizeof(short) + sizeof(double);
    struct book *books = malloc(2 * bytes);

    if (books == NULL) {
        return 1;
    }
    books[0] = (struct book){false, "Emma", 1815, 9.5};
    books[1] = (struct book){true, "Dracula", 1897, 12.0};

    struct book wanted = {true, "Dracula", 1897, 12.0};

    for (int i = 0; i < 2; i++) {
        if (memcmp(&books[i], &wanted, sizeof wanted) == 0) {
            printf("found at %d\n", i);
        }
    }
    free(books);
    return 0;
}
