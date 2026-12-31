#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Copies a name and removes the spaces at its beginning.
 *
 * @param[out] target  receives the name. Always ends with '\0'.
 *                     Unchanged if the function returns false.
 * @param size    size of target in bytes, including the '\0'
 * @param source  the name, not NULL
 * @return true if the whole name fits. An empty name is allowed.
 */
static bool name_copy(char *target, size_t size, const char *source)
{
    while (*source == ' ') {
        source++;
    }

    size_t length = strlen(source);

    if (length >= size) {
        return false;
    }
    memcpy(target, source, length + 1);
    return true;
}

int main(void)
{
    char name[6] = "old";

    assert(name_copy(name, sizeof name, "   Ada"));
    assert(strcmp(name, "Ada") == 0);
    assert(name_copy(name, sizeof name, "Linus"));
    assert(strcmp(name, "Linus") == 0);
    assert(!name_copy(name, sizeof name, "Dennis"));
    assert(strcmp(name, "Linus") == 0);
    assert(name_copy(name, sizeof name, "  "));
    assert(strcmp(name, "") == 0);
    printf("All tests passed.\n");
    return 0;
}
