#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

/* Joins two sorted lists into one. No node is created or freed. */
static struct node *merge(struct node *a, struct node *b)
{
    struct node *result = NULL;
    struct node **end = &result;

    while (a != NULL && b != NULL) {
        struct node **smaller = b->value < a->value ? &b : &a;

        *end = *smaller;
        end = &(*end)->next;
        *smaller = *end;
    }
    *end = a != NULL ? a : b;
    return result;
}

static void free_all(struct node *n)
{
    while (n != NULL) {
        struct node *next = n->next;

        free(n);
        n = next;
    }
}

/* Reads a count and so many numbers. What was read is in *head in any case. */
static bool read_list(struct node **head)
{
    int count = 0;

    if (scanf("%d", &count) != 1) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        int value = 0;
        struct node *n = scanf("%d", &value) == 1 ? malloc(sizeof *n) : NULL;

        if (n == NULL) {
            return false;
        }
        n->value = value;
        n->next = NULL;
        *head = n;
        head = &n->next;
    }
    return true;
}

int main(void)
{
    struct node *a = NULL;
    struct node *b = NULL;

    if (!read_list(&a) || !read_list(&b)) {
        free_all(a);
        free_all(b);
        return 1;
    }

    struct node *all = merge(a, b);
    int count = 0;

    for (const struct node *n = all; n != NULL; n = n->next) {
        printf("%d ", n->value);
        count++;
    }
    printf("(%d)\n", count);
    free_all(all);
    return 0;
}
