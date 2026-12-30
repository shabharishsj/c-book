#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int calls = 0;
static int fail_at = 0;

static void *test_realloc(void *old, size_t size)
{
    calls++;
    return calls == fail_at ? NULL : realloc(old, size);
}

static bool append(int **list, size_t *count, size_t *capacity, int value)
{
    if (*count == *capacity) {
        size_t new_capacity = *capacity == 0 ? 4 : *capacity * 2;

        if (new_capacity > SIZE_MAX / sizeof **list) {
            return false;
        }

        int *larger = test_realloc(*list, new_capacity * sizeof *larger);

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

static bool scenario(void)
{
    int *list = NULL;
    size_t count = 0;
    size_t capacity = 0;
    bool ok = true;

    calls = 0;
    for (int i = 0; i < 20 && ok; i++) {
        ok = append(&list, &count, &capacity, i);
    }
    assert(count <= capacity);
    for (size_t i = 0; i < count; i++) {
        assert(list[i] == (int)i);
    }
    free(list);
    return ok;
}

int main(void)
{
    int survived = 0;

    fail_at = 0;
    bool ok = scenario();
    int all_calls = calls;

    assert(ok);
    for (int n = 1; n <= all_calls; n++) {
        fail_at = n;
        ok = scenario();
        assert(!ok);
        survived++;
    }
    printf("%d failures survived\n", survived);
    return 0;
}
