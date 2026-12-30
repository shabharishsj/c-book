#include <stdlib.h>
#include "tree.h"

static void free_wrong(struct node *n)
{
    if (n != NULL) {
        free(n);                        /* BROKEN - do not copy */
        free_wrong(n->left);
        free_wrong(n->right);
    }
}

int main(void)
{
    struct node *root = NULL;

    if (!tree_insert(&root, 2) || !tree_insert(&root, 1)) {
        return 1;
    }
    free_wrong(root);
    return 0;
}
