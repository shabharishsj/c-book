#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct job {
    int number;
    char *file;
    struct job *next;
};

static struct job *first = NULL;
static struct job **end = &first;       /* where the next job is hung in */

/* false if the order is not usable. */
static bool add(int number, const char *file)
{
    if (file == NULL || file[0] == '\0') {
        fprintf(stderr, "order %d has no file\n", number);
        return false;
    }

    struct job *j = malloc(sizeof *j);
    char *copy = malloc(strlen(file) + 1);

    if (j == NULL || copy == NULL) {
        fprintf(stderr, "no memory\n");
        exit(EXIT_FAILURE);
    }
    strcpy(copy, file);
    *j = (struct job){number, copy, NULL};
    *end = j;
    end = &j->next;
    return true;
}

static void free_all(void)
{
    while (first != NULL) {
        struct job *next = first->next;

        free(first->file);
        free(first);
        first = next;
    }
    end = &first;
}

int main(void)
{
    static const char *const files[] = {"a.txt", NULL, "orders.txt", ""};
    int accepted = 0;
    int refused = 0;

    for (int i = 0; i < 4; i++) {
        if (add(i + 1, files[i])) {
            accepted++;
        } else {
            refused++;
        }
    }
    for (const struct job *j = first; j != NULL; j = j->next) {
        printf("job %d: %s\n", j->number, j->file);
    }
    printf("%d accepted, %d refused\n", accepted, refused);
    free_all();
    return 0;
}
