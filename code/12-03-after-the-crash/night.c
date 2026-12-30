#include <stdio.h>
#include <stdlib.h>

struct job {
    int number;
    const char *file;
    struct job *next;
};

static struct job *first = NULL;

static void add(int number, const char *file)
{
    struct job *j = malloc(sizeof *j);

    if (j == NULL) {
        exit(EXIT_FAILURE);
    }
    *j = (struct job){number, file, first};
    first = j;
}

static size_t length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

static void report(const struct job *j)
{
    printf("job %d: name with %zu letters\n", j->number, length(j->file));
}

int main(void)
{
    add(1, "a.txt");
    add(2, NULL);               /* an order without a file */
    add(3, "orders.txt");
    for (const struct job *j = first; j != NULL; j = j->next) {
        report(j);
        fflush(stdout);
    }
    return 0;
}
