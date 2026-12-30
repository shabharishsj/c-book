#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller must free the result. NULL if there is no memory. */
char *copy_of(const char *text)
{
    char *copy = malloc(strlen(text) + 1);

    if (copy != NULL) {
        strcpy(copy, text);
    }
    return copy;
}

bool append(char ***list, size_t *count, size_t *capacity, const char *text)
{
    if (*count == *capacity) {
        char **larger = realloc(*list, *capacity * 2 * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        *list = larger;
        *capacity *= 2;
    }

    char *copy = copy_of(text);

    if (copy == NULL) {
        return false;
    }
    (*list)[*count] = copy;
    *count += 1;
    return true;
}

int compare(const void *a, const void *b)
{
    const char *const *x = a;
    const char *const *y = b;

    return strcmp(*x, *y);
}

int main(void)
{
    const char *names[] = {"Mia", "Tom", "Ada", "Zoe", "Bob"};
    size_t count = 0;
    size_t capacity = 2;
    char **list = malloc(capacity * sizeof *list);
    bool ok = list != NULL;

    for (int i = 0; i < 5 && ok; i++) {
        ok = append(&list, &count, &capacity, names[i]);
    }
    if (ok) {
        qsort(list, count, sizeof *list, compare);
        for (size_t i = 0; i < count; i++) {
            printf("%s\n", list[i]);
        }
        printf("%zu names\n", count);
    }
    for (size_t i = 0; i < count; i++) {
        free(list[i]);
    }
    free(list);
    return ok ? 0 : 1;
}
