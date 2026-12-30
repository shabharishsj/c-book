#include <stdio.h>
#include <string.h>

enum { REGISTERS = 5, SIZE = 200, WORD = 20 };

static const char *const names[REGISTERS] = {"eax", "ecx", "edx", "edi", "esi"};
static char contents[REGISTERS][SIZE] = {"?", "?", "?", "a", "b"};

/* -1 if this is no register. */
static int find_register(const char *name)
{
    for (int i = 0; i < REGISTERS; i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    char line[80] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        char what[WORD] = "";
        char target_name[WORD] = "";
        char source_name[WORD] = "";
        char result[SIZE] = "";
        int written = 0;

        if (sscanf(line, " %19s %19[^,], %19s", what, target_name, source_name) < 3) {
            if (strcmp(what, "ret") == 0) {
                printf("%s\n", contents[0]);
                return 0;
            }
            continue;
        }

        int target = find_register(target_name);
        int source = find_register(source_name);
        const char *value = source < 0 ? source_name : contents[source];

        if (target < 0) {
            continue;
        }
        if (strcmp(what, "mov") == 0) {
            written = snprintf(result, sizeof result, "%s", value);
        } else {
            written = snprintf(result, sizeof result, "(%s %c %s)", contents[target],
                               strcmp(what, "add") == 0 ? '+' : '-', value);
        }
        if (written < 0 || written >= SIZE) {
            printf("too long\n");
            return 1;
        }
        strcpy(contents[target], result);
    }
    return 0;
}
