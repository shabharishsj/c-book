#include <stdio.h>

struct node {
    int value;
    struct node *next;
};

static void remove_all(struct node **head, int value)
{
    struct node **arrow = head;

    while (*arrow != NULL) {
        if ((*arrow)->value == value) {
            *arrow = (*arrow)->next;
        } else {
            arrow = &(*arrow)->next;
        }
    }
}

int main(void)
{
    struct node e = {7, NULL};
    struct node d = {4, &e};
    struct node c = {7, &d};
    struct node b = {7, &c};
    struct node a = {7, &b};
    struct node *head = &a;

    remove_all(&head, 7);
    for (const struct node *n = head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    return 0;
}
