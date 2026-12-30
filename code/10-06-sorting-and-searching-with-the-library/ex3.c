#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct item {
    const char *name;
    int cents;
};

static int compare(const void *a, const void *b)
{
    const struct item *x = a;
    const struct item *y = b;

    return strcmp(x->name, y->name);
}

int main(void)
{
    struct item list[] = {
        {"milk", 110}, {"bread", 250}, {"rice", 180}, {"apple", 30}, {"egg", 40}
    };
    const char *const wanted[] = {"apple", "milk", "tea"};
    size_t count = sizeof list / sizeof list[0];

    qsort(list, count, sizeof list[0], compare);
    for (int i = 0; i < 3; i++) {
        struct item key = {wanted[i], 0};
        const struct item *found = bsearch(&key, list, count, sizeof list[0],
                                           compare);

        if (found == NULL) {
            printf("%s: not in the list\n", wanted[i]);
        } else {
            printf("%s %d\n", found->name, found->cents);
        }
    }
    return 0;
}
