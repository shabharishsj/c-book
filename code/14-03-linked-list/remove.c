#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* Inserts so that the list stays sorted. */
static bool insert_sorted(struct node **head, int value)
{
    struct node **arrow = head;

    while (*arrow != NULL && (*arrow)->value < value) {
        arrow = &(*arrow)->next;
    }

    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    n->value = value;
    n->next = *arrow;
    *arrow = n;
    return true;
}

/* Removes the first node with this value. false if there is none. */
static bool remove_value(struct node **head, int value)
{
    struct node **arrow = head;

    while (*arrow != NULL && (*arrow)->value != value) {
        arrow = &(*arrow)->next;
    }
    if (*arrow == NULL) {
        return false;
    }

    struct node *gone = *arrow;

    *arrow = gone->next;
    free(gone);
    return true;
}

static void show(const struct node *head)
{
    for (const struct node *n = head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
}

int main(void)
{
    const int values[] = {30, 10, 20, 40};
    struct node *head = NULL;

    for (int i = 0; i < 4; i++) {
        if (!insert_sorted(&head, values[i])) {
            return 1;
        }
    }
    show(head);
    printf("%d\n", remove_value(&head, 10));
    printf("%d\n", remove_value(&head, 30));
    printf("%d\n", remove_value(&head, 99));
    show(head);
    while (head != NULL) {
        remove_value(&head, head->value);
    }
    return 0;
}
