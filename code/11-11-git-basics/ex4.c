#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct changes {
    char name[200];
    int added;
    int removed;
};

static bool starts_with(const char *text, const char *start)
{
    return strncmp(text, start, strlen(start)) == 0;
}

static void print_changes(const struct changes *c)
{
    if (c->name[0] != '\0') {
        printf("%s +%d -%d\n", c->name, c->added, c->removed);
    }
}

int main(void)
{
    char line[1000] = "";
    struct changes file = {"", 0, 0};
    struct changes total = {"total", 0, 0};

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (starts_with(line, "+++ b/")) {
            print_changes(&file);
            file = (struct changes){"", 0, 0};
            line[strcspn(line, "\n")] = '\0';
            snprintf(file.name, sizeof file.name, "%.199s", line + 6);
        } else if (starts_with(line, "+++ ") || starts_with(line, "--- ")) {
            continue;
        } else if (line[0] == '+') {
            file.added++;
            total.added++;
        } else if (line[0] == '-') {
            file.removed++;
            total.removed++;
        }
    }
    print_changes(&file);
    print_changes(&total);
    return 0;
}
