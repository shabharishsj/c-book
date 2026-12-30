#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LINE = 202, NAME = 128 };

struct header {
    char first[LINE];
    char second[LINE];
    char last[LINE];
};

static bool is_empty(const char *line)
{
    return line[strspn(line, " \t")] == '\0';
}

static bool is_comment(const char *line)
{
    size_t length = strlen(line);

    return strncmp(line, "//", 2) == 0
           || (strncmp(line, "/*", 2) == 0 && length >= 4
               && strcmp(line + length - 2, "*/") == 0);
}

static void read_header(struct header *h)
{
    char line[LINE] = "";
    int counted = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (is_empty(line)) {
            continue;
        }
        strcpy(h->last, line);
        if (counted == 0 && is_comment(line)) {
            continue;
        }
        if (counted == 0) {
            strcpy(h->first, line);
        } else if (counted == 1) {
            strcpy(h->second, line);
        }
        counted++;
    }
}

/* ring-buffer.h becomes RING_BUFFER_H */
static void guard_name(const char *file, char name[NAME])
{
    size_t i = 0;

    for (; file[i] != '\0' && i < NAME - 1; i++) {
        unsigned char c = (unsigned char)file[i];

        name[i] = isalnum(c) ? (char)toupper(c) : '_';
    }
    name[i] = '\0';
}

int main(int argc, char *argv[])
{
    static struct header h;
    char found[NAME] = "";
    char defined[NAME] = "";
    char wanted[NAME] = "";

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 file.h < file.h\n");
        return 1;
    }
    read_header(&h);
    guard_name(argv[1], wanted);

    if (sscanf(h.first, "#ifndef %127s", found) != 1) {
        printf("no #ifndef\n");
    } else if (sscanf(h.second, "#define %127s", defined) != 1
               || strcmp(found, defined) != 0) {
        printf("no matching #define\n");
    } else if (strncmp(h.last, "#endif", 6) != 0) {
        printf("no #endif\n");
    } else if (strcmp(found, wanted) != 0) {
        printf("the name should be %s\n", wanted);
    } else {
        printf("ok\n");
        return 0;
    }
    return 1;
}
