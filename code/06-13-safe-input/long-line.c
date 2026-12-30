#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Reads one line without its new line. Hands back false at the end of the input.
   The rest of a line that is too long is thrown away, and *cut becomes true. */
bool read_line(char *line, size_t size, bool *cut)
{
    *cut = false;
    if (fgets(line, (int)size, stdin) == NULL) {
        return false;
    }

    char *end = strchr(line, '\n');

    if (end != NULL) {
        *end = '\0';
        return true;
    }

    int c = getchar();

    while (c != '\n' && c != EOF) {
        *cut = true;
        c = getchar();
    }
    return true;
}

int main(void)
{
    char line[8] = "";
    bool cut = false;

    while (read_line(line, sizeof line, &cut)) {
        printf("[%s]%s\n", line, cut ? " (cut off)" : "");
    }
    return 0;
}
