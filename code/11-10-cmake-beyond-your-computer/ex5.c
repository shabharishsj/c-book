#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct version {
    int part[3];
};

static bool parse(const char *text, struct version *v)
{
    *v = (struct version){{0}};
    return sscanf(text, "%d.%d.%d", &v->part[0], &v->part[1], &v->part[2]) >= 1;
}

static int compare(const struct version *a, const struct version *b)
{
    for (int i = 0; i < 3; i++) {
        if (a->part[i] != b->part[i]) {
            return a->part[i] < b->part[i] ? -1 : 1;
        }
    }
    return 0;
}

static bool fits(const struct version *offer, const struct version *wanted,
                 bool exact)
{
    if (exact) {
        return compare(offer, wanted) == 0;
    }
    return offer->part[0] == wanted->part[0] && compare(offer, wanted) >= 0;
}

static bool read_line(char *line, int size)
{
    if (fgets(line, size, stdin) == NULL) {
        return false;
    }
    line[strcspn(line, "\n")] = '\0';
    return true;
}

int main(void)
{
    char line[100] = "";
    char best_text[100] = "none";
    struct version wanted;
    struct version best = {{0}};
    bool found = false;

    if (!read_line(line, sizeof line)) {
        line[0] = '\0';
    }

    bool exact = line[0] == '=';

    if (!parse(exact ? line + 1 : line, &wanted)) {
        fprintf(stderr, "bad request\n");
        return 2;
    }
    while (read_line(line, sizeof line)) {
        struct version offer;

        if (parse(line, &offer) && fits(&offer, &wanted, exact)
            && (!found || compare(&offer, &best) > 0)) {
            best = offer;
            found = true;
            strcpy(best_text, line);
        }
    }
    printf("%s\n", best_text);
    return 0;
}
