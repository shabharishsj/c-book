#include "tree.h"

#include <stdlib.h>

/* The arrow that leads to the value, or the empty arrow where it would belong. */
static struct node **find(struct node **root, int value)
{
    struct node **arrow = root;

    while (*arrow != NULL && (*arrow)->value != value) {
        arrow = value < (*arrow)->value ? &(*arrow)->left : &(*arrow)->right;
    }
    return arrow;
}

bool tree_insert(struct node **root, int value)
{
    struct node **arrow = find(root, value);

    if (*arrow != NULL) {
        return true;
    }
    *arrow = malloc(sizeof **arrow);
    if (*arrow == NULL) {
        return false;
    }
    (*arrow)->value = value;
    (*arrow)->left = NULL;
    (*arrow)->right = NULL;
    return true;
}

bool tree_contains(const struct node *root, int value)
{
    while (root != NULL && root->value != value) {
        root = value < root->value ? root->left : root->right;
    }
    return root != NULL;
}

bool tree_remove(struct node **root, int value)
{
    struct node **arrow = find(root, value);
    struct node *gone = *arrow;

    if (gone == NULL) {
        return false;
    }
    if (gone->left != NULL && gone->right != NULL) {
        /* two children: the smallest one on the right takes its place */
        struct node **next = &gone->right;

        while ((*next)->left != NULL) {
            next = &(*next)->left;
        }
        gone->value = (*next)->value;
        arrow = next;
        gone = *arrow;
    }
    /* now there is at most one child, which moves up */
    *arrow = gone->left != NULL ? gone->left : gone->right;
    free(gone);
    return true;
}

int tree_height(const struct node *root)
{
    if (root == NULL) {
        return 0;
    }

    int left = tree_height(root->left);
    int right = tree_height(root->right);

    return 1 + (left > right ? left : right);
}

void tree_free(struct node *root)
{
    if (root == NULL) {
        return;
    }
    tree_free(root->left);
    tree_free(root->right);
    free(root);
}
