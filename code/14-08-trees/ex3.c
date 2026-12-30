#include <limits.h>
#include <stdio.h>

struct node {
    int value;
    const struct node *left;
    const struct node *right;
};

/* All values must be larger than low and smaller than high. */
static int is_search_tree(const struct node *n, long long low, long long high)
{
    if (n == NULL) {
        return 1;
    }
    if (n->value <= low || n->value >= high) {
        return 0;
    }
    return is_search_tree(n->left, low, n->value)
           && is_search_tree(n->right, n->value, high);
}

int main(void)
{
    const struct node n40 = {40, NULL, NULL};
    const struct node n60 = {60, NULL, NULL};
    const struct node good30 = {30, NULL, &n40};
    const struct node bad30 = {30, NULL, &n60};
    const struct node good = {50, &good30, &n60};
    const struct node bad = {50, &bad30, NULL};

    printf("%d %d\n", is_search_tree(&good, LLONG_MIN, LLONG_MAX),
           is_search_tree(&bad, LLONG_MIN, LLONG_MAX));
    return 0;
}
