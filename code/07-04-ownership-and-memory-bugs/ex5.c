#include <stdio.h>
#include <stdlib.h>

void *my_malloc(size_t size, int line);
void my_free(void *p, int line);
void report(void);

int main(void)
{
    int *a = my_malloc(4, __LINE__);
    char *b = my_malloc(20, __LINE__);
    double *c = my_malloc(8, __LINE__);

    my_free(a, __LINE__);
    my_free(a, __LINE__);
    my_free(c, __LINE__);
    (void)b;
    report();
    return 0;
}

enum { PLACES = 100 };

static void *addresses[PLACES];
static size_t sizes[PLACES];
static int lines[PLACES];

/* The place with this address, or PLACES if there is none. */
static size_t find(const void *p)
{
    size_t i = 0;

    while (i < PLACES && addresses[i] != p) {
        i++;
    }
    return i;
}

void *my_malloc(size_t size, int line)
{
    void *p = malloc(size);
    size_t i = find(NULL);

    if (p == NULL) {
        return NULL;
    }
    if (i == PLACES) {
        printf("line %d: the list is full\n", line);
        return p;
    }
    addresses[i] = p;
    sizes[i] = size;
    lines[i] = line;
    return p;
}

void my_free(void *p, int line)
{
    if (p == NULL) {
        return;
    }

    size_t i = find(p);

    if (i == PLACES) {
        printf("line %d: not in use\n", line);
        return;
    }
    addresses[i] = NULL;
    free(p);
}

void report(void)
{
    for (size_t i = 0; i < PLACES; i++) {
        if (addresses[i] != NULL) {
            printf("line %d: %zu bytes lost\n", lines[i], sizes[i]);
        }
    }
}
