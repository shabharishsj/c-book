#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *copy_of(const char *text)
{
    char *copy = malloc(strlen(text));

    strcpy(copy, text);
    return copy;
}

bool append(char **list, size_t *count, size_t *capacity, const char *text)
{
    if (*count == *capacity) {
        *capacity = *capacity * 2;
        list = realloc(list, *capacity);
        if (list == NULL) {
            return false;
        }
    }
    list[*count] = copy_of(text);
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

    for (int i = 0; i < 5; i++) {
        if (!append(list, &count, &capacity, names[i])) {
            return 1;
        }
    }
    qsort(list, count, sizeof *list, compare);
    for (size_t i = 0; i < count; i++) {
        printf("%s\n", list[i]);
    }
    free(list);
    printf("%zu names\n", count);
    return 0;
}
