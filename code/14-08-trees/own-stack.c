#include <stdio.h>
#include "tree.h"

enum { DEPTH = 64 };

static bool print_sorted(const struct node *n)
{
    const struct node *stack[DEPTH];
    int count = 0;

    while (n != NULL || count > 0) {
        if (n != NULL) {
            if (count == DEPTH) {
                return false;           /* the tree is too high */
            }
            stack[count++] = n;
            n = n->left;
        } else {
            n = stack[--count];
            printf("%d ", n->value);
            n = n->right;
        }
    }
    return true;
}

int main(void)
{
    const int values[] = {5, 2, 8, 1, 3, 9};
    struct node *root = NULL;

    for (int i = 0; i < 6; i++) {
        if (!tree_insert(&root, values[i])) {
            break;
        }
    }
    print_sorted(root);
    printf("\n");
    tree_free(root);
    return 0;
}
