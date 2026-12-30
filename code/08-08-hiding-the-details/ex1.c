#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node c = {3, NULL};
    struct node b = {2, &c};
    struct node a = {1, &b};

    printf("%d\n", a.next->value);
    printf("%d\n", a.next->next->value);
    a.next = b.next;
    c.next = &b;
    b.next = NULL;
    for (struct node *n = &a; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
