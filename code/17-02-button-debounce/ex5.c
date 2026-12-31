#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE = 210 };

struct quick {
    bool down;
    int locked_until;
};

/* true if the believed level has changed just now. */
static bool update(struct quick *q, bool raw, int ms, int lock)
{
    if (ms < q->locked_until || raw == q->down) {
        return false;
    }
    q->down = raw;
    q->locked_until = ms + lock;
    return true;
}

int main(int argc, char *argv[])
{
    char line[LINE] = "";
    char *end = NULL;
    long lock = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    struct quick q = {0};
    int presses = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || lock < 1 || lock > 1000) {
        fprintf(stderr, "Usage: ex5 LOCK\n");
        return 2;
    }
    if (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
    }
    if (line[0] == '\0' || line[strspn(line, "01")] != '\0' || strlen(line) > 200) {
        fprintf(stderr, "wrong\n");
        return 2;
    }
    for (int ms = 0; line[ms] != '\0'; ms++) {
        if (update(&q, line[ms] == '0', ms, (int)lock)) {
            printf("%d %s\n", ms, q.down ? "pressed" : "released");
            presses += q.down;
        }
    }
    printf("presses %d\n", presses);
    return 0;
}
