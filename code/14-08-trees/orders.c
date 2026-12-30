#include <stdio.h>

struct node {
    const char *text;
    const struct node *left;
    const struct node *right;
};

static void pre_order(const struct node *n)
{
    if (n != NULL) {
        printf("%s ", n->text);
        pre_order(n->left);
        pre_order(n->right);
    }
}

static void in_order(const struct node *n)
{
    if (n != NULL) {
        in_order(n->left);
        printf("%s ", n->text);
        in_order(n->right);
    }
}

static void post_order(const struct node *n)
{
    if (n != NULL) {
        post_order(n->left);
        post_order(n->right);
        printf("%s ", n->text);
    }
}

int main(void)
{
    const struct node three = {"3", NULL, NULL};
    const struct node four = {"4", NULL, NULL};
    const struct node two = {"2", NULL, NULL};
    const struct node plus = {"+", &three, &four};
    const struct node times = {"*", &plus, &two};

    pre_order(&times);
    printf("\n");
    in_order(&times);
    printf("\n");
    post_order(&times);
    printf("\n");
    return 0;
}
