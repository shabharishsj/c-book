#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_assignment_in_if(const char *line)
{
    const char *start = strstr(line, "if (");

    if (start == NULL) {
        return false;
    }
    for (const char *p = start + 4; *p != '\0'; p++) {
        if (*p != '=') {
            continue;
        }
        if (p[1] == '=') {
            p++;                        /* skip the second one of == */
        } else if (strchr("<>!", p[-1]) == NULL) {
            return true;
        }
    }
    return false;
}

static bool is_empty_body(const char *line)
{
    size_t length = strlen(line);
    bool has_keyword = strstr(line, "if (") != NULL
        || strstr(line, "for (") != NULL || strstr(line, "while (") != NULL;

    return has_keyword && length >= 2 && strcmp(line + length - 2, ");") == 0;
}

int main(void)
{
    char line[300] = "";
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        line[strcspn(line, "\n")] = '\0';
        if (is_assignment_in_if(line)) {
            printf("%d: assignment in a condition\n", number);
        }
        if (is_empty_body(line)) {
            printf("%d: empty body\n", number);
        }
    }
    return 0;
}
