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
    /* your code here */
}

static void list_free(struct node *first)
{
    /* your code here */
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
