#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* Puts a new node in front. false if there is no memory. */
static bool push_front(struct node **head, int value)
{
    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    n->value = value;
    n->next = *head;
    *head = n;
    return true;
}

static void free_all(struct node **head)
{
    while (*head != NULL) {
        struct node *next = (*head)->next;

        free(*head);
        *head = next;
    }
}

int main(void)
{
    struct node *head = NULL;

    for (int i = 1; i <= 4; i++) {
        if (!push_front(&head, i * 10)) {
            free_all(&head);
            return 1;
        }
    }
    for (const struct node *n = head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    free_all(&head);
    return 0;
}
