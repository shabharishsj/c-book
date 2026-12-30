#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Does the line contain ": KIND:"? */
static bool is_kind(const char *line, const char *kind)
{
    char wanted[40] = "";

    snprintf(wanted, sizeof wanted, ": %s:", kind);
    return strstr(line, wanted) != NULL;
}

int main(void)
{
    char line[500] = "";
    int errors = 0;
    int warnings = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (is_kind(line, "error")) {
            errors++;
        }
        if (is_kind(line, "warning")) {
            warnings++;
        }
    }
    printf("%d errors, %d warnings\n", errors, warnings);
    return errors == 0 ? 0 : 1;
}
