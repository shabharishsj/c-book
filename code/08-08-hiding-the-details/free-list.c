#include <stdio.h>
#include <stdlib.h>

struct node {
    int value;
    struct node *next;
};

int main(void)
{
    struct node *first = NULL;

    for (int i = 0; i < 3; i++) {
        struct node *n = malloc(sizeof *n);

        if (n == NULL) {
            return 1;
        }
        *n = (struct node){.value = i, .next = first};
        first = n;
    }

    for (struct node *n = first; n != NULL; n = n->next) {
        free(n);
    }
    printf("done\n");
    return 0;
}
