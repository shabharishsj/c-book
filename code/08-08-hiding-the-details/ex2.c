#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* first is the address of the pointer to the first element. */
static bool list_push(struct node **first, int value)
{
    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    n->value = value;
    n->next = *first;
    *first = n;
    return true;
}

static void list_free(struct node *first)
{
    while (first != NULL) {
        struct node *next = first->next;

        free(first);
        first = next;
    }
}

int main(void)
{
    struct node *first = NULL;

    for (int i = 1; i <= 4; i++) {
        if (!list_push(&first, i * 10)) {
            list_free(first);
            return 1;
        }
    }
    for (const struct node *n = first; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    list_free(first);
    return 0;
}
