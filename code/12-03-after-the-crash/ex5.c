#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FUNCTIONS 1000

struct function {
    unsigned long address;
    char name[60];
};

static int compare(const void *a, const void *b)
{
    const struct function *x = a;
    const struct function *y = b;

    return (x->address > y->address) - (x->address < y->address);
}

static size_t read_table(struct function *table)
{
    char line[200] = "";
    size_t count = 0;

    while (fgets(line, sizeof line, stdin) != NULL
           && strcmp(line, "---\n") != 0) {
        struct function f = {0, ""};
        char kind[4] = "";

        if (sscanf(line, "%lx %3s %59s", &f.address, kind, f.name) == 3
            && (strcmp(kind, "T") == 0 || strcmp(kind, "t") == 0)
            && count < MAX_FUNCTIONS) {
            table[count] = f;
            count++;
        }
    }
    return count;
}

/* The last function that does not begin behind the address, or NULL. */
static const struct function *find(const struct function *table, size_t count,
                                   unsigned long address)
{
    size_t low = 0;                     /* all before low begin early enough */
    size_t high = count;                /* all from high on begin too late */

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (table[middle].address <= address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low == 0 ? NULL : &table[low - 1];
}

int main(void)
{
    static struct function table[MAX_FUNCTIONS];
    char line[200] = "";
    size_t count = read_table(table);

    qsort(table, count, sizeof table[0], compare);
    while (fgets(line, sizeof line, stdin) != NULL) {
        char *end = NULL;
        unsigned long address = strtoul(line, &end, 16);

        if (end == line || *end != '\n') {
            continue;
        }

        const struct function *f = find(table, count, address);

        if (f == NULL) {
            printf("0x%lx ??\n", address);
        } else {
            printf("0x%lx %s+%lu\n", address, f->name, address - f->address);
        }
    }
    return 0;
}
