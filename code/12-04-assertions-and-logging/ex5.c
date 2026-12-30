#include <stdio.h>
#include <string.h>

enum { ROOM = 4, LENGTH = 60 };

struct recorder {
    char messages[ROOM][LENGTH];
    int stored;                 /* all since the last error */
};

static void remember(struct recorder *r, const char *text)
{
    snprintf(r->messages[r->stored % ROOM], LENGTH, "%.59s", text);
    r->stored++;
}

static void play_back(struct recorder *r)
{
    int kept = r->stored < ROOM ? r->stored : ROOM;
    int lost = r->stored - kept;

    if (lost > 0) {
        printf("  (%d older ones are lost)\n", lost);
    }
    for (int i = lost; i < r->stored; i++) {
        printf("  %s\n", r->messages[i % ROOM]);
    }
    r->stored = 0;
}

int main(void)
{
    static struct recorder recorder;
    char line[1000] = "";
    int errors = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "ERROR", 5) == 0) {
            play_back(&recorder);
            printf("%s\n", line);
            errors++;
        } else {
            remember(&recorder, line);
        }
    }
    printf("%d errors, %d messages waiting\n", errors,
           recorder.stored < ROOM ? recorder.stored : ROOM);
    return 0;
}
