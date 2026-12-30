#include <stdio.h>
#include "tree.h"

enum { N = 1023 };

int main(void)
{
    struct node *mixed = NULL;
    struct node *sorted = NULL;

    for (int i = 0; i < N; i++) {
        /* a simple way to mix: this gives each number from 0 to 1022 once */
        if (!tree_insert(&mixed, i * 463 % N) || !tree_insert(&sorted, i)) {
            break;
        }
    }
    printf("mixed:  height %d\n", tree_height(mixed));
    printf("sorted: height %d\n", tree_height(sorted));
    tree_free(mixed);
    tree_free(sorted);
    return 0;
}
