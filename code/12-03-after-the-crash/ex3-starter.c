#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct job {
    int number;
    char *file;
    struct job *next;
};

static struct job *first = NULL;

static void add(int number, const char *file)
{
    struct job *j = malloc(sizeof *j);
    char *copy = malloc(strlen(file));

    if (j == NULL || copy == NULL) {
        exit(EXIT_FAILURE);
    }
    strcpy(copy, file);
    *j = (struct job){number, copy, first};
    first = j;
}

int main(void)
{
    add(1, "a.txt");
    add(2, NULL);
    add(3, "orders.txt");
    add(4, "");
    for (const struct job *j = first; j != NULL; j = j->next) {
        printf("job %d: %s\n", j->number, j->file);
    }
    return 0;
}
