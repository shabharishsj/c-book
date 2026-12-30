#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool set_text(char **text, const char *new_text)
{
    size_t size = strlen(new_text) + 1;
    char *copy = malloc(size);

    if (copy == NULL) {
        return false;
    }
    memcpy(copy, new_text, size);
    free(*text);
    *text = copy;
    return true;
}

int main(void)
{
    char *title = NULL;
    bool ok = set_text(&title, "draft")
              && set_text(&title, "final version")
              && set_text(&title, title);

    if (ok) {
        printf("%s\n", title);
    }
    free(title);
    return ok ? 0 : 1;
}
