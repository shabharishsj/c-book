#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node c = {30, NULL};
    struct node b = {20, &c};
    struct node a = {10, &b};
    struct node x = {99, NULL};

    x.next = b.next;
    b.next = &x;
    a.next = a.next->next;
    for (const struct node *n = &a; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
