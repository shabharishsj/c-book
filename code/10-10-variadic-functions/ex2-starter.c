#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Adds piece to the string in out. false if there is no room. */
static bool add(char *out, size_t size, const char *piece)
{
    size_t used = strlen(out);

    if (strlen(piece) >= size - used) {
        return false;
    }
    strcpy(out + used, piece);
    return true;
}

/* join(out, size, "/", "a", "b", (char *)NULL) gives "a/b". */
static bool join(char *out, size_t size, const char *separator, ...)
{
    /* your code here */
    out[0] = '\0';
    return add(out, size, separator);
}

int main(void)
{
    char out[16] = "";

    assert(join(out, sizeof out, "/", "home", "ada", "notes", (char *)NULL));
    assert(strcmp(out, "home/ada/notes") == 0);
    assert(join(out, sizeof out, ", ", "one", (char *)NULL));
    assert(strcmp(out, "one") == 0);
    assert(join(out, sizeof out, ", ", (char *)NULL));
    assert(strcmp(out, "") == 0);
    assert(!join(out, sizeof out, "-", "much", "too", "long", "text", (char *)NULL));
    printf("All tests passed.\n");
    return 0;
}
