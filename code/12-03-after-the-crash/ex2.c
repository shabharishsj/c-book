#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct frame {
    char function[60];
    char file[60];
    int line;
};

static bool parse_frame(const char *text, struct frame *f)
{
    const char *place = strstr(text, " at ");

    if (place == NULL
        || sscanf(place, " at %59[^:]:%d", f->file, &f->line) != 2) {
        return false;
    }
    return sscanf(text, "#%*d %*s in %59s", f->function) == 1
        || sscanf(text, "#%*d %59s", f->function) == 1;
}

int main(void)
{
    char line[300] = "";
    struct frame f = {"", "", 0};

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (parse_frame(line, &f)) {
            printf("look at %s, line %d, in %s\n", f.file, f.line, f.function);
            return 0;
        }
    }
    printf("nothing of yours\n");
    return 1;
}
