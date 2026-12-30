#include <stdio.h>
#include <string.h>

typedef void (*Action)(const char *name, const char *number);

void show(const char *name, const char *number)
{
    printf("%s %s\n", name, number);
}

/* An entry looks like this: "Bob:5553" */
void split(const char *entry, char *name, size_t size, const char **number)
{
    const char *colon = strchr(entry, ':');

    if (colon == NULL) {
        snprintf(name, size, "%s", entry);
        *number = "";
        return;
    }
    snprintf(name, size, "%.*s", (int)(colon - entry), entry);
    *number = colon + 1;
}

int find_all(const char *book[], size_t count, const char *start, Action action)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        char name[16] = "";
        const char *number = "";

        split(book[i], name, sizeof name, &number);
        if (strncmp(name, start, strlen(start)) == 0) {
            action(name, number);
            found++;
        }
    }
    return found;
}

int main(void)
{
    const char *book[] = {"Ada:5551", "Berta:5552", "Bob:5553"};

    find_all(book, sizeof book / sizeof book[0], "B", show);
    if (find_all(book, 3, "X", show) == 0) {
        printf("nobody with X\n");
    }
    return 0;
}
