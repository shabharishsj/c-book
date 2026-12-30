#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct entry {
    char *name;
    char *type;
    char *value;
};

/* Cuts the line into pieces. The pointers lead into the line. */
static bool split_entry(char *line, struct entry *entry)
{
    /* your code here */
    return false;
}

static void show(const char *text)
{
    char line[200] = "";
    struct entry entry = {NULL, NULL, NULL};

    snprintf(line, sizeof line, "%s", text);
    if (split_entry(line, &entry)) {
        printf("[%s] [%s] [%s]\n", entry.name, entry.type, entry.value);
    } else {
        printf("no entry\n");
    }
}

int main(void)
{
    show("CMAKE_BUILD_TYPE:STRING=Debug");
    show("CMAKE_C_FLAGS:STRING=");
    show("GARDEN_URL:STRING=http://example.org/?a=1");
    show("//Path to a program.");
    show("# This is the CMakeCache file.");
    show("just a line = with an equals sign");
    return 0;
}
