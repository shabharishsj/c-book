#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Puts value at the end of the list. Hands back false if there is no memory.
   In that case, nothing has changed. */
bool append(int **list, size_t *count, size_t *capacity, int value)
{
    if (*count == *capacity) {
        size_t new_capacity = *capacity == 0 ? 4 : *capacity * 2;

        if (new_capacity > SIZE_MAX / sizeof **list) {
            return false;
        }

        int *larger = realloc(*list, new_capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        *list = larger;
        *capacity = new_capacity;
    }
    (*list)[*count] = value;
    *count += 1;
    return true;
}

int main(void)
{
    int *list = NULL;
    size_t count = 0;
    size_t capacity = 0;

    for (int i = 1; i <= 10; i++) {
        if (!append(&list, &count, &capacity, i * i)) {
            free(list);
            return 1;
        }
        printf("%zu of %zu\n", count, capacity);
    }
    printf("the last one is %d\n", list[count - 1]);
    free(list);
    return 0;
}
