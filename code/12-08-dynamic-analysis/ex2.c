#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { WORD_SIZE = 100 };

/* true if line is a frame in our own code. Then function and place are set. */
static bool own_frame(const char *line, char function[WORD_SIZE],
                      char place[WORD_SIZE])
{
    if (sscanf(line, " #%*s %*s in %99s %99s", function, place) != 2) {
        return false;
    }
    return place[0] != '(' && strncmp(place, "../", 3) != 0;
}

int main(void)
{
    char line[300] = "";
    const char *title = "used";
    bool waiting = true;                /* no own frame in this list yet */

    while (fgets(line, sizeof line, stdin) != NULL) {
        char function[WORD_SIZE] = "";
        char place[WORD_SIZE] = "";

        if (strncmp(line, "freed by", 8) == 0) {
            title = "freed";
            waiting = true;
        } else if (strncmp(line, "previously allocated", 20) == 0) {
            title = "created";
            waiting = true;
        } else if (waiting && own_frame(line, function, place)) {
            printf("%s: %s, %s\n", title, place, function);
            waiting = false;
        }
    }
    return 0;
}
