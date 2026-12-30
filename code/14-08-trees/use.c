#include <stdio.h>
#include "tree.h"

/* Left subtree, node, right subtree: this is the sorted order. */
static void print_sorted(const struct node *n)
{
    if (n != NULL) {
        print_sorted(n->left);
        printf("%d ", n->value);
        print_sorted(n->right);
    }
}

int main(void)
{
    const int values[] = {50, 30, 70, 20, 40, 60};
    struct node *root = NULL;

    for (int i = 0; i < 6; i++) {
        if (!tree_insert(&root, values[i])) {
            tree_free(root);
            return 1;
        }
    }
    print_sorted(root);
    printf("(height %d)\n", tree_height(root));
    printf("%d %d\n", tree_contains(root, 40), tree_contains(root, 45));
    tree_remove(&root, 50);
    print_sorted(root);
    printf("(the root is now %d)\n", root->value);
    tree_free(root);
    return 0;
}
