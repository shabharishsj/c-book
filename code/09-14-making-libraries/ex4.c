#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SYMBOLS = 50, NAME = 32, LINE = 202 };

struct symbol {
    char name[NAME];
    bool needed;
    bool offered;
};

static struct symbol symbols[SYMBOLS];
static int symbol_count;

/* Creates the symbol if it is new. NULL: the table is full. */
static struct symbol *symbol_get(const char *name)
{
    for (int i = 0; i < symbol_count; i++) {
        if (strcmp(symbols[i].name, name) == 0) {
            return &symbols[i];
        }
    }
    if (symbol_count == SYMBOLS) {
        return NULL;
    }
    snprintf(symbols[symbol_count].name, NAME, "%s", name);
    symbol_count++;
    return &symbols[symbol_count - 1];
}

/* Goes through "offers X needs Y ...".
   take false: only answers whether something missing is offered.
   take true: takes over all the symbols. */
static bool scan(const char *rest, bool take)
{
    char copy[LINE] = "";
    bool useful = false;

    snprintf(copy, sizeof copy, "%s", rest);

    const char *what = strtok(copy, " \n");

    while (what != NULL) {
        const char *name = strtok(NULL, " \n");

        if (name == NULL) {
            break;
        }

        bool offers = strcmp(what, "offers") == 0;

        if (take) {
            struct symbol *s = symbol_get(name);

            if (s != NULL) {
                s->offered = s->offered || offers;
                s->needed = s->needed || !offers;
            }
        } else if (offers) {
            for (int i = 0; i < symbol_count; i++) {
                if (strcmp(symbols[i].name, name) == 0
                    && symbols[i].needed && !symbols[i].offered) {
                    useful = true;
                }
            }
        }
        what = strtok(NULL, " \n");
    }
    return useful;
}

int main(void)
{
    char line[LINE] = "";
    bool complete = true;

    static char taken[LINE * 10];

    while (fgets(line, sizeof line, stdin) != NULL) {
        char kind[8] = "";
        char name[NAME] = "";
        int used = 0;

        if (sscanf(line, "%7s %31s %n", kind, name, &used) != 2) {
            continue;
        }
        if (strcmp(kind, "file") == 0 || scan(line + used, false)) {
            size_t length = strlen(taken);

            scan(line + used, true);
            snprintf(taken + length, sizeof taken - length, " %s", name);
        }
    }

    printf("taken:%s\n", taken);
    for (int i = 0; i < symbol_count; i++) {
        if (symbols[i].needed && !symbols[i].offered) {
            printf("%s %s", complete ? "undefined:" : "", symbols[i].name);
            complete = false;
        }
    }
    printf("%s\n", complete ? "linked" : "");
    return complete ? 0 : 1;
}
