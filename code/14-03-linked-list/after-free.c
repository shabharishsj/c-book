#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node *second = calloc(1, sizeof *second);
    struct node *head = calloc(1, sizeof *head);

    if (second == NULL || head == NULL) {
        return 1;
    }
    head->next = second;
    /* BROKEN - do not copy */
    for (struct node *n = head; n != NULL; n = n->next) {
        free(n);
    }
    return 0;
}
