#include <stdio.h>
#include <string.h>

enum { LINE = 210, GAP = 50, LEAST = 10 };

struct result {
    int edges;
    int longest;
};

static struct result measure(const char *wire)
{
    struct result r = {0};
    int first = 0;
    int last = 0;

    for (int i = 1; wire[i] != '\0'; i++) {
        if (wire[i] == wire[i - 1]) {
            continue;
        }
        if (r.edges == 0 || i - last >= GAP) {
            first = i;                          /* a new group */
        }
        last = i;
        r.edges++;
        if (last - first > r.longest) {
            r.longest = last - first;
        }
    }
    return r;
}

int main(void)
{
    char line[LINE];
    int number = 0;
    int longest = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0' || line[strspn(line, "01")] != '\0' || strlen(line) > 200) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        struct result r = measure(line);

        printf("edges %d, longest bounce %d ms\n", r.edges, r.longest);
        if (r.longest > longest) {
            longest = r.longest;
        }
    }
    longest += (longest + 1) / 2;
    printf("recommended: %d ms\n", longest < LEAST ? LEAST : longest);
    return 0;
}
