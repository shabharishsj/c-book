#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool add_text(char **text, const char *more)
{
    size_t old_length = *text == NULL ? 0 : strlen(*text);
    size_t more_length = strlen(more);
    char *larger = realloc(*text, old_length + more_length + 1);

    if (larger == NULL) {
        return false;
    }
    memcpy(larger + old_length, more, more_length + 1);
    *text = larger;
    return true;
}

int main(void)
{
    char *line = NULL;
    const char *parts[] = {"grow", "", "ing ", "memory"};
    bool ok = true;

    for (int i = 0; i < 4 && ok; i++) {
        ok = add_text(&line, parts[i]);
    }
    if (ok) {
        printf("[%s]\n", line);
    }
    free(line);
    return 0;
}
