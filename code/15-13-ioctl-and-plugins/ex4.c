#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

enum { USUAL = 80, WIDEST = 1000 };

static int terminal_width(void)
{
    const char *text = getenv("COLUMNS");
    struct winsize size = {0};

    if (text != NULL) {
        char *end = NULL;
        long n = strtol(text, &end, 10);

        if (end != text && *end == '\0' && n >= 1 && n <= WIDEST) {
            return (int)n;
        }
    }
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0) {
        return size.ws_col;
    }
    return USUAL;
}

int main(int argc, char *argv[])
{
    size_t width = (size_t)terminal_width();
    size_t length = argc > 1 ? (size_t)argc - 2 : 0;    /* the spaces */

    for (int i = 1; i < argc; i++) {
        length += strlen(argv[i]);
    }
    if (length < width) {
        printf("%*s", (int)((width - length) / 2), "");
    }
    for (int i = 1; i < argc; i++) {
        printf("%s%s", i > 1 ? " " : "", argv[i]);
    }
    printf("\n");
    return 0;
}
