#ifndef TREE_H
#define TREE_H

#include <stdbool.h>

/* A binary search tree. An empty one is a null pointer. */
struct node {
    int value;
    struct node *left;
    struct node *right;
};

/* false if there is no memory. A value that is already there is not inserted again. */
bool tree_insert(struct node **root, int value);
bool tree_contains(const struct node *root, int value);
/* false if the value was not there */
bool tree_remove(struct node **root, int value);
int tree_height(const struct node *root);
void tree_free(struct node *root);

#endif
