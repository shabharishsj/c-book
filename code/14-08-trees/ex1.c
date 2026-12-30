#include <stdio.h>

struct node {
    char name;
    const struct node *left;
    const struct node *right;
};

static void walk(const struct node *n)
{
    if (n != NULL) {
        walk(n->right);
        printf("%c", n->name);
        walk(n->left);
    }
}

int main(void)
{
    const struct node a = {'a', NULL, NULL};
    const struct node c = {'c', NULL, NULL};
    const struct node b = {'b', &a, &c};
    const struct node e = {'e', NULL, NULL};
    const struct node d = {'d', &b, &e};

    walk(&d);
    printf("\n");
    return 0;
}
