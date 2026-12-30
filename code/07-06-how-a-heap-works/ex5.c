#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { STEP = 16, MAX_LINES = 100 };

static unsigned char *start = NULL;
static size_t capacity = 0;
static size_t used = 0;

bool arena_start(size_t size)
{
    start = malloc(size);
    capacity = start != NULL ? size : 0;
    used = 0;
    return start != NULL;
}

void *arena_take(size_t bytes)
{
    if (bytes > capacity) {
        return NULL;
    }

    size_t rounded = (bytes + STEP - 1) / STEP * STEP;

    if (rounded > capacity - used) {
        return NULL;
    }

    void *slice = start + used;

    used += rounded;
    return slice;
}

void arena_reset(void)
{
    used = 0;
}

void arena_end(void)
{
    free(start);
    start = NULL;
    capacity = 0;
    used = 0;
}

char *arena_text(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = arena_take(size);

    if (copy != NULL) {
        memcpy(copy, text, size);
    }
    return copy;
}

int main(void)
{
    const char *lines[MAX_LINES] = {NULL};
    size_t count = 0;
    char buffer[200] = "";

    if (!arena_start(4096)) {
        return 1;
    }
    while (count < MAX_LINES && fgets(buffer, sizeof buffer, stdin) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        lines[count] = arena_text(buffer);
        if (lines[count] == NULL) {
            break;
        }
        count++;
    }
    for (size_t i = count; i > 0; i--) {
        printf("%s\n", lines[i - 1]);
    }
    printf("%zu bytes\n", used);
    arena_reset();
    arena_end();
    return 0;
}
