#include <stdio.h>

struct node {
    int value;
    const struct node *left;
    const struct node *right;
};

static int count(const struct node *n)
{
    /* your code here */
    (void)n;
    return 0;
}

static int smallest(const struct node *n)
{
    /* your code here */
    return n->value;
}

static void show(const struct node *n, int level)
{
    /* your code here */
    (void)n;
    (void)level;
}

int main(void)
{
    const struct node n20 = {20, NULL, NULL};
    const struct node n40 = {40, NULL, NULL};
    const struct node n60 = {60, NULL, NULL};
    const struct node n30 = {30, &n20, &n40};
    const struct node n70 = {70, &n60, NULL};
    const struct node n50 = {50, &n30, &n70};

    printf("%d nodes, smallest %d\n", count(&n50), smallest(&n50));
    show(&n50, 0);
    return 0;
}
