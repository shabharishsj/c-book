#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool append(char *out, size_t size, size_t *used, const char *piece)
{
    size_t length = strlen(piece);

    if (length >= size - *used) {
        return false;
    }
    memcpy(out + *used, piece, length + 1);
    *used += length;
    return true;
}

/* 'text', with every ' replaced by '\''. false if there is no room. */
static bool shell_quote(char *out, size_t size, const char *text)
{
    size_t used = 0;

    if (!append(out, size, &used, "'")) {
        return false;
    }
    for (; *text != '\0'; text++) {
        const char one[2] = {*text, '\0'};

        if (!append(out, size, &used, *text == '\'' ? "'\\''" : one)) {
            return false;
        }
    }
    return append(out, size, &used, "'");
}

int main(int argc, char *argv[])
{
    char quoted[200] = "";
    char command[240] = "";

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 TEXT\n");
        return 2;
    }
    if (!shell_quote(quoted, sizeof quoted, argv[1])) {
        fprintf(stderr, "too long\n");
        return EXIT_FAILURE;
    }
    printf("%s\n", quoted);
    fflush(stdout);
    snprintf(command, sizeof command, "printf '%%s\\n' %s", quoted);
    return system(command) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
