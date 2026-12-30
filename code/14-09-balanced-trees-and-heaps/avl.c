#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    int height;                 /* of the subtree that begins here */
    struct node *left;
    struct node *right;
};

static int height(const struct node *n)
{
    return n != NULL ? n->height : 0;
}

static void update(struct node *n)
{
    int left = height(n->left);
    int right = height(n->right);

    n->height = 1 + (left > right ? left : right);
}

static struct node *rotate_left(struct node *n)
{
    struct node *up = n->right;

    n->right = up->left;
    up->left = n;
    update(n);
    update(up);
    return up;
}

static struct node *rotate_right(struct node *n)
{
    struct node *up = n->left;

    n->left = up->right;
    up->right = n;
    update(n);
    update(up);
    return up;
}

/* Returns the root of the repaired subtree. */
static struct node *balance(struct node *n)
{
    update(n);
    if (height(n->right) > height(n->left) + 1) {
        if (height(n->right->left) > height(n->right->right)) {
            n->right = rotate_right(n->right);      /* first straighten the bend */
        }
        return rotate_left(n);
    }
    if (height(n->left) > height(n->right) + 1) {
        if (height(n->left->right) > height(n->left->left)) {
            n->left = rotate_left(n->left);
        }
        return rotate_right(n);
    }
    return n;
}

/* Returns the new root. If there is no memory, *ok becomes 0. */
static struct node *insert(struct node *n, int value, int *ok)
{
    if (n == NULL) {
        n = calloc(1, sizeof *n);
        if (n == NULL) {
            *ok = 0;
            return NULL;
        }
        n->value = value;
        n->height = 1;
        return n;
    }
    if (value < n->value) {
        n->left = insert(n->left, value, ok);
    } else if (value > n->value) {
        n->right = insert(n->right, value, ok);
    }
    return balance(n);
}

static void free_all(struct node *n)
{
    if (n != NULL) {
        free_all(n->left);
        free_all(n->right);
        free(n);
    }
}

int main(void)
{
    struct node *root = NULL;
    int ok = 1;

    for (int i = 1; i <= 100000 && ok; i++) {
        root = insert(root, i, &ok);
        if (i == 7 || i == 1000 || i == 100000) {
            printf("%6d sorted values: height %d, root %d\n", i, height(root), root->value);
        }
    }
    free_all(root);
    return ok ? 0 : 1;
}
