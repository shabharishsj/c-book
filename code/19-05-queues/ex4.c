#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 1000 };

static bool parse(const char *text, long least, long most, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && (*end == '\0' || *end == '\n') && *value >= least && *value <= most;
}

int main(int argc, char *argv[])
{
    static long taken[MOST];            /* when each element is taken out */
    char line[100];
    long work = 0;
    long before = 0;
    long longest = 0;
    int count = 0;
    int most = 0;

    if (argc != 2 || !parse(argv[1], 1, 10000, &work)) {
        fprintf(stderr, "Usage: ex4 WORK\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long now = 0;

        if (count == MOST || !parse(line, before, 1000000000, &now)) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }

        long ready = count > 0 ? taken[count - 1] + work : 0;
        int waiting = 0;

        taken[count] = ready > now ? ready : now;
        longest = taken[count] - now > longest ? taken[count] - now : longest;
        count++;
        for (int i = count - 1; i >= 0 && taken[i] > now; i--) {
            waiting++;
        }
        most = waiting > most ? waiting : most;
        before = now;
    }
    printf("%d elements\n", count);
    printf("at most %d waiting\n", most);
    printf("longest wait %ld ms\n", longest);
    return 0;
}
