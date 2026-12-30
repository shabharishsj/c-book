#include <stdio.h>

struct node {
    int value;
    const struct node *left;
    const struct node *right;
};

static int is_search_tree(const struct node *n)
{
    if (n == NULL) {
        return 1;
    }
    if (n->left != NULL && n->left->value >= n->value) {
        return 0;
    }
    if (n->right != NULL && n->right->value <= n->value) {
        return 0;
    }
    return is_search_tree(n->left) && is_search_tree(n->right);
}

int main(void)
{
    const struct node n40 = {40, NULL, NULL};
    const struct node n60 = {60, NULL, NULL};
    const struct node good30 = {30, NULL, &n40};
    const struct node bad30 = {30, NULL, &n60};
    const struct node good = {50, &good30, &n60};
    const struct node bad = {50, &bad30, NULL};

    printf("%d %d\n", is_search_tree(&good), is_search_tree(&bad));
    return 0;
}
