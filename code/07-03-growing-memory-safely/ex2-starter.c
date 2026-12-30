#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool add_text(char **text, const char *more)
{
    return false;
}

int main(void)
{
    char *line = NULL;
    const char *parts[] = {"grow", "", "ing ", "memory"};
    bool ok = true;

    for (int i = 0; i < 4 && ok; i++) {
        ok = add_text(&line, parts[i]);
    }
    if (ok) {
        printf("[%s]\n", line);
    }
    free(line);
    return 0;
}
