#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum status { STATUS_OK, STATUS_NO_MEMORY, STATUS_BAD_FORMAT };

static int calls;
static int fail_at;         /* this call of get fails. 0: none */
static int open_blocks;     /* taken with get, not yet given back */

static char *get(size_t size)
{
    calls++;

    char *memory = calls == fail_at ? NULL : malloc(size);

    open_blocks += memory != NULL;
    return memory;
}

static void give(char *memory)
{
    open_blocks -= memory != NULL;
    free(memory);
}

/* "Ada Lovelace" becomes "Ada" and "Lovelace". The caller gives both back.
   STATUS_BAD_FORMAT if there is no space in the text.
   *first and *last are changed only for STATUS_OK. */
static enum status name_split(const char *text, char **first, char **last)
{
    const char *space = strchr(text, ' ');

    if (space == NULL) {
        return STATUS_BAD_FORMAT;
    }

    size_t length = (size_t)(space - text);
    char *a = get(length + 1);

    if (a == NULL) {
        return STATUS_NO_MEMORY;
    }

    char *b = get(strlen(space + 1) + 1);

    if (b == NULL) {
        give(a);
        return STATUS_NO_MEMORY;
    }

    memcpy(a, text, length);
    a[length] = '\0';
    strcpy(b, space + 1);
    *first = a;
    *last = b;
    return STATUS_OK;
}

int main(void)
{
    char *first = NULL;
    char *last = NULL;

    assert(name_split("Ada", &first, &last) == STATUS_BAD_FORMAT);
    assert(calls == 0);

    for (fail_at = 1; fail_at <= 2; fail_at++) {
        calls = 0;
        assert(name_split("Ada Lovelace", &first, &last) == STATUS_NO_MEMORY);
        assert(open_blocks == 0);
        assert(first == NULL && last == NULL);
    }

    fail_at = 0;
    assert(name_split("Ada Lovelace", &first, &last) == STATUS_OK);
    assert(strcmp(first, "Ada") == 0 && strcmp(last, "Lovelace") == 0);
    give(last);
    give(first);
    assert(open_blocks == 0);
    printf("All tests passed.\n");
    return 0;
}
