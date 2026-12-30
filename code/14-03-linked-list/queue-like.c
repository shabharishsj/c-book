#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

struct list {
    struct node *head;
    struct node **end;          /* the arrow that is NULL: head, or the last next */
};

static void list_begin(struct list *l)
{
    l->head = NULL;
    l->end = &l->head;
}

static bool append(struct list *l, int value)
{
    struct node *n = malloc(sizeof *n);

    if (n == NULL) {
        return false;
    }
    n->value = value;
    n->next = NULL;
    *l->end = n;
    l->end = &n->next;
    return true;
}

static void free_all(struct list *l)
{
    struct node *n = l->head;

    while (n != NULL) {
        struct node *next = n->next;

        free(n);
        n = next;
    }
    list_begin(l);
}

int main(void)
{
    struct list l;

    list_begin(&l);
    for (int i = 1; i <= 5; i++) {
        if (!append(&l, i)) {
            free_all(&l);
            return 1;
        }
    }
    for (const struct node *n = l.head; n != NULL; n = n->next) {
        printf("%d ", n->value);
    }
    printf("\n");
    free_all(&l);
    return 0;
}
